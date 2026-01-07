#include "mainwindow.h"
#include "./ui_mainwindow.h"
#include "printprogressdialog.h"
#include "settingsmanager.h"
#include "platformintegration.h"
#include <QFileDialog>
#include <QPrinterInfo>
#include <QMessageBox>
#include <QListWidgetItem>
#include <QDebug>
#include <QTimer>
#include <QThread>
#include <QPdfDocument>
#include <QPrintDialog>
#include <QPainter>
#include <QCloseEvent>
#include <QShowEvent>
#include <QStatusBar>
#include <QMenu>
#include <QInputDialog>
#include <QPageSetupDialog>
#include <QSpinBox>
#include <QCheckBox>
#include <QPageSize>
#include <QThreadPool>
#include <QRunnable>
#include <QFutureWatcher>
#include <QPrinter>
#include <QElapsedTimer>
#include <QToolBar>
#include <QDragEnterEvent>
#include <QDragMoveEvent>
#include <QDragLeaveEvent>
#include <QDropEvent>
#include <QMimeData>
#include <QUrl>
#include <QFileInfo>

MainWindow::MainWindow(QWidget *parent, const QStringList &files)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , progressDialog(nullptr)
    , printingInProgress(false)
    , statusLabel(nullptr)
    , statsLabel(nullptr)
    , platformIntegration(new PlatformIntegration(this))
{
    ui->setupUi(this);

    // Load settings before setting up UI

    setupConnections();
    loadSettings();
    setupUi();
    loadInitialFiles(files);

    // Enable drag and drop
    setAcceptDrops(true);
    ui->listFilesToPrint->setAcceptDrops(true);
    ui->listFilesToPrint->setDragDropMode(QAbstractItemView::DropOnly);

    // Create menu
    createMenus();

    // Update status bar
    updateStatusBar();
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::onAddFiles()
{
    QStringList files = QFileDialog::getOpenFileNames(
        this,
        "Izberi PDF datoteke",
        QDir::homePath(),
        "PDF datoteke (*.pdf);;Vse datoteke (*.*)"
        );

    addFilesToList(files);
}

void MainWindow::onRemoveSelected()
{
    QList<QListWidgetItem*> selectedItems = ui->listFilesToPrint->selectedItems();

    for (QListWidgetItem *item : selectedItems) {
        QString filePath = item->data(Qt::UserRole).toString();
        if (filePath.isEmpty()) {
            filePath = item->text();
        }
        currentFiles.removeAll(filePath);
        delete item;
    }

    updatePrintButtonState();
}

void MainWindow::onClearList()
{
    ui->listFilesToPrint->clear();
    currentFiles.clear();

    updatePrintButtonState();
}

void MainWindow::onPrint()
{
    if (currentFiles.isEmpty() || printingInProgress) {
        return;
    }

    if (selectedPrinter.isEmpty()) {
        QMessageBox::warning(this, "PrintMašina", "Prosimo izberite tiskalnik!");
        return;
    }

    // Ask for confirmation
    QMessageBox::StandardButton reply = QMessageBox::question(
        this,
        "Potrditev tiskanja",
        QString("Ali želite natisniti %1 datotek?\n\nTiskalnik: %2")
            .arg(currentFiles.size())
            .arg(selectedPrinter),
        QMessageBox::Yes | QMessageBox::No
        );

    if (reply == QMessageBox::Yes) {
        printFiles();
    }
}

void MainWindow::updatePrintButtonState()
{
    bool hasFiles = !currentFiles.isEmpty();
    bool hasSelection = !ui->listFilesToPrint->selectedItems().isEmpty();
    bool isPrinting = printingInProgress;

    ui->btnPrint->setEnabled(hasFiles && !isPrinting);
    ui->btnRemove->setEnabled(hasSelection && !isPrinting);
    ui->btnClear->setEnabled(hasFiles && !isPrinting);
    ui->btnAdd->setEnabled(!isPrinting);
    ui->cmbPrinterList->setEnabled(!isPrinting);
    ui->radioColor->setEnabled(!isPrinting);
    ui->radioGrayscale->setEnabled(!isPrinting);
    ui->radioOneDuplex->setEnabled(!isPrinting);
    ui->radioDuplexBoth->setEnabled(!isPrinting);

    // Update print button text with count
    if (isPrinting) {
        ui->btnPrint->setText("TISKANJE V TEKU...");
    }
    else if(hasFiles) {
        ui->btnPrint->setText(QString("TISKAJ (%1)").arg(currentFiles.size()));
    }
    else {
        ui->btnPrint->setText("TISKAJ");
    }

    // Debug output to verify
    qDebug() << "updatePrintButtonState called:";
    qDebug() << "  hasFiles:" << hasFiles;
    qDebug() << "  hasSelection:" << hasSelection;
    qDebug() << "  isPrinting:" << isPrinting;
    qDebug() << "  btnRemove enabled:" << ui->btnRemove->isEnabled();
}

void MainWindow::onPrinterChanged(int index)
{
    if(index >= 0) {
        selectedPrinter = ui->cmbPrinterList->itemText(index);
        qDebug() << "[INFO] Selected printer:" << selectedPrinter;
    }
}

void MainWindow::onColorModeChanged(bool checked)
{
    if (!checked) return;

    if (ui->radioColor->isChecked()) {
        colorMode = QPrinter::Color;
        qDebug() << "Color mode: Color";
    } else {
        colorMode = QPrinter::GrayScale;
        qDebug() << "Color mode: Grayscale";
    }
}

void MainWindow::onDuplexModeChanged(bool checked)
{
    if (!checked) return;

    if (ui->radioOneDuplex->isChecked()) {
        duplexMode = QPrinter::DuplexNone;
        qDebug() << "Duplex mode: One-sided";
    } else {
        duplexMode = QPrinter::DuplexAuto;
        qDebug() << "Duplex mode: Two-sided";
    }
}

void MainWindow::onFilesListOrderChanged()
{
    // Update currentFiles list to match the new order
    currentFiles.clear();
    for (int i = 0; i < ui->listFilesToPrint->count(); ++i) {
        QListWidgetItem *item = ui->listFilesToPrint->item(i);
        currentFiles.append(item->text());
    }
}

void MainWindow::setupUi()
{
    // Enable drag and drop
    setAcceptDrops(true);

    // Get available printers
    QStringList printers = QPrinterInfo::availablePrinterNames();
    ui->cmbPrinterList->addItems(printers);

    // Set default printer if available
    QPrinterInfo defaultPrinter = QPrinterInfo::defaultPrinter();
    if(!defaultPrinter.isNull()) {
        int index = ui->cmbPrinterList->findText(defaultPrinter.printerName());

        if(index >= 0) {
            ui->cmbPrinterList->setCurrentIndex(index);
            selectedPrinter = defaultPrinter.printerName();
        }
    }

    // Set initial button state
    updatePrintButtonState();
}

void MainWindow::loadInitialFiles(const QStringList &files)
{
    addFilesToList(files);
}

void MainWindow::setupConnections()
{
    // File list buttons
    connect(ui->btnAdd, &QPushButton::clicked, this, &MainWindow::onAddFiles);
    connect(ui->btnRemove, &QPushButton::clicked, this, &MainWindow::onRemoveSelected);
    connect(ui->btnClear, &QPushButton::clicked, this, &MainWindow::onClearList);

    // Printer selection
    connect(ui->cmbPrinterList, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::onPrinterChanged);

    // Print button
    connect(ui->btnPrint, &QPushButton::clicked, this, &MainWindow::onPrint);

    // Color mode
    connect(ui->radioColor, &QRadioButton::toggled, this, &MainWindow::onColorModeChanged);
    connect(ui->radioGrayscale, &QRadioButton::toggled, this, &MainWindow::onColorModeChanged);

    // Duplex mode
    connect(ui->radioOneDuplex, &QRadioButton::toggled, this, &MainWindow::onDuplexModeChanged);
    connect(ui->radioDuplexBoth, &QRadioButton::toggled, this, &MainWindow::onDuplexModeChanged);

    // Track when files are reordered
    connect(ui->listFilesToPrint->model(), &QAbstractItemModel::rowsMoved,
            this, &MainWindow::onFilesListOrderChanged);

    // Connect settings button to advanced settings
    connect(ui->btnSettings, &QPushButton::clicked, this, &MainWindow::onAdvancedSettings);

    // Platform integration status change
    connect(platformIntegration, &PlatformIntegration::installationStatusChanged,
            this, &MainWindow::onIntegrationStatusChanged);

    // Connect iternal move to update file list order
    connect(ui->listFilesToPrint->model(), &QAbstractItemModel::rowsMoved,
            this, &MainWindow::updateFileListOrder);

    // Connect selection change to update button state
    connect(ui->listFilesToPrint, &QListWidget::itemSelectionChanged,
            this, &MainWindow::updatePrintButtonState);
}

void MainWindow::updateFileListOrder()
{
    // Update currentFiles list to match the new order
    currentFiles.clear();
    for (int i = 0; i < ui->listFilesToPrint->count(); ++i) {
        QListWidgetItem *item = ui->listFilesToPrint->item(i);
        QString filePath = item->data(Qt::UserRole).toString();
        if (!filePath.isEmpty()) {
            currentFiles.append(filePath);
        } else {
            // Fallback to text if no UserRole data
            currentFiles.append(item->text());
        }
    }
}

void MainWindow::onAdvancedSettings()
{
    SettingsManager& settings = SettingsManager::instance();

    // Create dialog for advanced settings
    QDialog dialog(this);
    dialog.setWindowTitle("Napredne nastavitve tiskanja");
    dialog.setFixedSize(400, 300);

    QVBoxLayout *mainLayout = new QVBoxLayout(&dialog);

    // Paper size
    QHBoxLayout *paperLayout = new QHBoxLayout();
    QLabel *paperLabel = new QLabel("Velikost papirja:", &dialog);
    QComboBox *paperCombo = new QComboBox(&dialog);
    paperCombo->addItems({"A4", "A3", "Letter", "Legal", "A5"});
    paperCombo->setCurrentText(settings.paperSize());
    paperLayout->addWidget(paperLabel);
    paperLayout->addWidget(paperCombo);
    mainLayout->addLayout(paperLayout);

    // Copies
    QHBoxLayout *copiesLayout = new QHBoxLayout();
    QLabel *copiesLabel = new QLabel("Število kopij:", &dialog);
    QSpinBox *copiesSpin = new QSpinBox(&dialog);
    copiesSpin->setRange(1, 99);
    copiesSpin->setValue(settings.copies());
    copiesLayout->addWidget(copiesLabel);
    copiesLayout->addWidget(copiesSpin);
    mainLayout->addLayout(copiesLayout);

    // Orientation
    QHBoxLayout *orientationLayout = new QHBoxLayout();
    QLabel *orientationLabel = new QLabel("Usmerjenost:", &dialog);
    QComboBox *orientationCombo = new QComboBox(&dialog);
    orientationCombo->addItems({"Portrait", "Landscape"});
    orientationCombo->setCurrentText(settings.orientation());
    orientationLayout->addWidget(orientationLabel);
    orientationLayout->addWidget(orientationCombo);
    mainLayout->addLayout(orientationLayout);

    // Show preview checkbox
    QCheckBox *previewCheck = new QCheckBox("Prikaži predogled pred tiskanjem", &dialog);
    previewCheck->setChecked(settings.showPreview());
    mainLayout->addWidget(previewCheck);

    // Buttons
    QHBoxLayout *buttonLayout = new QHBoxLayout();
    QPushButton *saveButton = new QPushButton("Shrani", &dialog);
    QPushButton *cancelButton = new QPushButton("Prekliči", &dialog);
    buttonLayout->addStretch();
    buttonLayout->addWidget(saveButton);
    buttonLayout->addWidget(cancelButton);
    mainLayout->addLayout(buttonLayout);

    // Connect buttons
    connect(saveButton, &QPushButton::clicked, &dialog, &QDialog::accept);
    connect(cancelButton, &QPushButton::clicked, &dialog, &QDialog::reject);

    if (dialog.exec() == QDialog::Accepted) {
        settings.setPaperSize(paperCombo->currentText());
        settings.setCopies(copiesSpin->value());
        settings.setOrientation(orientationCombo->currentText());
        settings.setShowPreview(previewCheck->isChecked());

        QMessageBox::information(this, "PrintMašina",
                                 "Nastavitve shranjene.\n"
                                 "Uveljavile se bodo ob naslednjem tiskanju.");
    }
}


void MainWindow::retranslateUi()
{

}

void MainWindow::printFiles()
{
    if (currentFiles.isEmpty() || printingInProgress) {
        return;
    }

    if (selectedPrinter.isEmpty()) {
        QMessageBox::warning(this, "PrintMašina", "Prosimo izberite tiskalnik!");
        return;
    }

    SettingsManager& settings = SettingsManager::instance();

    // Use the settings from the UI (no additional dialog)
    int copies = settings.copies();

    // Ask for confirmation with current settings
    QString settingsSummary = QString(
                                  "Ali želite natisniti %1 datotek?\n\n"
                                  "Nastavitve tiskanja:\n"
                                  "• Tiskalnik: %2\n"
                                  "• Kopije: %3\n"
                                  "• Barvni način: %4\n"
                                  "• Duplex: %5\n"
                                  "• Velikost papirja: %6\n"
                                  "• Usmerjenost: %7"
                                  ).arg(currentFiles.size())
                                  .arg(selectedPrinter)
                                  .arg(copies)
                                  .arg(colorMode == QPrinter::Color ? "Barvno" : "Sivo")
                                  .arg(duplexMode == QPrinter::DuplexAuto ? "Obojestransko" : "Enostransko")
                                  .arg(settings.paperSize())
                                  .arg(settings.orientation());

    QMessageBox::StandardButton reply = QMessageBox::question(
        this,
        "Potrditev tiskanja",
        settingsSummary,
        QMessageBox::Yes | QMessageBox::Cancel
        );

    if (reply != QMessageBox::Yes) {
        return; // User canceled
    }

    // Optional: Show preview if enabled
    if (settings.showPreview()) {
        QMessageBox::StandardButton preview = QMessageBox::question(
            this,
            "Predogled",
            "Ali želite videti predogled pred tiskanjem?",
            QMessageBox::Yes | QMessageBox::No | QMessageBox::Cancel
            );

        if (preview == QMessageBox::Cancel) {
            return;
        }
    }

    // Start printing
    printingInProgress = true;
    ui->btnPrint->setEnabled(false);
    ui->btnPrint->setText("TISKANJE V TEKU...");

    // Create progress dialog
    progressDialog = new PrintProgressDialog(currentFiles.size(), this);
    connect(progressDialog, &PrintProgressDialog::canceled,
            this, &MainWindow::onPrintCanceled);

    progressDialog->show();

    // Use a QTimer to process files sequentially without blocking UI
    QTimer::singleShot(100, this, [this, copies]() {
        printFilesSequentially(copies);
    });
}

void MainWindow::printFilesSequentially(int copies)
{
    int successful = 0;
    int failed = 0;
    int totalPages = 0;

    for (int i = 0; i < currentFiles.size(); ++i) {
        if (progressDialog && progressDialog->wasCanceled()) {
            break;
        }

        QString filePath = currentFiles[i];

        if (progressDialog) {
            QFileInfo info(filePath);
            progressDialog->setCurrentFile(info.fileName());
            progressDialog->setProgress(i);
            QApplication::processEvents(); // Keep UI responsive
        }

        // Create new printer for each file with current settings
        QPrinter printer(QPrinter::HighResolution);
        printer.setPrinterName(selectedPrinter);
        printer.setColorMode(colorMode);  // Make sure to use the colorMode from UI
        printer.setDuplex(duplexMode);    // Make sure to use the duplexMode from UI
        printer.setPageSize(SettingsManager::instance().getPageSize());
        printer.setCopyCount(copies);

        if (SettingsManager::instance().orientation() == "Landscape") {
            printer.setPageOrientation(QPageLayout::Landscape);
        } else {
            printer.setPageOrientation(QPageLayout::Portrait);
        }

        qDebug() << "Printing file" << filePath << "with color mode:"
                 << (colorMode == QPrinter::Color ? "Color" : "Grayscale")
                 << "duplex mode:"
                 << (duplexMode == QPrinter::DuplexAuto ? "Auto" : "None");

        // Print this file
        bool success = printPdfFile(filePath, printer);

        if (success) {
            successful++;

            // Count pages
            QPdfDocument doc;
            if (doc.load(filePath) == QPdfDocument::Error::None) {
                totalPages += doc.pageCount() * copies;
                doc.close();
            }

            // Wait a bit between files to ensure printer processes them
            QElapsedTimer timer;
            timer.start();
            while (timer.elapsed() < 2000) { // Wait 2 seconds between files
                QCoreApplication::processEvents();

                // Check for cancellation during wait
                if (progressDialog && progressDialog->wasCanceled()) {
                    break;
                }
            }
        } else {
            failed++;
        }
    }

    // Update statistics
    SettingsManager::instance().incrementTotalFilesPrinted(successful);
    SettingsManager::instance().incrementTotalPagesPrinted(totalPages);

    // Show results
    if (progressDialog) {
        progressDialog->setProgress(currentFiles.size());
        progressDialog->close();

        QString message;
        if (progressDialog->wasCanceled()) {
            message = QString("Tiskanje preklicano.\n"
                              "Uspešno natisnjenih: %1\n"
                              "Neuspešnih: %2\n"
                              "Skupaj strani: %3")
                          .arg(successful).arg(failed).arg(totalPages);
        } else {
            message = QString("Tiskanje končano!\n"
                              "Uspešno natisnjenih: %1\n"
                              "Neuspešnih: %2\n"
                              "Skupaj strani: %3")
                          .arg(successful).arg(failed).arg(totalPages);
        }

        QMessageBox::information(this, "PrintMašina - Rezultat", message);

        delete progressDialog;
        progressDialog = nullptr;
    }

    printingInProgress = false;
    updatePrintButtonState();
    updateStatusBar();
}

bool MainWindow::printPdfFile(const QString &filePath, QPrinter &printer)
{
    QFileInfo fileInfo(filePath);
    if (!fileInfo.exists()) {
        qWarning() << "File does not exist:" << filePath;
        return false;
    }

    // Debug output
    qDebug() << "Printing file:" << filePath;
    qDebug() << "Printer color mode:" << (printer.colorMode() == QPrinter::Color ? "Color" : "Grayscale");
    qDebug() << "Printer name:" << printer.printerName();

    // Load PDF document
    QPdfDocument pdfDocument;
    QPdfDocument::Error error = pdfDocument.load(filePath);
    if (error != QPdfDocument::Error::None) {
        qWarning() << "Failed to load PDF:" << filePath << "Error:" << error;
        return false;
    }

    // Start painting
    QPainter painter;
    if (!painter.begin(&printer)) {
        qWarning() << "Failed to start painting on printer";
        pdfDocument.close();
        return false;
    }

    // Get printer resolution
    QRectF pageRect = printer.pageRect(QPrinter::DevicePixel);

    // Render each page
    bool success = true;
    for (int page = 0; page < pdfDocument.pageCount(); ++page) {
        if (page > 0) {
            if (!printer.newPage()) {
                qWarning() << "Failed to create new page";
                success = false;
                break;
            }
        }

        QSize imageSize(1240, 1754); // A4 at ~150 DPI
        QImage pageImage = pdfDocument.render(page, imageSize);

        if (pageImage.isNull()) {
            imageSize = QSize(620, 877);
            pageImage = pdfDocument.render(page, imageSize);

            if (pageImage.isNull()) {
                qWarning() << "Failed to render page" << page;
                pageImage = QImage(imageSize, QImage::Format_RGB32);
                pageImage.fill(Qt::white);
                QPainter imgPainter(&pageImage);
                imgPainter.setPen(Qt::black);
                imgPainter.drawText(100, 100,
                                    QString("Stran %1 - %2").arg(page + 1).arg(fileInfo.fileName()));
                imgPainter.end();
            }
        }

        // Debug: Check the original image
        qDebug() << "Page" << page << "image format:" << pageImage.format();
        qDebug() << "Page" << page << "image has alpha channel:" << pageImage.hasAlphaChannel();

        // If grayscale mode is selected
        if (printer.colorMode() == QPrinter::GrayScale) {
            // First, check if the image is already in a format we can work with
            if (pageImage.format() == QImage::Format_ARGB32 ||
                pageImage.format() == QImage::Format_RGBA8888 ||
                pageImage.format() == QImage::Format_RGB32) {

                // Create grayscale image
                QImage grayscaleImage(pageImage.size(), QImage::Format_Grayscale8);

                // Manually convert each pixel
                for (int y = 0; y < pageImage.height(); ++y) {
                    const QRgb *src = reinterpret_cast<const QRgb*>(pageImage.constScanLine(y));
                    uchar *dst = grayscaleImage.scanLine(y);

                    for (int x = 0; x < pageImage.width(); ++x) {
                        QRgb pixel = src[x];

                        // Extract alpha if present
                        int alpha = qAlpha(pixel);

                        // Convert to grayscale using proper luminance formula
                        // Standard luminance formula: 0.299*R + 0.587*G + 0.114*B
                        int red = qRed(pixel);
                        int green = qGreen(pixel);
                        int blue = qBlue(pixel);
                        int gray = (red * 299 + green * 587 + blue * 114) / 1000;

                        // Apply alpha if image has transparency
                        if (alpha < 255) {
                            // Blend with white background (255)
                            gray = (gray * alpha + 255 * (255 - alpha)) / 255;
                        }

                        // Ensure value is in 0-255 range
                        gray = qBound(0, gray, 255);

                        dst[x] = static_cast<uchar>(gray);
                    }
                }
                pageImage = grayscaleImage;

                // Debug: Check a few sample pixels
                qDebug() << "After grayscale conversion - sample pixels:";
                for (int i = 0; i < 5; i++) {
                    QRgb originalPixel = pageImage.pixel(i, 0);
                    qDebug() << "  Pixel" << i << "gray value:" << qRed(originalPixel);
                }
            } else {
                // For other formats, use Qt's built-in conversion
                pageImage = pageImage.convertToFormat(QImage::Format_Grayscale8);
            }
        } else {
            // For color mode, ensure we have a compatible format
            if (pageImage.format() != QImage::Format_RGB32 &&
                pageImage.format() != QImage::Format_ARGB32) {
                pageImage = pageImage.convertToFormat(QImage::Format_RGB32);
            }
        }

        qreal xScale = pageRect.width() / pageImage.width();
        qreal yScale = pageRect.height() / pageImage.height();
        qreal scale = qMin(xScale, yScale);

        qreal xPos = pageRect.left() + (pageRect.width() - pageImage.width() * scale) / 2;
        qreal yPos = pageRect.top() + (pageRect.height() - pageImage.height() * scale) / 2;

        QRectF targetRect(xPos, yPos,
                          pageImage.width() * scale,
                          pageImage.height() * scale);

        painter.drawImage(targetRect, pageImage);

        QCoreApplication::processEvents();

        if (progressDialog && progressDialog->wasCanceled()) {
            success = false;
            break;
        }
    }

    painter.end();
    pdfDocument.close();

    QElapsedTimer timer;
    timer.start();
    while (timer.elapsed() < 1000) {
        QCoreApplication::processEvents();
    }

    return success;
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    saveSettings();
    event->accept();
}

void MainWindow::showEvent(QShowEvent *event)
{
    QMainWindow::showEvent(event);
    updateStatusBar();
}

void MainWindow::dragEnterEvent(QDragEnterEvent *event)
{
    if (event->mimeData()->hasUrls()) {
        // Check if any of the URLs are PDFs
        bool hasPDFs = false;
        QList<QUrl> urlList = event->mimeData()->urls();

        for (const QUrl &url : urlList) {
            QString filePath = url.toLocalFile();
            if (!filePath.isEmpty()) {
                QFileInfo fileInfo(filePath);
                if (fileInfo.suffix().toLower() == "pdf") {
                    hasPDFs = true;
                    break;
                }
            }
        }

        if (hasPDFs) {
            event->acceptProposedAction();

            // Visual feedback
            ui->listFilesToPrint->setStyleSheet(
                "QListWidget {"
                "    border: 2px dashed #0078d4;"
                "    background-color: #f0f8ff;"
                "}"
                );
        }
    }
}

void MainWindow::dragMoveEvent(QDragMoveEvent *event)
{
    // Accept if the drag contains URLs (files)
    if (event->mimeData()->hasUrls()) {
        event->acceptProposedAction();
    }
}

void MainWindow::dragLeaveEvent(QDragLeaveEvent *event)
{
    Q_UNUSED(event);

    // Restore normal style
    ui->listFilesToPrint->setStyleSheet(
        "QListWidget {"
        "    border: 1px solid #ccc;"
        "    border-radius: 3px;"
        "    padding: 2px;"
        "    background-color: white;"
        "}"
        "QListWidget::item {"
        "    padding: 5px;"
        "}"
        "QListWidget::item:selected {"
        "    background-color: #0078d4;"
        "    color: white;"
        "}"
    );
}

void MainWindow::dropEvent(QDropEvent *event)
{
    const QMimeData *mimeData = event->mimeData();

    if (mimeData->hasUrls()) {
        QStringList files;
        QList<QUrl> urlList = mimeData->urls();

        for (const QUrl &url : urlList) {
            QString filePath = url.toLocalFile();
            if (!filePath.isEmpty()) {
                files.append(filePath);
            }
        }

        if (!files.isEmpty()) {
            addFilesToList(files);
            event->acceptProposedAction();
        }
    }

    // Restore normal style
    dragLeaveEvent(nullptr);
}

// Helper function to add files to the list
void MainWindow::addFilesToList(const QStringList &files)
{
    int addedCount = 0;

    for (const QString &filePath : files) {
        QFileInfo fileInfo(filePath);

        // Check if it's a PDF file
        if (fileInfo.suffix().toLower() != "pdf") {
            continue;
        }

        // Check if file already exists in list
        if (currentFiles.contains(filePath)) {
            continue;
        }

        // Add to list widget
        QListWidgetItem *item = new QListWidgetItem(fileInfo.fileName());
        item->setToolTip(filePath);
        item->setData(Qt::UserRole, filePath);

        // Set icon for PDF files
        QIcon pdfIcon = QIcon::fromTheme("application-pdf");
        if (pdfIcon.isNull()) {
            // Fallback icon
            pdfIcon = QIcon::fromTheme("document");
        }
        item->setIcon(pdfIcon);

        ui->listFilesToPrint->addItem(item);
        currentFiles.append(filePath);
        addedCount++;

        // Add to recent files
        SettingsManager::instance().addRecentFile(filePath);
    }

    if (addedCount > 0) {
        updatePrintButtonState();
        updateStatusBar();

        // Show feedback
        statusBar()->showMessage(
            QString("Dodano %1 datotek").arg(addedCount),
            3000
            );
    } else {
        // Check if any files were non-PDF
        bool hasNonPDF = false;
        for (const QString &filePath : files) {
            QFileInfo fileInfo(filePath);
            if (fileInfo.suffix().toLower() != "pdf") {
                hasNonPDF = true;
                break;
            }
        }

        if (hasNonPDF) {
            QMessageBox::information(this, "PrintMašina",
                                     "Samo PDF datoteke so podprte.\n"
                                     "Preverite, da vlečete PDF datoteke.");
        }
    }

    updatePrintButtonState();
}

void MainWindow::loadSettings()
{
    SettingsManager& settings = SettingsManager::instance();

    // Load printer settings
    QString lastPrinter = settings.lastUsedPrinter();
    if (!lastPrinter.isEmpty()) {
        selectedPrinter = lastPrinter;
    }

    // Load color mode
    bool useColor = settings.colorMode();
    colorMode = useColor ? QPrinter::Color : QPrinter::GrayScale;
    ((QRadioButton*)(colorMode ? ui->radioColor : ui->radioGrayscale))->setChecked(true);

    // Load duplex mode
    bool useDuplex = settings.duplexMode();
    duplexMode = useDuplex ? QPrinter::DuplexAuto : QPrinter::DuplexNone;
    ((QRadioButton*)(useDuplex ? ui->radioDuplexBoth : ui->radioOneDuplex))->setChecked(true);

    // Load window geometry
    QByteArray geometry = settings.windowGeometry();
    if (!geometry.isEmpty()) {
        restoreGeometry(geometry);
    }

    QByteArray state = settings.windowState();
    if (!state.isEmpty()) {
        restoreState(state);
    }
}

void MainWindow::saveSettings()
{
    SettingsManager& settings = SettingsManager::instance();

    // Save printer settings
    settings.setLastUsedPrinter(selectedPrinter);
    settings.setColorMode(colorMode == QPrinter::Color);
    settings.setDuplexMode(duplexMode == QPrinter::DuplexAuto);

    // Save window state
    settings.setWindowGeometry(saveGeometry());
    settings.setWindowState(saveState());

    // Save recent files
    for (const QString &file : currentFiles) {
        settings.addRecentFile(file);
    }
}

void MainWindow::updateStatusBar()
{
    if (!statusLabel) {
        statusLabel = new QLabel(this);
        statsLabel = new QLabel(this);

        statusBar()->addPermanentWidget(statusLabel);
        statusBar()->addPermanentWidget(statsLabel);
    }

    SettingsManager& settings = SettingsManager::instance();
    int totalFiles = settings.totalFilesPrinted();
    int totalPages = settings.totalPagesPrinted();

    statsLabel->setText(QString("Skupaj natisnjeno: %1 datotek, %2 strani")
                            .arg(totalFiles).arg(totalPages));

    if (currentFiles.isEmpty()) {
        statusLabel->setText("Pripravljen");
    } else {
        statusLabel->setText(QString("Izbranih datotek: %1").arg(currentFiles.size()));
    }
}

void MainWindow::createMenus()
{
    // Clear existing menu bar
    menuBar()->clear();

    // File Menu
    QMenu *fileMenu = menuBar()->addMenu("Datoteka");

    QAction *addAction = new QAction("Dodaj datoteke", this);
    addAction->setShortcut(QKeySequence::Open);
    addAction->setIcon(QIcon::fromTheme("document-open"));
    connect(addAction, &QAction::triggered, this, &MainWindow::onAddFiles);
    fileMenu->addAction(addAction);

    QAction *removeAction = new QAction("Odstrani izbrane", this);
    removeAction->setShortcut(QKeySequence::Delete);
    removeAction->setIcon(QIcon::fromTheme("edit-delete"));
    connect(removeAction, &QAction::triggered, this, &MainWindow::onRemoveSelected);
    fileMenu->addAction(removeAction);

    QAction *clearAction = new QAction("Počisti vse", this);
    clearAction->setIcon(QIcon::fromTheme("edit-clear"));
    connect(clearAction, &QAction::triggered, this, &MainWindow::onClearList);
    fileMenu->addAction(clearAction);

    fileMenu->addSeparator();

    // Recent files submenu
    QMenu *recentMenu = fileMenu->addMenu("Nedavne datoteke");
    recentMenu->setIcon(QIcon::fromTheme("document-open-recent"));

    // Load recent files
    QStringList recentFiles = SettingsManager::instance().recentFiles();
    if (recentFiles.isEmpty()) {
        QAction *noRecentAction = new QAction("Ni nedavnih datotek", this);
        noRecentAction->setEnabled(false);
        recentMenu->addAction(noRecentAction);
    } else {
        for (const QString &file : recentFiles) {
            QFileInfo info(file);
            if (info.exists()) {
                QAction *recentAction = new QAction(info.fileName(), this);
                recentAction->setData(file);
                recentAction->setToolTip(file);
                connect(recentAction, &QAction::triggered, this, [this, file]() {
                    if (!currentFiles.contains(file)) {
                        QListWidgetItem *item = new QListWidgetItem(file);
                        item->setToolTip(file);
                        ui->listFilesToPrint->addItem(item);
                        currentFiles.append(file);
                        updatePrintButtonState();

                        // Add to recent files again (bumps to top)
                        SettingsManager::instance().addRecentFile(file);
                    }
                });
                recentMenu->addAction(recentAction);
            }
        }
    }

    recentMenu->addSeparator();

    QAction *clearRecentAction = new QAction("Počisti nedavne datoteke", this);
    clearRecentAction->setIcon(QIcon::fromTheme("edit-clear-history"));
    connect(clearRecentAction, &QAction::triggered, this, &MainWindow::onClearRecentFiles);
    recentMenu->addAction(clearRecentAction);

    fileMenu->addSeparator();

    QAction *printAction = new QAction("Tiskaj", this);
    printAction->setShortcut(QKeySequence::Print);
    printAction->setIcon(QIcon::fromTheme("document-print"));
    connect(printAction, &QAction::triggered, this, &MainWindow::onPrint);
    fileMenu->addAction(printAction);

    fileMenu->addSeparator();

    QAction *exitAction = new QAction("Izhod", this);
    exitAction->setShortcut(QKeySequence::Quit);
    exitAction->setIcon(QIcon::fromTheme("application-exit"));
    connect(exitAction, &QAction::triggered, this, &QMainWindow::close);
    fileMenu->addAction(exitAction);

    // Options Menu
    QMenu *optionsMenu = menuBar()->addMenu("Možnosti");

    QAction *advancedSettingsAction = new QAction("Napredne nastavitve tiskanja...", this);
    advancedSettingsAction->setIcon(QIcon::fromTheme("preferences-system"));
    connect(advancedSettingsAction, &QAction::triggered, this, &MainWindow::onAdvancedSettings);
    optionsMenu->addAction(advancedSettingsAction);

    QAction *defaultSettingsAction = new QAction("Privzete nastavitve", this);
    defaultSettingsAction->setIcon(QIcon::fromTheme("document-revert"));
    connect(defaultSettingsAction, &QAction::triggered, this, [this]() {
        QMessageBox::StandardButton reply = QMessageBox::question(
            this,
            "Ponastavitev nastavitev",
            "Ali želite ponastaviti vse nastavitve na privzete vrednosti?",
            QMessageBox::Yes | QMessageBox::No
            );

        if (reply == QMessageBox::Yes) {
            SettingsManager::instance().resetStatistics();
            SettingsManager::instance().clearRecentFiles();

            // Reset UI to defaults
            ui->radioColor->setChecked(true);
            ui->radioDuplexBoth->setChecked(true);

            // Reload default printer
            QPrinterInfo defaultPrinter = QPrinterInfo::defaultPrinter();
            if (!defaultPrinter.isNull()) {
                int index = ui->cmbPrinterList->findText(defaultPrinter.printerName());
                if (index >= 0) {
                    ui->cmbPrinterList->setCurrentIndex(index);
                    selectedPrinter = defaultPrinter.printerName();
                }
            }

            updateStatusBar();
            QMessageBox::information(this, "PrintMašina", "Nastavitve ponastavljene.");
        }
    });
    optionsMenu->addAction(defaultSettingsAction);

    optionsMenu->addSeparator();

    // View submenu
    QMenu *viewMenu = optionsMenu->addMenu("Prikaz");
    viewMenu->setIcon(QIcon::fromTheme("view-list-icons"));

    QAction *showFullPathsAction = new QAction("Prikaži polne poti", this);
    showFullPathsAction->setCheckable(true);
    showFullPathsAction->setChecked(true);
    connect(showFullPathsAction, &QAction::toggled, this, [this](bool showFull) {
        for (int i = 0; i < ui->listFilesToPrint->count(); ++i) {
            QListWidgetItem *item = ui->listFilesToPrint->item(i);
            QString filePath = item->text();
            QFileInfo info(filePath);

            if (showFull) {
                item->setText(filePath);
            } else {
                item->setText(info.fileName());
            }
            item->setToolTip(filePath);
        }
    });
    viewMenu->addAction(showFullPathsAction);

    QAction *showFileIconsAction = new QAction("Prikaži ikone", this);
    showFileIconsAction->setCheckable(true);
    showFileIconsAction->setChecked(true);
    connect(showFileIconsAction, &QAction::toggled, this, [this](bool showIcons) {
        if (showIcons) {
            ui->listFilesToPrint->setIconSize(QSize(32, 32));
        } else {
            ui->listFilesToPrint->setIconSize(QSize(0, 0));
        }
    });
    viewMenu->addAction(showFileIconsAction);

    // Integration Menu
    QMenu *integrationMenu = menuBar()->addMenu("Integracija");
    // integrationMenu->setIcon(QIcon::fromTheme("preferences-desktop-launch-feedback"));
    integrationMenu->setToolTipsVisible(true);

    // Check current integration status
    bool contextMenuInstalled = platformIntegration->isContextMenuInstalled();
    QString platformName = platformIntegration->getPlatformName();

    // Platform info
    QAction *platformInfoAction = new QAction(QString("Platforma: %1").arg(platformName), this);
    platformInfoAction->setEnabled(false);
    integrationMenu->addAction(platformInfoAction);

    integrationMenu->addSeparator();

    if (!contextMenuInstalled) {
        QAction *installAction = new QAction("Namesti kontekstni meni", this);
        installAction->setIcon(QIcon::fromTheme("list-add"));
        installAction->setToolTip("Doda 'Natistni z PrintMašino' v meni z desnim klikom na PDF datoteke");
        connect(installAction, &QAction::triggered, this, &MainWindow::onContextMenuInstall);
        integrationMenu->addAction(installAction);

        QAction *whatIsAction = new QAction("Kaj je kontekstni meni?", this);
        whatIsAction->setIcon(QIcon::fromTheme("help-contents"));
        connect(whatIsAction, &QAction::triggered, this, [this]() {
            QMessageBox::information(this, "Kontekstni meni",
                                     "Kontekstni meni vam omogoča:\n\n"
                                     "1. Izberete PDF datoteke v upravljavcu datotek\n"
                                     "2. Z desnim klikom izberete 'Natistni z PrintMašino'\n"
                                     "3. PrintMašina se odpre z že izbranimi datotekami\n"
                                     "4. Kliknete TISKAJ in končate\n\n"
                                     "Namestitev bo delovala na: " + platformIntegration->getPlatformName());
        });
        integrationMenu->addAction(whatIsAction);
    } else {
        QAction *installedStatusAction = new QAction("✓ Kontekstni meni nameščen", this);
        installedStatusAction->setIcon(QIcon::fromTheme("emblem-default"));
        installedStatusAction->setEnabled(false);
        integrationMenu->addAction(installedStatusAction);

        QAction *testAction = new QAction("Preveri delovanje", this);
        testAction->setIcon(QIcon::fromTheme("tools-check-spelling"));
        connect(testAction, &QAction::triggered, this, [this]() {
            QMessageBox::information(this, "Preverjanje delovanja",
                                     "Za preverjanje:\n\n"
                                     "1. Odprite upravljalnik datotek\n"
                                     "2. Z desnim klikom kliknite na PDF datoteko\n"
                                     "3. V meniju bi morali videti 'Natistni z PrintMašino'\n"
                                     "4. Kliknite to možnost\n"
                                     "5. PrintMašina bi se morala odpreti s to datoteko\n\n"
                                     "Če ne deluje, poskusite ponovno namestiti.");
        });
        integrationMenu->addAction(testAction);

        QAction *uninstallAction = new QAction("Odstrani kontekstni meni", this);
        uninstallAction->setIcon(QIcon::fromTheme("list-remove"));
        uninstallAction->setToolTip("Odstrani 'Natistni z PrintMašino' iz menija z desnim klikom");
        connect(uninstallAction, &QAction::triggered, this, &MainWindow::onContextMenuUninstall);
        integrationMenu->addAction(uninstallAction);
    }

    integrationMenu->addSeparator();

    QAction *refreshAction = new QAction("Osveži stanje", this);
    refreshAction->setIcon(QIcon::fromTheme("view-refresh"));
    connect(refreshAction, &QAction::triggered, this, [this]() {
        bool installed = platformIntegration->isContextMenuInstalled();
        onIntegrationStatusChanged(installed);
        QMessageBox::information(this, "Stanje osveženo",
                                 QString("Kontekstni meni je %1.")
                                     .arg(installed ? "nameščen" : "ni nameščen"));
    });
    integrationMenu->addAction(refreshAction);

    // Statistics Menu
    QMenu *statsMenu = menuBar()->addMenu("Statistika");
    // statsMenu->setIcon(QIcon::fromTheme("office-chart-bar"));

    QAction *showStatsAction = new QAction("Prikaži statistiko...", this);
    showStatsAction->setIcon(QIcon::fromTheme("document-properties"));
    connect(showStatsAction, &QAction::triggered, this, &MainWindow::onShowStatistics);
    statsMenu->addAction(showStatsAction);

    QAction *exportStatsAction = new QAction("Izvozi statistiko...", this);
    exportStatsAction->setIcon(QIcon::fromTheme("document-export"));
    connect(exportStatsAction, &QAction::triggered, this, [this]() {
        SettingsManager& settings = SettingsManager::instance();
        int totalFiles = settings.totalFilesPrinted();
        int totalPages = settings.totalPagesPrinted();

        QString statsText = QString(
                                "Statistika tiskanja - PrintMašina\n"
                                "===============================\n\n"
                                "Skupaj natisnjenih datotek: %1\n"
                                "Skupaj natisnjenih strani: %2\n\n"
                                "Zadnja posodobitev: %3\n"
                                ).arg(totalFiles).arg(totalPages).arg(QDateTime::currentDateTime().toString());

        QString fileName = QFileDialog::getSaveFileName(
            this,
            "Shrani statistiko",
            QDir::homePath() + "/PrintMašina_statistika.txt",
            "Text files (*.txt);;All files (*.*)"
            );

        if (!fileName.isEmpty()) {
            QFile file(fileName);
            if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
                QTextStream out(&file);
                out.setEncoding(QStringConverter::Utf8);
                out << statsText;
                file.close();
                QMessageBox::information(this, "PrintMašina", "Statistika uspešno izvožena.");
            } else {
                QMessageBox::warning(this, "PrintMašina", "Napaka pri shranjevanju datoteke.");
            }
        }
    });
    statsMenu->addAction(exportStatsAction);

    statsMenu->addSeparator();

    QAction *resetStatsAction = new QAction("Ponastavi statistiko", this);
    resetStatsAction->setIcon(QIcon::fromTheme("edit-clear"));
    connect(resetStatsAction, &QAction::triggered, this, [this]() {
        QMessageBox::StandardButton reply = QMessageBox::question(
            this,
            "Ponastavitev statistike",
            "Ali ste prepričani, da želite ponastaviti statistiko?\n"
            "Tega ukaza ni mogoče razveljaviti.",
            QMessageBox::Yes | QMessageBox::No
            );

        if (reply == QMessageBox::Yes) {
            SettingsManager::instance().resetStatistics();
            updateStatusBar();
            QMessageBox::information(this, "PrintMašina", "Statistika ponastavljena.");
        }
    });
    statsMenu->addAction(resetStatsAction);

    // Help Menu
    QMenu *helpMenu = menuBar()->addMenu("Pomoč");
    // helpMenu->setIcon(QIcon::fromTheme("help-contents"));

    QAction *userGuideAction = new QAction("Uporabniški vodnik", this);
    userGuideAction->setIcon(QIcon::fromTheme("help-contents"));
    connect(userGuideAction, &QAction::triggered, this, [this]() {
        QString guideText =
            "<h2>PrintMašina - Uporabniški vodnik</h2>"
            "<h3>Osnovna uporaba:</h3>"
            "<ol>"
            "<li><b>Dodajte datoteke:</b> Kliknite 'Dodaj datoteke' ali povlecite PDF datoteke v okno</li>"
            "<li><b>Izberite tiskalnik:</b> Izberite želeni tiskalnik iz spustnega seznama</li>"
            "<li><b>Nastavite možnosti:</b> Izberite barvno/sivo tiskanje in enostransko/obojestransko</li>"
            "<li><b>Uredite seznam:</b> Z vlečenjem spremenite vrstni red datotek</li>"
            "<li><b>Tiskajte:</b> Kliknite gumb TISKAJ ali pritisnite Ctrl+P</li>"
            "</ol>"
            "<h3>Napredne funkcije:</h3>"
            "<ul>"
            "<li><b>Kontekstni meni:</b> V meniju Integracija namestite možnost za desni klik</li>"
            "<li><b>Statistika:</b> Sledite koliko datotek in strani ste natisnili</li>"
            "<li><b>Nedavne datoteke:</b> Hitri dostop do pogosto uporabljenih PDF-jev</li>"
            "<li><b>Napredne nastavitve:</b> Nastavite velikost papirja, število kopij, usmerjenost</li>"
            "</ul>"
            "<h3>Bližnjice:</h3>"
            "<ul>"
            "<li>Ctrl+O: Dodaj datoteke</li>"
            "<li>Ctrl+P: Tiskaj</li>"
            "<li>Delete: Odstrani izbrane datoteke</li>"
            "<li>Ctrl+Q: Izhod</li>"
            "</ul>"
            "<h3>Podpora:</h3>"
            "<p>Če imate težave ali predloge, prosimo kontaktirajte razvijalca.</p>";

        QMessageBox::about(this, "Uporabniški vodnik", guideText);
    });
    helpMenu->addAction(userGuideAction);

    helpMenu->addSeparator();

    QAction *aboutQtAction = new QAction("O Qt", this);
    aboutQtAction->setIcon(QIcon::fromTheme("qtlogo"));
    connect(aboutQtAction, &QAction::triggered, qApp, &QApplication::aboutQt);
    helpMenu->addAction(aboutQtAction);

    QAction *aboutAction = new QAction("O programu", this);
    aboutAction->setIcon(QIcon::fromTheme("help-about"));
    connect(aboutAction, &QAction::triggered, this, []() {
        QMessageBox::about(nullptr, "O PrintMašini",
                           "<h2>PrintMašina</h2>"
                           "<p><b>Različica 1.0.0</b></p>"
                           "<p>Program za skupinsko tiskanje PDF datotek.</p>"
                           "<p>© 2024 PrintMašina. Vse pravice pridržane.</p>"
                           "<p>Razvito s Qt 6.7.0</p>"
                           "<hr>"
                           "<p><b>Funkcije:</b></p>"
                           "<ul>"
                           "<li>Skupinsko tiskanje PDF datotek</li>"
                           "<li>Podpora za barvno in sivo tiskanje</li>"
                           "<li>Enostransko in obojestransko tiskanje</li>"
                           "<li>Integracija z kontekstim menijem</li>"
                           "<li>Statistika tiskanja</li>"
                           "<li>Prečna platformnost (Linux/Windows)</li>"
                           "</ul>"
                           "<p><b>Licenca:</b> GPL v3</p>");
    });
    helpMenu->addAction(aboutAction);

    // Update window title with version
    setWindowTitle(QString("Pripravljenih %1 datotek").arg(currentFiles.size()));
}

void MainWindow::onPrintCanceled()
{
    // Clean up
    if (progressDialog) {
        progressDialog->close();
        delete progressDialog;
        progressDialog = nullptr;
    }

    printingInProgress = false;
    updatePrintButtonState();

    QMessageBox::information(this, "PrintMašina", "Tiskanje preklicano.");
}

void MainWindow::onShowStatistics()
{
    SettingsManager& settings = SettingsManager::instance();

    int totalFiles = settings.totalFilesPrinted();
    int totalPages = settings.totalPagesPrinted();

    QString message = QString(
                          "<h3>Statistika tiskanja</h3>"
                          "<table border='0'>"
                          "<tr><td><b>Skupaj natisnjenih datotek:</b></td><td>%1</td></tr>"
                          "<tr><td><b>Skupaj natisnjenih strani:</b></td><td>%2</td></tr>"
                          "</table>"
                          "<br>"
                          "<i>Statistika se shranjuje med sejami.</i>"
                          ).arg(totalFiles).arg(totalPages);

    QMessageBox msgBox(this);
    msgBox.setWindowTitle("PrintMašina - Statistika");
    msgBox.setText(message);
    msgBox.setIcon(QMessageBox::Information);

    QPushButton *resetButton = msgBox.addButton("Ponastavi statistiko", QMessageBox::ActionRole);
    QPushButton *closeButton = msgBox.addButton("Zapri", QMessageBox::AcceptRole);

    msgBox.exec();

    if (msgBox.clickedButton() == resetButton) {
        QMessageBox::StandardButton confirm = QMessageBox::question(
            this,
            "Potrditev",
            "Ali ste prepričani, da želite ponastaviti statistiko?",
            QMessageBox::Yes | QMessageBox::No
            );

        if (confirm == QMessageBox::Yes) {
            settings.resetStatistics();
            updateStatusBar();
            QMessageBox::information(this, "PrintMašina", "Statistika ponastavljena.");
        }
    }
}

void MainWindow::onClearRecentFiles()
{
    SettingsManager& settings = SettingsManager::instance();
    settings.clearRecentFiles();
    QMessageBox::information(this, "PrintMašina", "Seznam nedavnih datotek izbrisan.");
}

void MainWindow::onContextMenuInstall()
{
    QMessageBox::StandardButton reply = QMessageBox::question(
        this,
        "Namestitev kontekstnega menija",
        "Ali želite namestiti 'Natistni z PrintMašino' v meni z desnim klikom?\n\n"
        "To bo dodalo možnost v kontekstni meni PDF datotek.",
        QMessageBox::Yes | QMessageBox::No
        );

    if (reply == QMessageBox::Yes) {
        PlatformIntegration::InstallStatus status = platformIntegration->installContextMenu();
        QString message = platformIntegration->getStatusMessage(status);

        QMessageBox::information(this, "PrintMašina", message);

        // Update menu
        if (status == PlatformIntegration::Success) {
            SettingsManager::instance().setContextMenuInstalled(true);
            createMenus(); // Recreate menus to show new state
        }
    }
}

void MainWindow::onContextMenuUninstall()
{
    QMessageBox::StandardButton reply = QMessageBox::question(
        this,
        "Odstranitev kontekstnega menija",
        "Ali želite odstraniti 'Natistni z PrintMašino' iz menija z desnim klikom?",
        QMessageBox::Yes | QMessageBox::No
        );

    if (reply == QMessageBox::Yes) {
        PlatformIntegration::InstallStatus status = platformIntegration->uninstallContextMenu();
        QString message = platformIntegration->getStatusMessage(status);

        QMessageBox::information(this, "PrintMašina", message);

        // Update menu
        if (status == PlatformIntegration::Success) {
            SettingsManager::instance().setContextMenuInstalled(false);
            createMenus(); // Recreate menus to show new state
        }
    }
}

void MainWindow::onIntegrationStatusChanged(bool installed)
{
    SettingsManager::instance().setContextMenuInstalled(installed);

    QString message = installed ?
                          "Kontekstni meni je nameščen." :
                          "Kontekstni meni ni nameščen.";

    statusBar()->showMessage(message, 3000); // Show for 3 seconds
    createMenus(); // Refresh menu to show correct options
}
