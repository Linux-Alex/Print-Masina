#ifndef PRINTPROGRESSDIALOG_H
#define PRINTPROGRESSDIALOG_H

#include <QDialog>

class QLabel;
class QProgressBar;
class QPushButton;

class PrintProgressDialog : public QDialog
{
    Q_OBJECT

public:
    explicit PrintProgressDialog(int totalFiles, QWidget *parent = nullptr);
    void setCurrentFile(const QString &filename);
    void setProgress(int value);
    bool wasCanceled() const { return canceled; }

public slots:
    void reject() override;

private:
    QProgressBar *progressBar;
    QLabel *currentFileLabel;
    QPushButton *cancelButton;
    bool canceled = false;
};

#endif
