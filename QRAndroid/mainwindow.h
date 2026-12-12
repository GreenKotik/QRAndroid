#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QLabel>
#include <QPushButton>
#include <QTextToSpeech>
#include <QUrl>
#include <QListWidget>

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

    void handleUri(const QUrl &url);

private slots:
    void onPlayClicked();
    void onStopClicked();
    void onTtsStateChanged(QTextToSpeech::State state);
    void onResultSelected(QListWidgetItem *item);

private:
    void requestStoragePermission();
    void showError(const QString &message);
    void showText(const QString &text);
    void showResults(const QList<QPair<int, QString>> &results, const QString &prompt);

    // Парсинг URI
    void processParaQuery(const QUrl &url);
    void processTitleQuery(const QUrl &url);
    void processKeywordQuery(const QUrl &url);
    void processRegexQuery(const QUrl &url);
    void processRangeQuery(const QUrl &url);
    void processFromToQuery(const QUrl &url);

    QLabel          *m_statusLabel;
    QLabel          *m_textLabel;
    QListWidget     *m_resultsList;
    QPushButton     *m_playBtn;
    QPushButton     *m_stopBtn;

    QTextToSpeech   *m_tts;

    QString          m_currentText;
    QString          m_filePath;
};

#endif // MAINWINDOW_H
