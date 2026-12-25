#include "singleinstance.h"

#include <QCryptographicHash>
#include <QDir>
#include <QElapsedTimer>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLocalSocket>
#include <QStandardPaths>
#include <QThread>

namespace
{
constexpr int maxMessage = 4 * 1024 * 1024;

QString instanceDirectory()
{
    QString directory = QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation);
    if (directory.isEmpty()) {
        directory = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    }
    QDir().mkpath(directory);
    return directory;
}

QString socketName()
{
    const QByteArray id = QCryptographicHash::hash(instanceDirectory().toUtf8(), QCryptographicHash::Sha256);
    return QString("PrintMasina-%1").arg(QString::fromLatin1(id.toHex().left(16)));
}
}

SingleInstance::SingleInstance(QObject *parent)
    : QObject(parent)
    , lock(QDir(instanceDirectory()).filePath("printmasina.lock"))
{
    lock.setStaleLockTime(0);
    server.setSocketOptions(QLocalServer::UserAccessOption);
    connect(&server, &QLocalServer::newConnection, this, [this]() {
        while (QLocalSocket *client = server.nextPendingConnection()) {
            client->setReadBufferSize(maxMessage);
            const auto read = [this, client]() {
                if (client->canReadLine()) {
                    const QJsonDocument data = QJsonDocument::fromJson(client->readLine(maxMessage));
                    if (data.isArray()) {
                        QStringList files;
                        for (const QJsonValue &value : data.array()) {
                            if (value.isString()) {
                                files.append(value.toString());
                            }
                        }
                        client->write("ok\n");
                        client->disconnectFromServer();
                        emit newInstanceStarted(files);
                        return;
                    }
                    client->abort();
                } else if (client->bytesAvailable() >= maxMessage) {
                    client->abort();
                }
            };
            connect(client, &QLocalSocket::readyRead, this, read);
            connect(client, &QLocalSocket::disconnected, client, &QObject::deleteLater);
            if (client->state() == QLocalSocket::UnconnectedState) {
                client->deleteLater();
            } else {
                read();
            }
        }
    });
}

bool SingleInstance::tryToRun()
{
    if (!lock.tryLock()) {
        return false;
    }

    QLocalServer::removeServer(socketName());
    if (!server.listen(socketName())) {
        lock.unlock();
        return false;
    }
    return true;
}

bool SingleInstance::sendArguments(const QStringList &args) const
{
    const QByteArray packet = QJsonDocument(QJsonArray::fromStringList(args)).toJson(QJsonDocument::Compact) + '\n';
    if (packet.size() >= maxMessage) {
        return false;
    }

    QElapsedTimer timer;
    timer.start();
    while (timer.elapsed() < 2500) {
        QLocalSocket client;
        client.connectToServer(socketName());
        if (client.waitForConnected(150)) {
            if (client.write(packet) != packet.size()) {
                return false;
            }
            client.flush();
            return (client.canReadLine() || client.waitForReadyRead(2000))
                && client.readLine() == "ok\n";
        }
        QThread::msleep(40);
    }
    return false;
}
