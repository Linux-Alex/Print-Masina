#ifndef PLATFORMINTEGRATION_H
#define PLATFORMINTEGRATION_H

#include <QObject>

class PlatformIntegration : public QObject
{
    Q_OBJECT

public:
    explicit PlatformIntegration(QObject *parent = nullptr);

    enum InstallStatus { Success, AlreadyInstalled, Failed, NotSupported };

    bool isContextMenuInstalled() const;
    InstallStatus installContextMenu();
    InstallStatus uninstallContextMenu();
    QString getStatusMessage(InstallStatus status) const;
};

#endif
