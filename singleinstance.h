#ifndef SINGLEINSTANCE_H
#define SINGLEINSTANCE_H

#include <QLocalServer>
#include <QLockFile>
#include <QStringList>

class SingleInstance : public QObject
{
    Q_OBJECT

public:
    explicit SingleInstance(QObject *parent = nullptr);
    bool tryToRun();
    bool sendArguments(const QStringList &args) const;

signals:
    void newInstanceStarted(const QStringList &args);

private:
    QLockFile lock;
    QLocalServer server;
};

#endif
