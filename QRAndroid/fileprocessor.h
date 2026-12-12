#ifndef FILEPROCESSOR_H
#define FILEPROCESSOR_H

#include <QString>
#include <QStringList>
#include <QPair>

class FileProcessor
{
public:
    FileProcessor();

    // Читает файл (автоопределение формата: .txt или .docx)
    QStringList readParagraphs(const QString &filePath);

    // === Поиск по номеру ===
    QString getParagraph(const QString &filePath, int paraNumber);
    QString getParagraphsFrom(const QString &filePath, int startPara);
    QString getParagraphsRange(const QString &filePath, int from, int to);

    // === Умный поиск ===
    // Возвращает список пар (номер_параграфа, текст)
    QList<QPair<int, QString>> findByTitle(const QString &filePath, const QString &title);
    QList<QPair<int, QString>> findByKeyword(const QString &filePath, const QString &keyword);
    QList<QPair<int, QString>> findByRegex(const QString &filePath, const QString &regex);

    // Поиск с ограничением "от" и "до"
    QString getFromTo(const QString &filePath, const QString &fromTitle, const QString &toTitle);

    // Проверка существования файла
    static bool fileExists(const QString &filePath);

private:
    QString readFileContent(const QString &filePath);
};

#endif // FILEPROCESSOR_H
