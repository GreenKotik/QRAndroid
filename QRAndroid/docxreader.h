#ifndef DOCXREADER_H
#define DOCXREADER_H

#include <QString>

class DocxReader
{
public:
    DocxReader();

    // Извлекает весь текст из .docx файла
    QString extractText(const QString &filePath);

    // Проверка валидности файла
    static bool isValidDocx(const QString &filePath);
};

#endif // DOCXREADER_H
