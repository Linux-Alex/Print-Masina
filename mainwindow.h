#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QPrinter>
#include <QStringList>
#include <QListWidgetItem>

// Forward declarations
class QLabel;
class AppTranslations;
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
    MainWindow(AppTranslations &translations, QWidget *parent = nullptr, const QStringList &files = {});
    ~MainWindow();
    void addFilesToList(const QStringList &files);

protected:
    void closeEvent(QCloseEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;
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
    void onAdvancedSettings();
    void onShowStatistics();

private:
    void setupUi();
    void loadInitialFiles(const QStringList &files);
    void setupConnections();
    void printFiles();
    bool showBatchPreview(const QStringList &files);
    void setDropActive(bool active);
    QIcon documentIcon() const;
    void loadSettings();
    void saveSettings();
    void updateStatusBar();
    void createMenus();
    void changeDisplayLanguage(const QString &language);

    Ui::MainWindow *ui;
    AppTranslations &translations;
    QStringList currentFiles;
    QPrinter::DuplexMode duplexMode;
    QPrinter::ColorMode colorMode;
    QString selectedPrinter;
    bool printingInProgress;
    bool showFullPaths = false;
    bool showFileIcons = true;

    // Status bar widgets
    QLabel *statsLabel;

    PlatformIntegration *platformIntegration;

    // Helper function
    void updateFileListOrder();
};
#endif // MAINWINDOW_H
