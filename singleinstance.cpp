#include "singleinstance.h"
#include <QCoreApplication>
#include <QDataStream>
#include <QDebug>

SingleInstance::SingleInstance(const QString &key, QObject *parent)
    : QObject(parent)
    , m_key(key)
    , m_memLockKey(m_key + "_mem_lock")
    , m_sharedMemKey(m_key + "_shared_mem")
    , m_socketName(m_key + "_socket")
    , m_sharedMem(m_sharedMemKey)
    , m_memLock(m_memLockKey, 1)
    , m_localServer(nullptr)
{
}

SingleInstance::~SingleInstance()
{
    release();
}

bool SingleInstance::isAnotherRunning()
{
    if (m_sharedMem.isAttached()) {
        return false;
    }

    m_memLock.acquire();
    const bool isRunning = m_sharedMem.attach();
    if (isRunning) {
        m_sharedMem.detach();
    }
    m_memLock.release();

    return isRunning;
}

bool SingleInstance::tryToRun()
{
    if (isAnotherRunning()) {
        return false;
    }

    m_memLock.acquire();
    const bool result = m_sharedMem.create(sizeof(quint64));
    m_memLock.release();

    if (!result) {
        release();
        return false;
    }

    // Create local server to receive messages from other instances
    m_localServer = new QLocalServer(this);
    connect(m_localServer, &QLocalServer::newConnection,
            this, &SingleInstance::handleNewConnection);

    // Remove any existing server with the same name
    QLocalServer::removeServer(m_socketName);

    if (!m_localServer->listen(m_socketName)) {
        qWarning() << "Failed to create local server:" << m_localServer->errorString();
        delete m_localServer;
        m_localServer = nullptr;
        return false;
    }

    return true;
}

void SingleInstance::release()
{
    if (m_localServer) {
        m_localServer->close();
        delete m_localServer;
        m_localServer = nullptr;
    }

    m_memLock.acquire();
    if (m_sharedMem.isAttached()) {
        m_sharedMem.detach();
    }
    m_memLock.release();
}

void SingleInstance::sendArguments(const QStringList &args)
{
    if (args.isEmpty()) {
        return;
    }

    // Connect to the existing instance
    QLocalSocket socket;
    socket.connectToServer(m_socketName);

    if (socket.waitForConnected(1000)) {
        QByteArray buffer;
        QDataStream stream(&buffer, QIODevice::WriteOnly);
        stream.setVersion(QDataStream::Qt_6_0);

        // Write the arguments
        stream << args;

        // Write the size first
        qint32 size = buffer.size();
        socket.write(reinterpret_cast<const char*>(&size), sizeof(qint32));

        // Then write the data
        socket.write(buffer);
        socket.flush();
        socket.waitForBytesWritten(1000);
        socket.disconnectFromServer();

        qDebug() << "Sent arguments to existing instance:" << args;
    } else {
        qWarning() << "Failed to connect to existing instance:" << socket.errorString();
    }
}

void SingleInstance::handleNewConnection()
{
    QLocalSocket *socket = m_localServer->nextPendingConnection();
    if (socket) {
        connect(socket, &QLocalSocket::readyRead, this, &SingleInstance::readSocket);
        connect(socket, &QLocalSocket::disconnected, socket, &QLocalSocket::deleteLater);
    }
}

void SingleInstance::readSocket()
{
    QLocalSocket *socket = qobject_cast<QLocalSocket*>(sender());
    if (!socket) {
        return;
    }

    QDataStream stream(socket);
    stream.setVersion(QDataStream::Qt_6_0);

    while (socket->bytesAvailable() > 0) {
        // Read the size first
        if (socket->bytesAvailable() < static_cast<int>(sizeof(qint32))) {
            return;
        }

        qint32 size;
        stream.readRawData(reinterpret_cast<char*>(&size), sizeof(qint32));

        // Wait for the complete data
        while (socket->bytesAvailable() < size) {
            socket->waitForReadyRead(100);
        }

        // Read the data
        QByteArray buffer = socket->read(size);
        QDataStream dataStream(&buffer, QIODevice::ReadOnly);
        dataStream.setVersion(QDataStream::Qt_6_0);

        QStringList args;
        dataStream >> args;

        if (!args.isEmpty()) {
            qDebug() << "Received arguments from new instance:" << args;
            emit newInstanceStarted(args);
        }
    }
}
