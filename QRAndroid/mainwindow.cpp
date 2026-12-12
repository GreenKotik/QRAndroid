#include "mainwindow.h"
#include "fileprocessor.h"

#include <QVBoxLayout>
#include <QMessageBox>
#include <QUrlQuery>
#include <QCoreApplication>

#ifdef Q_OS_ANDROID
//#include <QtAndroidExtras/QtAndroid>
#include <QtCore/private/qandroidextras_p.h>
#endif

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle(tr("Voice QR Reader Pro"));
    resize(500, 600);

    // --- Виджеты ---
    m_statusLabel = new QLabel(tr("Ожидание QR-кода..."), this);
    m_statusLabel->setWordWrap(true);
    m_statusLabel->setStyleSheet("font-size: 16px; padding: 10px;");

    m_textLabel = new QLabel(this);
    m_textLabel->setWordWrap(true);
    m_textLabel->setStyleSheet("background: #f0f0f0; padding: 15px; border-radius: 8px;");

    m_resultsList = new QListWidget(this);
    m_resultsList->setVisible(false);
    m_resultsList->setStyleSheet("font-size: 14px;");

    m_playBtn = new QPushButton(tr("▶ Воспроизвести"), this);
    m_playBtn->setStyleSheet("background: #4CAF50; color: white; font-size: 18px; padding: 15px;");

    m_stopBtn = new QPushButton(tr("⏹ Стоп"), this);
    m_stopBtn->setStyleSheet("background: #f44336; color: white; font-size: 18px; padding: 15px;");
    m_stopBtn->setEnabled(false);

    // --- Раскладка ---
    QVBoxLayout *layout = new QVBoxLayout;
    layout->addWidget(m_statusLabel);
    layout->addWidget(m_textLabel, 1);
    layout->addWidget(m_resultsList, 1);
    layout->addWidget(m_playBtn);
    layout->addWidget(m_stopBtn);

    QWidget *central = new QWidget(this);
    central->setLayout(layout);
    setCentralWidget(central);

    // --- TTS ---
    m_tts = new QTextToSpeech(this);
    m_tts->setLocale(QLocale("ru_RU"));

    connect(m_tts, &QTextToSpeech::stateChanged,
            this,  &MainWindow::onTtsStateChanged);

    connect(m_playBtn, &QPushButton::clicked, this, &MainWindow::onPlayClicked);
    connect(m_stopBtn, &QPushButton::clicked, this, &MainWindow::onStopClicked);
    connect(m_resultsList, &QListWidget::itemClicked, this, &MainWindow::onResultSelected);

    requestStoragePermission();
}

MainWindow::~MainWindow() {}

// ---------------------------------------------------------------
// Обработка URI из QR-кода
// ---------------------------------------------------------------
void MainWindow::handleUri(const QUrl &url)
{
    if (url.scheme() != "voiceqr") {
        showError("Неверная схема URI: " + url.scheme());
        return;
    }

    m_filePath = url.path();
    if (m_filePath.startsWith("/"))
        m_filePath = m_filePath.mid(1);

    if (!FileProcessor::fileExists(m_filePath)) {
        showError(tr("Файл не найден:\n%1").arg(m_filePath));
        return;
    }

    QUrlQuery query(url);

    // Определяем тип запроса
    if (query.hasQueryItem("para")) {
        processParaQuery(url);
    } else if (query.hasQueryItem("title")) {
        processTitleQuery(url);
    } else if (query.hasQueryItem("keyword")) {
        processKeywordQuery(url);
    } else if (query.hasQueryItem("regex")) {
        processRegexQuery(url);
    } else if (query.hasQueryItem("range")) {
        processRangeQuery(url);
    } else if (query.hasQueryItem("from") && query.hasQueryItem("to")) {
        processFromToQuery(url);
    } else {
        // По умолчанию — весь файл
        FileProcessor proc;
        QStringList paras = proc.readParagraphs(m_filePath);
        m_currentText = paras.join("\n\n");
        showText(m_currentText.left(300) + (m_currentText.length() > 300 ? "..." : ""));
        m_statusLabel->setText(tr("Файл: %1\nВесь текст").arg(m_filePath));
        m_playBtn->setEnabled(true);
    }
}

// ---------------------------------------------------------------
void MainWindow::processParaQuery(const QUrl &url)
{
    QUrlQuery query(url);
    int para = query.queryItemValue("para").toInt();
    if (para < 1) para = 1;

    FileProcessor proc;
    m_currentText = proc.getParagraphsFrom(m_filePath, para);

    if (m_currentText.isEmpty()) {
        showError("Параграф не найден");
        return;
    }

    QString preview = m_currentText.left(300);
    if (m_currentText.length() > 300) preview += "...";
    showText(preview);
    m_statusLabel->setText(tr("Файл: %1\nС параграфа %2").arg(m_filePath).arg(para));
    m_playBtn->setEnabled(true);
}

void MainWindow::processTitleQuery(const QUrl &url)
{
    QUrlQuery query(url);
    QString title = query.queryItemValue("title");

    FileProcessor proc;
    auto results = proc.findByTitle(m_filePath, title);

    if (results.isEmpty()) {
        showError(tr("Заголовок не найден: %1").arg(title));
        return;
    }

    if (results.size() == 1) {
        m_currentText = results.first().second;
        showText(m_currentText);
        m_statusLabel->setText(tr("Найден заголовок: %1").arg(title));
        m_playBtn->setEnabled(true);
    } else {
        showResults(results, tr("Найдено несколько вариантов. Выберите:"));
    }
}

void MainWindow::processKeywordQuery(const QUrl &url)
{
    QUrlQuery query(url);
    QString keyword = query.queryItemValue("keyword");

    FileProcessor proc;
    auto results = proc.findByKeyword(m_filePath, keyword);

    if (results.isEmpty()) {
        showError(tr("Ключевое слово не найдено: %1").arg(keyword));
        return;
    }

    showResults(results, tr("Найдено %1 совпадений. Выберите параграф:").arg(results.size()));
}

void MainWindow::processRegexQuery(const QUrl &url)
{
    QUrlQuery query(url);
    QString regex = query.queryItemValue("regex");

    FileProcessor proc;
    auto results = proc.findByRegex(m_filePath, regex);

    if (results.isEmpty()) {
        showError(tr("Регулярное выражение не дало совпадений"));
        return;
    }

    showResults(results, tr("Найдено %1 совпадений. Выберите:").arg(results.size()));
}

void MainWindow::processRangeQuery(const QUrl &url)
{
    QUrlQuery query(url);
    QString range = query.queryItemValue("range");
    QStringList parts = range.split("-");

    if (parts.size() != 2) {
        showError("Неверный формат диапазона. Используйте: range=3-7");
        return;
    }

    int from = parts[0].toInt();
    int to = parts[1].toInt();

    FileProcessor proc;
    m_currentText = proc.getParagraphsRange(m_filePath, from, to);

    if (m_currentText.isEmpty()) {
        showError("Диапазон не найден");
        return;
    }

    showText(m_currentText.left(300) + (m_currentText.length() > 300 ? "..." : ""));
    m_statusLabel->setText(tr("Файл: %1\nПараграфы %2-%3").arg(m_filePath).arg(from).arg(to));
    m_playBtn->setEnabled(true);
}

void MainWindow::processFromToQuery(const QUrl &url)
{
    QUrlQuery query(url);
    QString from = query.queryItemValue("from");
    QString to = query.queryItemValue("to");

    FileProcessor proc;
    m_currentText = proc.getFromTo(m_filePath, from, to);

    if (m_currentText.isEmpty()) {
        showError(tr("Не удалось найти диапазон от '%1' до '%2'").arg(from).arg(to));
        return;
    }

    showText(m_currentText.left(300) + (m_currentText.length() > 300 ? "..." : ""));
    m_statusLabel->setText(tr("Файл: %1\nОт '%2' до '%3'").arg(m_filePath).arg(from).arg(to));
    m_playBtn->setEnabled(true);
}

// ---------------------------------------------------------------
void MainWindow::showResults(const QList<QPair<int, QString>> &results, const QString &prompt)
{
    m_statusLabel->setText(prompt);
    m_resultsList->clear();
    m_resultsList->setVisible(true);
    m_textLabel->setVisible(false);

    for (const auto &pair : results) {
        QString preview = pair.second.left(80);
        if (pair.second.length() > 80) preview += "...";
        QListWidgetItem *item = new QListWidgetItem(
            tr("§%1: %2").arg(pair.first).arg(preview)
        );
        item->setData(Qt::UserRole, pair.second);
        m_resultsList->addItem(item);
    }

    m_playBtn->setEnabled(false);
}

void MainWindow::onResultSelected(QListWidgetItem *item)
{
    m_currentText = item->data(Qt::UserRole).toString();
    showText(m_currentText);
    m_resultsList->setVisible(false);
    m_textLabel->setVisible(true);
    m_playBtn->setEnabled(true);
    m_statusLabel->setText(tr("Выбран параграф. Нажмите ▶ для воспроизведения."));
}

// ---------------------------------------------------------------
void MainWindow::onPlayClicked()
{
    if (m_currentText.isEmpty()) {
        showError("Нет текста для озвучивания");
        return;
    }
    m_tts->say(m_currentText);
}

void MainWindow::onStopClicked()
{
    m_tts->stop();
}

void MainWindow::onTtsStateChanged(QTextToSpeech::State state)
{
    switch (state) {
    case QTextToSpeech::Speaking:
        m_statusLabel->setText(tr("🔊 Воспроизведение..."));
        m_playBtn->setEnabled(false);
        m_stopBtn->setEnabled(true);
        break;
    case QTextToSpeech::Ready:
        m_statusLabel->setText(tr("Готово к воспроизведению"));
        m_playBtn->setEnabled(true);
        m_stopBtn->setEnabled(false);
        break;
    default:
        break;
    }
}

// ---------------------------------------------------------------
void MainWindow::requestStoragePermission()
{
#ifdef Q_OS_ANDROID
    QStringList permissions;
    permissions << "android.permission.READ_EXTERNAL_STORAGE";

    // Запрашиваем каждое разрешение по одному (в Qt 6 нет синхронного запроса списка)
    for (const auto &permission : permissions) {
        QtAndroidPrivate::requestPermission(permission).result();
    }

    // Проверяем, получено ли разрешение
    auto r = QtAndroidPrivate::checkPermission("android.permission.READ_EXTERNAL_STORAGE").result();
    if (r == QtAndroidPrivate::Denied) {
        showError("Разрешение на чтение файлов отклонено.");
        return;
    }
#endif
}

void MainWindow::showError(const QString &message)
{
    m_statusLabel->setText("❌ " + message);
    m_statusLabel->setStyleSheet("color: red; font-size: 16px; padding: 10px;");
}

void MainWindow::showText(const QString &text)
{
    m_textLabel->setText(text);
}
