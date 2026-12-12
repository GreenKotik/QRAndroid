#include "fileprocessor.h"
#include <QFile>
#include <QTextStream>
#include <QFileInfo>
#include <QRegularExpression>
#include <QStringConverter>

FileProcessor::FileProcessor() {}

QString FileProcessor::readFileContent(const QString &filePath)
{
    QFileInfo fi(filePath);
    QString ext = fi.suffix().toLower();

        // .txt и другие текстовые форматы
        QFile file(filePath);
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
            return QString();

        QTextStream in(&file);
        in.setEncoding(QStringConverter::Utf8);
        return in.readAll();
}

QStringList FileProcessor::readParagraphs(const QString &filePath)
{
    QString content = readFileContent(filePath);
    if (content.isEmpty()) return QStringList();

    QStringList paragraphs;
    if (content.contains("\n\n")) {
        paragraphs = content.split("\n\n", Qt::SkipEmptyParts);
    } else {
        paragraphs = content.split("\n", Qt::SkipEmptyParts);
    }

    for (int i = 0; i < paragraphs.size(); ++i) {
        paragraphs[i] = paragraphs[i].trimmed();
    }

    return paragraphs;
}

QString FileProcessor::getParagraph(const QString &filePath, int paraNumber)
{
    QStringList paragraphs = readParagraphs(filePath);
    if (paraNumber < 1 || paraNumber > paragraphs.size())
        return QString();
    return paragraphs.at(paraNumber - 1);
}

QString FileProcessor::getParagraphsFrom(const QString &filePath, int startPara)
{
    QStringList paragraphs = readParagraphs(filePath);
    if (startPara < 1 || startPara > paragraphs.size())
        return QString();

    QString result;
    for (int i = startPara - 1; i < paragraphs.size(); ++i) {
        result += paragraphs.at(i) + "\n\n";
    }
    return result.trimmed();
}

QString FileProcessor::getParagraphsRange(const QString &filePath, int from, int to)
{
    QStringList paragraphs = readParagraphs(filePath);
    if (from < 1) from = 1;
    if (to > paragraphs.size()) to = paragraphs.size();
    if (from > to) return QString();

    QString result;
    for (int i = from - 1; i < to; ++i) {
        result += paragraphs.at(i) + "\n\n";
    }
    return result.trimmed();
}

// === Умный поиск ===

QList<QPair<int, QString>> FileProcessor::findByTitle(const QString &filePath, const QString &title)
{
    QStringList paragraphs = readParagraphs(filePath);
    QList<QPair<int, QString>> results;

    for (int i = 0; i < paragraphs.size(); ++i) {
        const QString &para = paragraphs.at(i);
        // Заголовок обычно короткий и может начинаться с "Глава", "Раздел", цифр и т.д.
        if (para.startsWith(title, Qt::CaseInsensitive) ||
            para.contains(title, Qt::CaseInsensitive)) {
            results.append(qMakePair(i + 1, para));
        }
    }

    return results;
}

QList<QPair<int, QString>> FileProcessor::findByKeyword(const QString &filePath, const QString &keyword)
{
    QStringList paragraphs = readParagraphs(filePath);
    QList<QPair<int, QString>> results;

    for (int i = 0; i < paragraphs.size(); ++i) {
        const QString &para = paragraphs.at(i);
        if (para.contains(keyword, Qt::CaseInsensitive)) {
            results.append(qMakePair(i + 1, para));
        }
    }

    return results;
}

QList<QPair<int, QString>> FileProcessor::findByRegex(const QString &filePath, const QString &regex)
{
    QStringList paragraphs = readParagraphs(filePath);
    QList<QPair<int, QString>> results;

    QRegularExpression re(regex, QRegularExpression::CaseInsensitiveOption);
    if (!re.isValid()) return results;

    for (int i = 0; i < paragraphs.size(); ++i) {
        const QString &para = paragraphs.at(i);
        if (re.match(para).hasMatch()) {
            results.append(qMakePair(i + 1, para));
        }
    }

    return results;
}

QString FileProcessor::getFromTo(const QString &filePath, const QString &fromTitle, const QString &toTitle)
{
    QStringList paragraphs = readParagraphs(filePath);
    int fromIdx = -1, toIdx = -1;

    for (int i = 0; i < paragraphs.size(); ++i) {
        if (fromIdx == -1 && paragraphs.at(i).contains(fromTitle, Qt::CaseInsensitive)) {
            fromIdx = i;
        }
        if (paragraphs.at(i).contains(toTitle, Qt::CaseInsensitive)) {
            toIdx = i;
            break;
        }
    }

    if (fromIdx == -1 || toIdx == -1 || fromIdx > toIdx)
        return QString();

    QString result;
    for (int i = fromIdx; i <= toIdx; ++i) {
        result += paragraphs.at(i) + "\n\n";
    }
    return result.trimmed();
}

bool FileProcessor::fileExists(const QString &filePath)
{
    return QFileInfo::exists(filePath);
}
