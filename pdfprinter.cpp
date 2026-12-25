#include "pdfprinter.h"

#include <QPainter>
#include <QPdfDocument>
#include <QPrinter>

bool PdfPrinter::drawDocument(QPdfDocument &document, QPrinter &printer, QPainter &painter,
                              bool &hasPages, const std::function<bool()> &canContinue)
{
    const QRectF printableArea = printer.pageLayout().paintRectPixels(printer.resolution());
    if (printableArea.isEmpty() || document.pageCount() == 0) {
        return false;
    }

    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    for (int page = 0; page < document.pageCount(); ++page) {
        if (!canContinue()) {
            return false;
        }

        QSizeF pageSize = document.pagePointSize(page);
        if (pageSize.isEmpty()) {
            return false;
        }

        pageSize.scale(printableArea.size(), Qt::KeepAspectRatio);
        QRectF target(QPointF(), pageSize);
        target.moveCenter(printableArea.center());

        // Limit raster size on high-resolution printers while retaining the PDF aspect ratio.
        const qreal rasterScale = qMin(1.0, 300.0 / printer.resolution());
        const QSize rasterSize(qMax(1, qRound(pageSize.width() * rasterScale)),
                               qMax(1, qRound(pageSize.height() * rasterScale)));
        QImage rendered = document.render(page, rasterSize);
        if (rendered.isNull()) {
            return false;
        }

        if (hasPages && !printer.newPage()) {
            return false;
        }

        // PDF transparency should be printed on white paper, including in grayscale.
        if (printer.colorMode() == QPrinter::GrayScale) {
            QImage flattened(rasterSize, QImage::Format_RGB32);
            flattened.fill(Qt::white);
            QPainter compositor(&flattened);
            compositor.drawImage(0, 0, rendered);
            compositor.end();
            rendered = flattened.convertToFormat(QImage::Format_Grayscale8);
        }

        painter.drawImage(target, rendered);
        hasPages = true;
    }
    return true;
}
