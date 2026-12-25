#include "platformintegration.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QSaveFile>
#include <QSettings>
#include <QStandardPaths>

#ifdef Q_OS_WIN
#include "windowsshell.h"
#include <shlobj.h>
#endif

namespace
{
#ifdef Q_OS_WIN
const QString registryRoot = "HKEY_CURRENT_USER\\Software\\Classes";
const QString verbKey = "SystemFileAssociations/.pdf/shell/PrintWithPrintMašina";

QString serverKey()
{
    return QString("CLSID/%1/LocalServer32").arg(WindowsShell::classId());
}

QString serverCommand()
{
    return QString("\"%1\"").arg(QDir::toNativeSeparators(QCoreApplication::applicationFilePath()));
}
#elif defined(Q_OS_LINUX)
QString desktopFilePath()
{
    return QDir(QStandardPaths::writableLocation(QStandardPaths::ApplicationsLocation))
        .filePath("PrintMašina.desktop");
}

void refreshDesktopDatabase()
{
    const QString tool = QStandardPaths::findExecutable("update-desktop-database");
    if (!tool.isEmpty()) {
        QProcess::startDetached(tool, {QFileInfo(desktopFilePath()).absolutePath()});
    }
}
#endif
}

PlatformIntegration::PlatformIntegration(QObject *parent)
    : QObject(parent)
{
}

bool PlatformIntegration::isContextMenuInstalled() const
{
#ifdef Q_OS_WIN
    QSettings registry(registryRoot, QSettings::NativeFormat);
    return registry.value(verbKey + "/DropTarget/CLSID").toString() == WindowsShell::classId()
        && registry.value(serverKey() + "/Default").toString() == serverCommand();
#elif defined(Q_OS_LINUX)
    return QFile::exists(desktopFilePath());
#else
    return false;
#endif
}

PlatformIntegration::InstallStatus PlatformIntegration::installContextMenu()
{
    if (isContextMenuInstalled()) {
        return AlreadyInstalled;
    }

#ifdef Q_OS_WIN
    QSettings registry(registryRoot, QSettings::NativeFormat);
    registry.setValue(serverKey() + "/Default", serverCommand());
    registry.setValue(verbKey + "/Default", tr("Print with PrintMašina"));
    registry.setValue(verbKey + "/Icon", serverCommand() + ",0");
    registry.setValue(verbKey + "/MultiSelectModel", "Player");
    registry.setValue(verbKey + "/DropTarget/CLSID", WindowsShell::classId());
    registry.remove(verbKey + "/command");
    registry.sync();
    if (registry.status() != QSettings::NoError || !isContextMenuInstalled()) {
        return Failed;
    }
    SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, nullptr, nullptr);
#elif defined(Q_OS_LINUX)
    if (!QDir().mkpath(QFileInfo(desktopFilePath()).absolutePath())) {
        return Failed;
    }

    QString command = QCoreApplication::applicationFilePath();
    command.replace("\\", "\\\\\\\\").replace("\"", "\\\\\"").replace("$", "\\\\$")
        .replace(QChar(0x60), QString("\\\\") + QChar(0x60)).replace("%", "%%");
    const QByteArray entry = QStringLiteral(
        "[Desktop Entry]\n"
        "Type=Application\n"
        "Name=PrintMašina\n"
        "Comment=Batch print PDF documents\n"
        "Comment[sl]=Skupinsko tiskanje dokumentov PDF\n"
        "Comment[de]=PDF-Dokumente im Stapel drucken\n"
        "Exec=\"%1\" %F\n"
        "Icon=printer\n"
        "Terminal=false\n"
        "Categories=Office;\n"
        "MimeType=application/pdf;\n").arg(command).toUtf8();

    QSaveFile file(desktopFilePath());
    if (!file.open(QIODevice::WriteOnly) || file.write(entry) != entry.size() || !file.commit()) {
        return Failed;
    }
    refreshDesktopDatabase();
#else
    return NotSupported;
#endif

    return Success;
}

PlatformIntegration::InstallStatus PlatformIntegration::uninstallContextMenu()
{
#ifdef Q_OS_WIN
    QSettings registry(registryRoot, QSettings::NativeFormat);
    registry.remove(verbKey);
    registry.remove("CLSID/" + WindowsShell::classId());
    registry.sync();
    if (registry.status() != QSettings::NoError) {
        return Failed;
    }
    SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, nullptr, nullptr);
#elif defined(Q_OS_LINUX)
    if (QFile::exists(desktopFilePath()) && !QFile::remove(desktopFilePath())) {
        return Failed;
    }
    refreshDesktopDatabase();
#else
    return NotSupported;
#endif

    return Success;
}

QString PlatformIntegration::getStatusMessage(InstallStatus status) const
{
    switch (status) {
    case Success:
        return tr("File manager integration updated.");
    case AlreadyInstalled:
        return tr("File manager integration is already enabled.");
    case NotSupported:
        return tr("File manager integration is unavailable on this platform.");
    case Failed:
        return tr("Could not update file manager integration.");
    }
    return {};
}
