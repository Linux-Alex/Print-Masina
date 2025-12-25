#include "printprogressdialog.h"
#include <QFileInfo>
#include <QPushButton>
#include <QVBoxLayout>


PrintProgressDialog::PrintProgressDialog(int totalFiles, QWidget *parent)
    : QDialog(parent)
    , m_canceled(false)
{
    setWindowTitle("PrintMašina - Tiskanje v teku");
    setModal(true);
    setFixedSize(400, 150);

    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    // Status label
    statusLabel = new QLabel(QString("Tiskam %1 datotek...").arg(totalFiles), this);
    mainLayout->addWidget(statusLabel);

    // Current file label
    currentFileLabel = new QLabel("", this);
    currentFileLabel->setWordWrap(true);
    mainLayout->addWidget(currentFileLabel);

    // Progress bar
    progressBar = new QProgressBar(this);
    progressBar->setRange(0, totalFiles);
    progressBar->setValue(0);
    progressBar->setTextVisible(true);
    progressBar->setFormat("%v/%m datotek");
    mainLayout->addWidget(progressBar);

    // Cancel button
    QHBoxLayout *buttonLayout = new QHBoxLayout();
    buttonLayout->addStretch();

    cancelButton = new QPushButton("Prekliči", this);
    connect(cancelButton, &QPushButton::clicked, this, &PrintProgressDialog::onCancel);
    buttonLayout->addWidget(cancelButton);

    mainLayout->addLayout(buttonLayout);
}

PrintProgressDialog::~PrintProgressDialog()
{
}

void PrintProgressDialog::setCurrentFile(const QString &filename)
{
    QFileInfo info(filename);
    QString displayName = info.fileName();

    // Truncate long names
    if (displayName.length() > 40) {
        displayName = displayName.left(20) + "..." + displayName.right(20);
    }

    currentFileLabel->setText("Tiskam: " + displayName);

    // Also update status label
    statusLabel->setText(QString("Datoteka %1 od %2")
                             .arg(progressBar->value() + 1)
                             .arg(progressBar->maximum()));
}

void PrintProgressDialog::setProgress(int value)
{
    progressBar->setValue(value);
}

bool PrintProgressDialog::wasCanceled() const
{
    return m_canceled;
}

void PrintProgressDialog::onCancel()
{
    m_canceled = true;
    cancelButton->setEnabled(false);
    statusLabel->setText("Preklicujem...");
    emit canceled();
}
