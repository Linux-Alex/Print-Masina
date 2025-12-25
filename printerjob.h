#ifndef PRINTERJOB_H
#define PRINTERJOB_H

#include <QObject>
#include <QPrinter>
#include <QString>
#include <QTimer>

class PrinterJob : public QObject
{
    Q_OBJECT

public:
    explicit PrinterJob(const QString &filePath, QPrinter *printer, QObject *parent = nullptr);
    ~PrinterJob();

    void start();
    void cancel();
    bool isFinished() const;
    bool wasSuccessful() const;
    QString errorString() const;

signals:
    void started();
    void progress(int currentPage, int totalPages);
    void finished(bool success);
    void error(const QString &message);

private slots:
    void checkPrintStatus();

private:
    bool printDocument();

    QString m_filePath;
    QPrinter *m_printer;
    QTimer *m_statusTimer;
    bool m_finished;
    bool m_success;
    QString m_error;
    int m_pagesPrinted;
    int m_totalPages;
};

#endif // PRINTERJOB_H
