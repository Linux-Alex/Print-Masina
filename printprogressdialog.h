#ifndef PRINTPROGRESSDIALOG_H
#define PRINTPROGRESSDIALOG_H

#include <QDialog>
#include <QLabel>
#include <QProgressBar>

QT_BEGIN_NAMESPACE
namespace Ui {
class PrintProgressDialog;
}
QT_END_NAMESPACE

class PrintProgressDialog : public QDialog
{
    Q_OBJECT
public:
    explicit PrintProgressDialog(int totalFiles, QWidget *parent = nullptr);
    ~PrintProgressDialog();

    void setCurrentFile(const QString &filename);
    void setProgress(int value);
    bool wasCanceled() const;

signals:
    void canceled();

private slots:
    void onCancel();

private:
    QProgressBar *progressBar;
    QLabel *currentFileLabel;
    QLabel *statusLabel;
    QPushButton *cancelButton;
    bool m_canceled;

};

#endif // PRINTPROGRESSDIALOG_H
