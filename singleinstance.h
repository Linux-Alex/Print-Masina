#ifndef SINGLEINSTANCE_H
#define SINGLEINSTANCE_H

#include <QObject>
#include <QSharedMemory>
#include <QLocalServer>
#include <QLocalSocket>
#include <QSystemSemaphore>

class SingleInstance : public QObject
{
    Q_OBJECT
public:
    explicit SingleInstance(const QString &key, QObject *parent = nullptr);
    ~SingleInstance();

    bool isAnotherRunning();
    bool tryToRun();
    void release();

signals:
    void newInstanceStarted(const QStringList &args);

public slots:
    void sendArguments(const QStringList &args);

private slots:
    void handleNewConnection();
    void readSocket();

private:
    const QString m_key;
    const QString m_memLockKey;
    const QString m_sharedMemKey;
    const QString m_socketName;

    QSharedMemory m_sharedMem;
    QSystemSemaphore m_memLock;
    QLocalServer *m_localServer;

    Q_DISABLE_COPY(SingleInstance)
};

#endif // SINGLEINSTANCE_H
