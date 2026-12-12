#include "docxreader.h"
#include <QXmlStreamReader>
#include <QFile>

DocxReader::DocxReader() {}

bool DocxReader::isValidDocx(const QString &filePath)
{
    QuaZip zip(filePath);
    if (!zip.open(QuaZip::mdUnzip)) return false;
    bool hasDocument = zip.setCurrentFile("word/document.xml");
    zip.close();
    return hasDocument;
}

QString DocxReader::extractText(const QString &filePath)
{
    QuaZip zip(filePath);
    if (!zip.open(QuaZip::mdUnzip)) {
        return QString();
    }

    if (!zip.setCurrentFile("word/document.xml")) {
        zip.close();
        return QString();
    }

    QuaZipFile file(&zip);
    if (!file.open(QIODevice::ReadOnly)) {
        zip.close();
        return QString();
    }

    QByteArray xmlData = file.readAll();
    file.close();
    zip.close();

    QXmlStreamReader xml(xmlData);
    QString result;
    QString currentParagraph;
    bool inParagraph = false;

    while (!xml.atEnd() && !xml.hasError()) {
        QXmlStreamReader::TokenType token = xml.readNext();

        if (token == QXmlStreamReader::StartElement) {
            if (xml.name() == QLatin1String("p")) {
                inParagraph = true;
                currentParagraph.clear();
            } else if (xml.name() == QLatin1String("t") && inParagraph) {
                currentParagraph += xml.readElementText();
            }
        } else if (token == QXmlStreamReader::EndElement) {
            if (xml.name() == QLatin1String("p")) {
                if (!currentParagraph.trimmed().isEmpty()) {
                    result += currentParagraph.trimmed() + "\n\n";
                }
                inParagraph = false;
            }
        }
    }

    return result.trimmed();
}
