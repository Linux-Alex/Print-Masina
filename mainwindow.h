#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QPrinter>
#include <QStringList>
#include <QListWidgetItem>

// Forward declarations
class PrintProgressDialog;
class QLabel;
class PlatformIntegration;

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr, const QStringList &files = QStringList());
    ~MainWindow();

protected:
    void closeEvent(QCloseEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dragMoveEvent(QDragMoveEvent *event) override;
    void dragLeaveEvent(QDragLeaveEvent *event) override;
    void dropEvent(QDropEvent *event) override;

private slots:
    void onAddFiles();
    void onRemoveSelected();
    void onClearList();
    void onPrint();
    void updatePrintButtonState();
    void onPrinterChanged(int index);
    void onColorModeChanged(bool checked);
    void onDuplexModeChanged(bool checked);
    void onFilesListOrderChanged();
    void onPrintCanceled();
    void onAdvancedSettings();
    void onShowStatistics();
    void onClearRecentFiles();
    void onContextMenuInstall();
    void onContextMenuUninstall();
    void onIntegrationStatusChanged(bool installed);

private:
    void setupUi();
    void loadInitialFiles(const QStringList &files);
    void setupConnections();
    void retranslateUi();
    void printFiles();
    bool printPdfFile(const QString &filePath, QPrinter &printer);
    void loadSettings();
    void saveSettings();
    void updateStatusBar();
    void createMenus();

    Ui::MainWindow *ui;
    QStringList currentFiles;
    QPrinter::DuplexMode duplexMode;
    QPrinter::ColorMode colorMode;
    QString selectedPrinter;
    PrintProgressDialog *progressDialog;
    bool printingInProgress;

    // Status bar widgets
    QLabel *statusLabel;
    QLabel *statsLabel;

    // Printer
    void startNextPrintJob();
    void finishPrinting();
    void printFilesSequentially(int copies);

    PlatformIntegration *platformIntegration;

    // Helper function
    void addFilesToList(const QStringList &files);
    void updateFileListOrder();
};
#endif // MAINWINDOW_H
