#include "printprogressdialog.h"

#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include <QVBoxLayout>

PrintProgressDialog::PrintProgressDialog(int totalFiles, QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(tr("Processing batch"));
    setModal(true);
    setMinimumWidth(420);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(18, 18, 18, 18);
    layout->setSpacing(12);
    currentFileLabel = new QLabel(tr("Preparing documents…"), this);
    currentFileLabel->setTextFormat(Qt::PlainText);
    currentFileLabel->setWordWrap(true);
    layout->addWidget(currentFileLabel);

    progressBar = new QProgressBar(this);
    progressBar->setRange(0, totalFiles);
    progressBar->setValue(0);
    progressBar->setFormat(tr("%v of %m documents"));
    layout->addWidget(progressBar);

    cancelButton = new QPushButton(tr("Cancel"), this);
    connect(cancelButton, &QPushButton::clicked, this, &PrintProgressDialog::reject);
    layout->addWidget(cancelButton, 0, Qt::AlignRight);
}

void PrintProgressDialog::setCurrentFile(const QString &filename)
{
    currentFileLabel->setText(filename);
}

void PrintProgressDialog::setProgress(int value)
{
    progressBar->setValue(value);
}

void PrintProgressDialog::reject()
{
    canceled = true;
    cancelButton->setEnabled(false);
    currentFileLabel->setText(tr("Canceling…"));
}
