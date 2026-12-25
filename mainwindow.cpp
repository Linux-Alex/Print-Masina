#include "mainwindow.h"
#include "apptranslations.h"
#include "./ui_mainwindow.h"
#include "printprogressdialog.h"
#include "settingsmanager.h"
#include "platformintegration.h"
#include "pdfprinter.h"
#include <QApplication>
#include <QActionGroup>
#include <QCheckBox>
#include <QCloseEvent>
#include <QDialogButtonBox>
#include <QDragEnterEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QMenu>
#include <QLocale>
#include <QMessageBox>
#include <QMimeData>
#include <QPageSize>
#include <QPainter>
#include <QPdfDocument>
#include <QPdfView>
#include <QPrintDialog>
#include <QPrinterInfo>
#include <QSaveFile>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QStyle>
#include <QTemporaryFile>
#include <QUrl>

namespace
{
#ifdef Q_OS_LINUX
constexpr QFileDialog::Options fileDialogOptions = QFileDialog::DontUseNativeDialog;
#else
constexpr QFileDialog::Options fileDialogOptions;
#endif

QStringList droppedPdfs(const QMimeData *data)
{
    QStringList paths;
    for (const QUrl &url : data->urls()) {
        if (url.isLocalFile() && QFileInfo(url.toLocalFile()).suffix().compare("pdf", Qt::CaseInsensitive) == 0) {
            paths.append(url.toLocalFile());
        }
    }
    return paths;
}
}

MainWindow::MainWindow(AppTranslations &translations, QWidget *parent, const QStringList &files)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , translations(translations)
    , printingInProgress(false)
    , statsLabel(nullptr)
    , platformIntegration(new PlatformIntegration(this))
{
    ui->setupUi(this);

    // Load settings before setting up UI

    setupConnections();
    loadSettings();
    setupUi();
    loadInitialFiles(files);

    // Create menu
    createMenus();

    // Update status bar
    updateStatusBar();
}

MainWindow::~MainWindow()
{
    ui->listFilesToPrint->viewport()->removeEventFilter(this);
    delete ui;
}

void MainWindow::onAddFiles()
{
    if (printingInProgress) {
        return;
    }
    QStringList files = QFileDialog::getOpenFileNames(
        this,
        tr("Select PDF files"),
        QDir::homePath(),
        tr("PDF files (*.pdf);;All files (*)"), nullptr, fileDialogOptions);

    addFilesToList(files);
}

void MainWindow::onRemoveSelected()
{
    if (printingInProgress) {
        return;
    }
    qDeleteAll(ui->listFilesToPrint->selectedItems());
    updateFileListOrder();
}

void MainWindow::onClearList()
{
    if (printingInProgress) {
        return;
    }
    ui->listFilesToPrint->clear();
    updateFileListOrder();
}

void MainWindow::onPrint()
{
    if (!currentFiles.isEmpty() && !printingInProgress) {
        printFiles();
    }
}

void MainWindow::updatePrintButtonState()
{
    const bool hasFiles = !currentFiles.isEmpty();
    const bool hasSelection = !ui->listFilesToPrint->selectedItems().isEmpty();

    ui->queueCount->setText(QString::number(currentFiles.size()));
    ui->queueStack->setCurrentWidget(hasFiles ? ui->filesPage : ui->emptyQueue);
    ui->queueHint->setVisible(hasFiles);
    ui->btnPrint->setEnabled(hasFiles && !printingInProgress);
    ui->btnRemove->setEnabled(hasSelection && !printingInProgress);
    ui->btnClear->setEnabled(hasFiles && !printingInProgress);
    ui->btnAdd->setEnabled(!printingInProgress);
    ui->btnSettings->setEnabled(!printingInProgress);
    ui->listFilesToPrint->setEnabled(!printingInProgress);
    ui->cmbPrinterList->setEnabled(!printingInProgress && ui->cmbPrinterList->count() > 0);
    ui->colorOptions->setEnabled(!printingInProgress);
    ui->duplexOptions->setEnabled(!printingInProgress && !selectedPrinter.isEmpty());

    if (printingInProgress) {
        ui->btnPrint->setText(tr("Processing…"));
    } else {
        const QString action = selectedPrinter.isEmpty() ? tr("Save as PDF") : tr("Print");
        ui->btnPrint->setText(hasFiles ? QString("%1 (%2)").arg(action).arg(currentFiles.size()) : action);
    }
}

void MainWindow::onPrinterChanged(int index)
{
    selectedPrinter = ui->cmbPrinterList->itemData(index).toString();
    updatePrintButtonState();
}

void MainWindow::onColorModeChanged(bool checked)
{
    if (!checked) return;

    if (ui->radioColor->isChecked()) {
        colorMode = QPrinter::Color;
    } else {
        colorMode = QPrinter::GrayScale;
    }
}

void MainWindow::onDuplexModeChanged(bool checked)
{
    if (!checked) return;

    if (ui->radioOneDuplex->isChecked()) {
        duplexMode = QPrinter::DuplexNone;
    } else {
        duplexMode = QPrinter::DuplexAuto;
    }
}

void MainWindow::setupUi()
{
    QFile styleFile(":/assets/workspace.qss");
    if (styleFile.open(QIODevice::ReadOnly)) {
        ui->centralwidget->setStyleSheet(QString::fromUtf8(styleFile.readAll()));
    }

    setAcceptDrops(true);
    ui->listFilesToPrint->viewport()->installEventFilter(this);
    ui->listFilesToPrint->setIconSize(QSize(20, 20));

    const QString preferredPrinter = selectedPrinter.isEmpty()
        ? QPrinterInfo::defaultPrinterName() : selectedPrinter;
    const QSignalBlocker blocker(ui->cmbPrinterList);
    const QStringList printers = QPrinterInfo::availablePrinterNames();
    for (const QString &printer : printers) {
        ui->cmbPrinterList->addItem(printer, printer);
    }
    ui->cmbPrinterList->addItem(tr("PDF file"));
    const int preferred = ui->cmbPrinterList->findData(preferredPrinter);
    const int fallback = ui->cmbPrinterList->findData(QPrinterInfo::defaultPrinterName());
    ui->cmbPrinterList->setCurrentIndex(preferred >= 0 ? preferred : qMax(0, fallback));
    onPrinterChanged(ui->cmbPrinterList->currentIndex());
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

    // Connect settings button to advanced settings
    connect(ui->btnSettings, &QPushButton::clicked, this, &MainWindow::onAdvancedSettings);

    auto *model = ui->listFilesToPrint->model();
    connect(model, &QAbstractItemModel::rowsMoved, this, &MainWindow::updateFileListOrder,
            Qt::QueuedConnection);
    connect(model, &QAbstractItemModel::rowsRemoved, this, &MainWindow::updateFileListOrder,
            Qt::QueuedConnection);

    // Connect selection change to update button state
    connect(ui->listFilesToPrint, &QListWidget::itemSelectionChanged,
            this, &MainWindow::updatePrintButtonState);
}

void MainWindow::updateFileListOrder()
{
    currentFiles.clear();
    for (int i = 0; i < ui->listFilesToPrint->count(); ++i) {
        currentFiles.append(ui->listFilesToPrint->item(i)->data(Qt::UserRole).toString());
    }
    updatePrintButtonState();
}

void MainWindow::onAdvancedSettings()
{
    if (printingInProgress) {
        return;
    }
    SettingsManager &settings = SettingsManager::instance();

    QDialog dialog(this);
    dialog.setWindowTitle(tr("Advanced settings"));
    auto *layout = new QFormLayout(&dialog);
    auto *paper = new QComboBox(&dialog);
    paper->addItems({"A4", "A3", "Letter", "Legal", "A5"});
    paper->setCurrentText(settings.paperSize());
    layout->addRow(tr("Paper size"), paper);

    auto *copies = new QSpinBox(&dialog);
    copies->setRange(1, 99);
    copies->setValue(settings.copies());
    layout->addRow(tr("Copies"), copies);

    auto *orientation = new QComboBox(&dialog);
    orientation->addItem(tr("Portrait"), "Portrait");
    orientation->addItem(tr("Landscape"), "Landscape");
    orientation->setCurrentIndex(settings.orientation() == "Landscape" ? 1 : 0);
    layout->addRow(tr("Orientation"), orientation);

    auto *preview = new QCheckBox(tr("Show preview before printing"), &dialog);
    preview->setChecked(settings.showPreview());
    layout->addRow(preview);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, &dialog);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addRow(buttons);

    if (dialog.exec() == QDialog::Accepted) {
        settings.setPaperSize(paper->currentText());
        settings.setCopies(copies->value());
        settings.setOrientation(orientation->currentData().toString());
        settings.setShowPreview(preview->isChecked());
    }
}

bool MainWindow::showBatchPreview(const QStringList &files)
{
    QDialog dialog(this);
    dialog.setWindowTitle(tr("Batch preview"));
    dialog.resize(700, 740);
    auto *layout = new QVBoxLayout(&dialog);
    auto *selector = new QComboBox(&dialog);
    auto *status = new QLabel(&dialog);
    auto *view = new QPdfView(&dialog);
    auto *document = new QPdfDocument(&dialog);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    buttons->button(QDialogButtonBox::Ok)->setText(tr("Continue"));
    buttons->button(QDialogButtonBox::Cancel)->setText(tr("Cancel"));

    for (const QString &file : files) {
        selector->addItem(QFileInfo(file).fileName(), file);
    }
    selector->setAccessibleName(tr("Document to preview"));
    view->setDocument(document);
    view->setPageMode(QPdfView::PageMode::MultiPage);
    view->setZoomMode(QPdfView::ZoomMode::FitInView);
    status->setWordWrap(true);
    layout->addWidget(selector);
    layout->addWidget(status);
    layout->addWidget(view, 1);
    layout->addWidget(buttons);

    const auto load = [=](int index) {
        document->close();
        const bool valid = document->load(selector->itemData(index).toString()) == QPdfDocument::Error::None;
        status->setText(valid ? tr("Pages: %1").arg(document->pageCount())
                              : tr("Could not preview this document."));
    };
    connect(selector, &QComboBox::currentIndexChanged, &dialog, load);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    load(0);
    return dialog.exec() == QDialog::Accepted;
}

void MainWindow::printFiles()
{
    const QStringList files = currentFiles;
    SettingsManager &settings = SettingsManager::instance();
    if (settings.showPreview() && !showBatchPreview(files)) {
        return;
    }

    QPrinter printer(QPrinter::HighResolution);
    if (!selectedPrinter.isEmpty()) {
        printer.setPrinterName(selectedPrinter);
        printer.setDuplex(duplexMode);
    }
    printer.setColorMode(colorMode);
    printer.setPageSize(settings.getPageSize());
    printer.setPageOrientation(settings.orientation() == "Landscape" ? QPageLayout::Landscape
                                                                      : QPageLayout::Portrait);
    printer.setCopyCount(settings.copies());

    if (selectedPrinter.isEmpty()) {
        QFileDialog dialog(this, tr("Save batch as PDF"), QString(), tr("PDF files (*.pdf)"));
        dialog.setOptions(fileDialogOptions);
        dialog.setAcceptMode(QFileDialog::AcceptSave);
        dialog.setDefaultSuffix("pdf");
        dialog.selectFile("PrintMasina.pdf");
        if (dialog.exec() != QDialog::Accepted) {
            return;
        }
        printer.setOutputFileName(dialog.selectedFiles().first());
    } else {
        QPrintDialog dialog(&printer, this);
        dialog.setWindowTitle(tr("PrintMašina — Print"));
        dialog.setOptions(QAbstractPrintDialog::PrintToFile | QAbstractPrintDialog::PrintCollateCopies);
        if (dialog.exec() != QDialog::Accepted) {
            return;
        }
    }

    printer.setFullPage(true);
    const int copies = qBound(1, printer.copyCount(), 99);
    printingInProgress = true;
    updatePrintButtonState();

    PrintProgressDialog progress(files.size(), this);
    progress.show();

    const auto canContinue = [&progress]() {
        QCoreApplication::processEvents();
        return !progress.wasCanceled();
    };

    const bool exporting = printer.outputFormat() == QPrinter::PdfFormat;
    const QString outputPath = printer.outputFileName();
    QTemporaryFile output(QFileInfo(outputPath).absolutePath() + "/.printmasina-XXXXXX");
    QPainter exportPainter;
    bool exportHasPages = false;
    bool exportReady = !exporting;
    if (exporting && !outputPath.isEmpty() && output.open()) {
        output.close();
        printer.setOutputFileName(output.fileName());
        printer.setCopyCount(1);
        exportReady = exportPainter.begin(&printer);
    }

    QStringList failures;
    int successful = 0;
    int totalPages = 0;
    const int passes = exporting || !printer.supportsMultipleCopies() ? copies : 1;
    if (!exporting && passes > 1) {
        printer.setCopyCount(1);
    }

    for (int i = 0; exportReady && i < files.size() && canContinue(); ++i) {
        const QString &path = files.at(i);
        const QString name = QFileInfo(path).fileName();
        progress.setProgress(i);
        progress.setCurrentFile(name);

        QPdfDocument document;
        bool success = document.load(path) == QPdfDocument::Error::None && document.pageCount() > 0;
        for (int pass = 0; success && pass < passes && canContinue(); ++pass) {
            if (exporting) {
                success = PdfPrinter::drawDocument(document, printer, exportPainter, exportHasPages, canContinue);
            } else {
                QPainter painter;
                bool hasPages = false;
                printer.setDocName(name);
                success = printer.isValid() && painter.begin(&printer);
                if (success) {
                    success = PdfPrinter::drawDocument(document, printer, painter, hasPages, canContinue);
                    if (!success) {
                        printer.abort();
                    }
                    success = painter.end() && success;
                }
            }
        }

        if (progress.wasCanceled()) {
            break;
        }
        if (success) {
            ++successful;
            totalPages += document.pageCount() * copies;
        } else {
            failures.append(name);
        }
    }

    bool exported = false;
    if (exporting) {
        if (exportPainter.isActive()) {
            exportReady = exportPainter.end() && exportReady;
        }
        if (exportReady && !progress.wasCanceled() && failures.isEmpty() && exportHasPages
            && output.open()) {
            QSaveFile destination(outputPath);
            bool written = destination.open(QIODevice::WriteOnly);
            while (written && !output.atEnd()) {
                const QByteArray chunk = output.read(128 * 1024);
                written = !chunk.isEmpty() && destination.write(chunk) == chunk.size();
            }
            exported = written && destination.commit();
        }
    } else {
        settings.incrementTotalFilesPrinted(successful);
        settings.incrementTotalPagesPrinted(totalPages);
        updateStatusBar();
    }

    if (!progress.wasCanceled()) {
        progress.setProgress(files.size());
    }
    progress.accept();

    QString message;
    if (progress.wasCanceled()) {
        message = exporting ? tr("PDF export canceled.") : tr("Printing canceled.");
    } else if (exporting) {
        message = exported ? tr("PDF saved. Pages: %1").arg(totalPages)
                           : tr("Could not save the PDF.");
    } else {
        message = tr("Batch sent to the printer.");
    }
    if (!exporting) {
        message += tr("\nDocuments sent: %1\nPages: %2").arg(successful).arg(totalPages);
    }
    if (!failures.isEmpty()) {
        message += tr("\n\nFailed documents\n") + failures.mid(0, 8).join('\n');
        if (failures.size() > 8) {
            message += tr("\n… and %1 more").arg(failures.size() - 8);
        }
    }
    if (!failures.isEmpty() || (exporting && !exported && !progress.wasCanceled())) {
        QMessageBox::warning(this, "PrintMašina", message);
    } else {
        QMessageBox::information(this, "PrintMašina", message);
    }

    printingInProgress = false;
    updatePrintButtonState();
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (printingInProgress) {
        event->ignore();
        return;
    }
    saveSettings();
    QMainWindow::closeEvent(event);
}

bool MainWindow::eventFilter(QObject *watched, QEvent *event)
{
    if (watched != ui->listFilesToPrint->viewport()) {
        return QMainWindow::eventFilter(watched, event);
    }
    switch (event->type()) {
    case QEvent::DragEnter:
    case QEvent::DragMove:
    case QEvent::Drop: {
        auto *drop = static_cast<QDropEvent *>(event);
        if (!drop->mimeData()->hasUrls()) {
            break;
        }
        if (event->type() == QEvent::Drop) {
            dropEvent(drop);
        } else if (event->type() == QEvent::DragEnter) {
            dragEnterEvent(static_cast<QDragEnterEvent *>(event));
        } else {
            dragMoveEvent(static_cast<QDragMoveEvent *>(event));
        }
        return true;
    }
    case QEvent::DragLeave:
        setDropActive(false);
        break;
    default:
        break;
    }
    return QMainWindow::eventFilter(watched, event);
}

void MainWindow::setDropActive(bool active)
{
    for (QWidget *widget : {static_cast<QWidget *>(ui->listFilesToPrint), ui->emptyQueue}) {
        if (widget->property("dropActive").toBool() != active) {
            widget->setProperty("dropActive", active);
            widget->style()->unpolish(widget);
            widget->style()->polish(widget);
            widget->update();
        }
    }
}

void MainWindow::dragEnterEvent(QDragEnterEvent *event)
{
    if (!printingInProgress && !droppedPdfs(event->mimeData()).isEmpty()) {
        event->setDropAction(Qt::CopyAction);
        event->accept();
        setDropActive(true);
    } else {
        event->ignore();
    }
}

void MainWindow::dragMoveEvent(QDragMoveEvent *event)
{
    if (!printingInProgress && !droppedPdfs(event->mimeData()).isEmpty()) {
        event->setDropAction(Qt::CopyAction);
        event->accept();
    } else {
        event->ignore();
    }
}

void MainWindow::dragLeaveEvent(QDragLeaveEvent *event)
{
    setDropActive(false);
    event->accept();
}

void MainWindow::dropEvent(QDropEvent *event)
{
    setDropActive(false);
    const QStringList paths = droppedPdfs(event->mimeData());
    if (!printingInProgress && !paths.isEmpty()) {
        addFilesToList(paths);
        event->setDropAction(Qt::CopyAction);
        event->accept();
    } else {
        event->ignore();
    }
}

QIcon MainWindow::documentIcon() const
{
    return style()->standardIcon(QStyle::SP_FileIcon);
}

void MainWindow::addFilesToList(const QStringList &files)
{
    int added = 0;
    int ignored = 0;
    const QIcon icon = showFileIcons ? documentIcon() : QIcon();
    for (const QString &path : files) {
        const QFileInfo file(path);
        if (file.suffix().compare("pdf", Qt::CaseInsensitive) != 0 || !file.isFile() || !file.isReadable()) {
            ++ignored;
            continue;
        }
        const QString absolute = file.canonicalFilePath();
        if (absolute.isEmpty() || currentFiles.contains(absolute)) {
            continue;
        }
        auto *item = new QListWidgetItem(icon, showFullPaths ? absolute : file.fileName(), ui->listFilesToPrint);
        item->setToolTip(absolute);
        item->setData(Qt::UserRole, absolute);
        currentFiles.append(absolute);
        SettingsManager::instance().addRecentFile(absolute);
        ++added;
    }
    updatePrintButtonState();
    if (ignored > 0) {
        statusBar()->showMessage(tr("Added: %1  ·  Unreadable or unsupported files: %2")
                                     .arg(added).arg(ignored), 6000);
    } else if (added > 0) {
        statusBar()->showMessage(tr("Documents added: %1").arg(added), 3000);
    }
}

void MainWindow::loadSettings()
{
    SettingsManager& settings = SettingsManager::instance();

    // Load printer settings
    QString lastPrinter = settings.lastUsedPrinter();
    selectedPrinter = lastPrinter;

    // Load color mode
    bool useColor = settings.colorMode();
    colorMode = useColor ? QPrinter::Color : QPrinter::GrayScale;
    (useColor ? ui->radioColor : ui->radioGrayscale)->setChecked(true);

    // Load duplex mode
    bool useDuplex = settings.duplexMode();
    duplexMode = useDuplex ? QPrinter::DuplexAuto : QPrinter::DuplexNone;
    (useDuplex ? ui->radioDuplexBoth : ui->radioOneDuplex)->setChecked(true);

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
    if (!statsLabel) {
        statsLabel = new QLabel(this);
        statusBar()->addPermanentWidget(statsLabel);
    }

    SettingsManager& settings = SettingsManager::instance();
    int totalFiles = settings.totalFilesPrinted();
    int totalPages = settings.totalPagesPrinted();

    statsLabel->setText(tr("Print totals  ·  Documents: %1  ·  Pages: %2")
                           .arg(totalFiles).arg(totalPages));

}

void MainWindow::createMenus()
{
    auto *file = menuBar()->addMenu(tr("&File"));
    file->addAction(tr("Add PDFs…"), QKeySequence::Open, this, &MainWindow::onAddFiles);
    file->addAction(tr("Remove selected"), QKeySequence::Delete, this, &MainWindow::onRemoveSelected);
    file->addAction(tr("Clear queue"), this, &MainWindow::onClearList);

    auto *recent = file->addMenu(tr("Recent files"));
    recent->setToolTipsVisible(true);
    connect(recent, &QMenu::aboutToShow, this, [this, recent]() {
        recent->clear();
        for (const QString &path : SettingsManager::instance().recentFiles()) {
            const QFileInfo fileInfo(path);
            if (fileInfo.isFile()) {
                auto *action = recent->addAction(fileInfo.fileName(), this, [this, path]() {
                    addFilesToList({path});
                });
                action->setToolTip(path);
            }
        }
        if (recent->isEmpty()) {
            recent->addAction(tr("No recent files"))->setEnabled(false);
        } else {
            recent->addSeparator();
            recent->addAction(tr("Clear recent files"), this, []() {
                SettingsManager::instance().clearRecentFiles();
            });
        }
    });

    file->addSeparator();
    file->addAction(tr("Print or save…"), QKeySequence::Print, this, &MainWindow::onPrint);
    file->addAction(tr("Quit"), QKeySequence::Quit, this, &MainWindow::close);

    auto *view = menuBar()->addMenu(tr("&View"));
    auto *paths = view->addAction(tr("Show full paths"));
    paths->setCheckable(true);
    paths->setChecked(showFullPaths);
    connect(paths, &QAction::toggled, this, [this](bool fullPaths) {
        showFullPaths = fullPaths;
        for (int i = 0; i < ui->listFilesToPrint->count(); ++i) {
            auto *item = ui->listFilesToPrint->item(i);
            const QString path = item->data(Qt::UserRole).toString();
            item->setText(fullPaths ? path : QFileInfo(path).fileName());
        }
    });
    auto *icons = view->addAction(tr("Show file icons"));
    icons->setCheckable(true);
    icons->setChecked(showFileIcons);
    connect(icons, &QAction::toggled, this, [this](bool showIcons) {
        showFileIcons = showIcons;
        for (int i = 0; i < ui->listFilesToPrint->count(); ++i) {
            ui->listFilesToPrint->item(i)->setIcon(showIcons ? documentIcon() : QIcon());
        }
    });
    view->addSeparator();
    view->addAction(tr("Print statistics…"), this, &MainWindow::onShowStatistics);

    auto *languageMenu = view->addMenu(tr("Language"));
    auto *languageGroup = new QActionGroup(languageMenu);
    const auto addLanguage = [&](const QString &code, const QString &name) {
        auto *action = languageMenu->addAction(name);
        action->setCheckable(true);
        languageGroup->addAction(action);
        action->setChecked(code == translations.language());
        connect(action, &QAction::triggered, this, [this, code]() {
            changeDisplayLanguage(code);
        });
    };
    addLanguage({}, tr("System language"));
    for (const QString &code : translations.availableLanguages()) {
        const QLocale locale(code);
        QString name = code == "en" ? QStringLiteral("English") : locale.nativeLanguageName();
        if (name.isEmpty()) {
            name = code;
        } else if (code.contains('_')) {
            QString tag = code;
            name += QString(" (%1)").arg(tag.replace('_', '-'));
        }
        addLanguage(code, name);
    }

#if defined(Q_OS_WIN) || defined(Q_OS_LINUX)
    auto *integration = menuBar()->addMenu(tr("&Integration"));
    auto *toggle = integration->addAction(QString());
    const auto refresh = [this, toggle]() {
        toggle->setText(platformIntegration->isContextMenuInstalled()
                            ? tr("Disable file manager integration")
                            : tr("Enable file manager integration"));
    };
    connect(integration, &QMenu::aboutToShow, this, refresh);
    connect(toggle, &QAction::triggered, this, [this, refresh]() {
        const bool installed = platformIntegration->isContextMenuInstalled();
        const auto result = installed ? platformIntegration->uninstallContextMenu()
                                      : platformIntegration->installContextMenu();
        refresh();
        QMessageBox::information(this, "PrintMašina", platformIntegration->getStatusMessage(result));
    });
    refresh();
#endif

    auto *help = menuBar()->addMenu(tr("&Help"));
    help->addAction(tr("Batch printing guide"), this, [this]() {
        QMessageBox::information(this, tr("Batch printing guide"),
            tr("Add or drop PDFs into the queue. Drag rows to set the print order. "
               "Select a printer and choose Print to submit the batch, or select PDF file to save it.\n\n"
               "On Windows, enable file manager integration, select PDFs in File Explorer, "
               "then choose “Print with PrintMašina” from the context menu. "
               "On Windows 11, look under “Show more options”.\n\n"
               "On Linux, use the file manager’s “Open With” menu to open PDFs in PrintMašina."));
    });
    help->addAction(tr("About PrintMašina"), this, [this]() {
        QMessageBox::about(this, tr("About PrintMašina"),
            tr("<b>PrintMašina %1</b><br>Batch PDF printing with Qt %2.")
                .arg(QCoreApplication::applicationVersion(), qVersion()));
    });
    help->addAction(tr("About Qt"), qApp, &QApplication::aboutQt);
}

void MainWindow::changeDisplayLanguage(const QString &language)
{
    SettingsManager::instance().setDisplayLanguage(language);
    if (language == translations.language()) {
        return;
    }

    translations.setLanguage(language);
    ui->retranslateUi(this);
    ui->cmbPrinterList->setItemText(ui->cmbPrinterList->count() - 1, tr("PDF file"));
    statusBar()->clearMessage();
    updateStatusBar();
    updatePrintButtonState();

    for (QAction *action : menuBar()->actions()) {
        if (QMenu *menu = action->menu()) {
            menu->deleteLater();
        }
    }
    menuBar()->clear();
    createMenus();
}

void MainWindow::onShowStatistics()
{
    auto &settings = SettingsManager::instance();
    const QString summary = tr("Documents sent to print: %1\nPages sent to print: %2")
        .arg(settings.totalFilesPrinted()).arg(settings.totalPagesPrinted());

    QMessageBox dialog(QMessageBox::Information, tr("Print statistics"), summary, QMessageBox::Close, this);
    auto *exportButton = dialog.addButton(tr("Export…"), QMessageBox::ActionRole);
    auto *resetButton = dialog.addButton(tr("Reset…"), QMessageBox::DestructiveRole);
    dialog.exec();

    if (dialog.clickedButton() == exportButton) {
        const QString path = QFileDialog::getSaveFileName(this, tr("Export print statistics"),
                                                          "PrintMasina.txt", tr("Text files (*.txt)"),
                                                          nullptr, fileDialogOptions);
        if (!path.isEmpty()) {
            QSaveFile file(path);
            const QByteArray text = (summary + '\n').toUtf8();
            if (!file.open(QIODevice::WriteOnly) || file.write(text) != text.size() || !file.commit()) {
                QMessageBox::warning(this, "PrintMašina", tr("Could not save print statistics."));
            }
        }
    } else if (dialog.clickedButton() == resetButton &&
               QMessageBox::question(this, tr("Reset print statistics"),
                   tr("Reset the saved document and page totals?")) == QMessageBox::Yes) {
        settings.resetStatistics();
        updateStatusBar();
    }
}
