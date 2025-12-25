#ifndef PLATFORMINTEGRATION_H
#define PLATFORMINTEGRATION_H

#include <QObject>
#include <QString>

class PlatformIntegration : public QObject
{
    Q_OBJECT

public:
    explicit PlatformIntegration(QObject *parent = nullptr);

    enum InstallStatus {
        Success,
        AlreadyInstalled,
        PermissionDenied,
        Failed,
        NotSupported
    };

    // Check if context menu is installed
    bool isContextMenuInstalled() const;

    // Install/Uninstall context menu
    InstallStatus installContextMenu();
    InstallStatus uninstallContextMenu();

    // Get status message
    QString getStatusMessage(InstallStatus status) const;

    // Get current platform
    QString getPlatformName() const;

signals:
    void installationStatusChanged(bool installed);

private:
#ifdef Q_OS_LINUX
    bool createDesktopFile(const QString &appPath) const;
    bool removeDesktopFile() const;
    QString getDesktopFilePath() const;
    QString getExecutablePath() const;
#endif

#ifdef Q_OS_WIN
    bool createRegistryEntries(const QString &appPath) const;
    bool removeRegistryEntries() const;
    QString getExecutablePath() const;
#endif

    QString m_contextMenuName;
};

#endif // PLATFORMINTEGRATION_H
