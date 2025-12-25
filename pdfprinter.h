#ifndef PDFPRINTER_H
#define PDFPRINTER_H

#include <QObject>
#include <QString>
#include <QPrinter>
#include <QPdfDocument>


class PdfPrinter : public QObject
{
    Q_OBJECT

public:
    explicit PdfPrinter(QObject *parent = nullptr);

    bool print(const QString &filePath,
               const QString &printerName,
               QPrinter::ColorMode colorMode,
               QPrinter::DuplexMode duplexMode);

signals:
    void progress(int currentPage, int totalPages);
    void error(const QString &message);

private:
    QPdfDocument pdfDocument;
};

#endif // PDFPRINTER_H
