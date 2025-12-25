#include "printerjob.h"
#include <QPdfDocument>
#include <QPainter>
#include <QDebug>
#include <QApplication>

PrinterJob::PrinterJob(const QString &filePath, QPrinter *printer, QObject *parent)
    : QObject(parent)
    , m_filePath(filePath)
    , m_printer(printer)
    , m_finished(false)
    , m_success(false)
    , m_pagesPrinted(0)
    , m_totalPages(0)
{
    m_statusTimer = new QTimer(this);
    m_statusTimer->setInterval(500); // Check every 500ms
    connect(m_statusTimer, &QTimer::timeout, this, &PrinterJob::checkPrintStatus);
}

PrinterJob::~PrinterJob()
{
    if (m_statusTimer->isActive()) {
        m_statusTimer->stop();
    }
}

void PrinterJob::start()
{
    m_finished = false;
    m_success = false;
    m_error.clear();

    // Count total pages first
    QPdfDocument doc;
    if (doc.load(m_filePath) == QPdfDocument::Error::None) {
        m_totalPages = doc.pageCount() * m_printer->copyCount();
        doc.close();
    }

    // Start printing in background
    QTimer::singleShot(0, this, [this]() {
        m_success = printDocument();
        m_finished = true;

        if (m_success) {
            emit finished(true);
        } else {
            emit finished(false);
            emit error(m_error);
        }
    });

    // Start status timer
    m_statusTimer->start();
    emit started();
}

void PrinterJob::cancel()
{
    // Note: QPrinter doesn't have a cancel() method
    // We can only stop our own processing
    m_statusTimer->stop();
    m_finished = true;
    m_success = false;
    m_error = "Cancelled by user";
}

bool PrinterJob::isFinished() const
{
    return m_finished;
}

bool PrinterJob::wasSuccessful() const
{
    return m_success;
}

QString PrinterJob::errorString() const
{
    return m_error;
}

bool PrinterJob::printDocument()
{
    QFileInfo fileInfo(m_filePath);
    if (!fileInfo.exists()) {
        m_error = QString("Datoteka ne obstaja: %1").arg(m_filePath);
        return false;
    }

    // Load PDF document
    QPdfDocument pdfDocument;
    QPdfDocument::Error error = pdfDocument.load(m_filePath);
    if (error != QPdfDocument::Error::None) {
        m_error = QString("Napaka pri nalaganju PDF: %1").arg(m_filePath);
        return false;
    }

    // Start painting
    QPainter painter;
    if (!painter.begin(m_printer)) {
        m_error = "Napaka pri inicializaciji printerja";
        pdfDocument.close();
        return false;
    }

    // Get printer resolution
    QRectF pageRect = m_printer->pageRect(QPrinter::DevicePixel);

    // Render each page
    for (int page = 0; page < pdfDocument.pageCount(); ++page) {
        if (page > 0) {
            if (!m_printer->newPage()) {
                m_error = "Napaka pri ustvarjanju nove strani";
                painter.end();
                pdfDocument.close();
                return false;
            }
        }

        // Render PDF page to image
        QSize imageSize(1240, 1754); // A4 at ~150 DPI
        QImage pageImage = pdfDocument.render(page, imageSize);

        if (pageImage.isNull()) {
            // Try smaller size
            pageImage = pdfDocument.render(page, QSize(620, 877));

            if (pageImage.isNull()) {
                m_error = QString("Napaka pri upodabljanju strani %1").arg(page + 1);
                painter.end();
                pdfDocument.close();
                return false;
            }
        }

        // Calculate scaling
        qreal xScale = pageRect.width() / pageImage.width();
        qreal yScale = pageRect.height() / pageImage.height();
        qreal scale = qMin(xScale, yScale);

        // Center image
        qreal xPos = pageRect.left() + (pageRect.width() - pageImage.width() * scale) / 2;
        qreal yPos = pageRect.top() + (pageRect.height() - pageImage.height() * scale) / 2;

        QRectF targetRect(xPos, yPos,
                          pageImage.width() * scale,
                          pageImage.height() * scale);

        // Draw the image
        painter.drawImage(targetRect, pageImage);

        // Update progress
        m_pagesPrinted += m_printer->copyCount();
        emit progress(m_pagesPrinted, m_totalPages);

        // Check for cancellation
        if (m_finished) {
            painter.end();
            pdfDocument.close();
            return false;
        }

        // Process events to keep UI responsive
        QCoreApplication::processEvents();
    }

    painter.end();
    pdfDocument.close();

    // Wait a bit for printer to process
    QThread::msleep(1000);
    return true;
}

void PrinterJob::onPrintFinished()
{
    m_statusTimer->stop();
    m_finished = true;
    m_success = true;
    emit finished(true);
}

void PrinterJob::onPrintError()
{
    m_statusTimer->stop();
    m_finished = true;
    m_success = false;
    m_error = "Printer error";
    emit finished(false);
}

void PrinterJob::checkPrintStatus()
{
    // This is a placeholder - in reality, we'd need platform-specific
    // code to check printer queue status
    emit progress(m_pagesPrinted, m_totalPages);
}
