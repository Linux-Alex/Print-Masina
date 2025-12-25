#include "pdfprinter.h"
#include <QPainter>
#include <QPrintDialog>

PdfPrinter::PdfPrinter(QObject *parent)
    : QObject(parent)
{

}

bool PdfPrinter::print(const QString &filePath, const QString &printerName, QPrinter::ColorMode colorMode, QPrinter::DuplexMode duplexMode)
{
    // Load PDF
    if (pdfDocument.load(filePath) != QPdfDocument::Error::None) {
        emit error(QString("Napaka pri nalaganju PDF: %1").arg(filePath));
        return false;
    }

    // Setup printer
    QPrinter printer(QPrinter::HighResolution);
    printer.setPrinterName(printerName);
    printer.setColorMode(colorMode);
    printer.setDuplex(duplexMode);
    printer.setFullPage(true);

    // Show print dialog
    QPrintDialog printDialog(&printer);
    if (printDialog.exec() != QDialog::Accepted) {
        return false;
    }

    // Start painting
    QPainter painter;
    if (!painter.begin(&printer)) {
        emit error("Napaka pri inicializaciji printerja");
        return false;
    }

    // Print all pages
    int pageCount = pdfDocument.pageCount();
    for (int page = 0; page < pageCount; ++page) {
        emit progress(page + 1, pageCount);

        // Get page as image
        QSizeF pageSize = pdfDocument.pagePointSize(page);
        QRectF pageRect(0, 0, pageSize.width(), pageSize.height());

        // Scale to fit printer page
        QRectF printerRect = printer.pageRect(QPrinter::DevicePixel);
        QImage pageImage = pdfDocument.render(page, printerRect.size().toSize());

        if (!pageImage.isNull()) {
            painter.drawImage(printerRect, pageImage);
        }

        // Create new page if not the last one
        if (page < pageCount - 1) {
            if (!printer.newPage()) {
                emit error("Napaka pri ustvarjanju nove strani");
                break;
            }
        }
    }

    painter.end();
    pdfDocument.close();
    return true;
}
