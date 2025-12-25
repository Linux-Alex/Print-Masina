#include "platformintegration.h"
#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QTextStream>
#include <QCoreApplication>
#include <QProcess>
#include <QDebug>

#ifdef Q_OS_WIN
#include <windows.h>
#include <winreg.h>
#endif

PlatformIntegration::PlatformIntegration(QObject *parent)
    : QObject(parent)
    , m_contextMenuName("Natistni z PrintMašino")
{
}

bool PlatformIntegration::isContextMenuInstalled() const
{
#ifdef Q_OS_LINUX
    QFile desktopFile(getDesktopFilePath());
    return desktopFile.exists();

#elif defined(Q_OS_WIN)
    // Check registry
    HKEY hKey;
    LONG result = RegOpenKeyExA(HKEY_CLASSES_ROOT,
                                "SystemFileAssociations\\.pdf\\Shell\\PrintWithPrintMašina",
                                0, KEY_READ, &hKey);

    if (result == ERROR_SUCCESS) {
        RegCloseKey(hKey);
        return true;
    }
    return false;

#else
    return false;
#endif
}

PlatformIntegration::InstallStatus PlatformIntegration::installContextMenu()
{
    if (isContextMenuInstalled()) {
        return AlreadyInstalled;
    }

#ifdef Q_OS_LINUX
    QString appPath = getExecutablePath();
    if (appPath.isEmpty()) {
        return Failed;
    }

    if (createDesktopFile(appPath)) {
        // Update mime database
        QProcess process;
        process.start("update-desktop-database",
                      QStringList() << QStandardPaths::writableLocation(QStandardPaths::ApplicationsLocation));
        process.waitForFinished();

        // Also update mime types
        process.start("xdg-mime", QStringList() << "default" << "PrintMašina.desktop" << "application/pdf");
        process.waitForFinished();

        emit installationStatusChanged(true);
        return Success;
    }
    return Failed;

#elif defined(Q_OS_WIN)
    QString appPath = getExecutablePath();
    if (appPath.isEmpty()) {
        return Failed;
    }

    if (createRegistryEntries(appPath)) {
        // Notify shell of changes
        SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, nullptr, nullptr);
        emit installationStatusChanged(true);
        return Success;
    }
    return Failed;

#else
    return NotSupported;
#endif
}

PlatformIntegration::InstallStatus PlatformIntegration::uninstallContextMenu()
{
    if (!isContextMenuInstalled()) {
        return AlreadyInstalled;
    }

#ifdef Q_OS_LINUX
    if (removeDesktopFile()) {
        // Update mime database
        QProcess process;
        process.start("update-desktop-database",
                      QStringList() << QStandardPaths::writableLocation(QStandardPaths::ApplicationsLocation));
        process.waitForFinished();

        emit installationStatusChanged(false);
        return Success;
    }
    return Failed;

#elif defined(Q_OS_WIN
    if (removeRegistryEntries()) {
        SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, nullptr, nullptr);
        emit installationStatusChanged(false);
        return Success;
    }
    return Failed;

#else
    return NotSupported;
#endif
}

QString PlatformIntegration::getStatusMessage(InstallStatus status) const
{
    switch (status) {
    case Success:
        return tr("Kontekstni meni uspešno nameščen!");
    case AlreadyInstalled:
        return tr("Kontekstni meni je že nameščen.");
    case PermissionDenied:
        return tr("Dovoljenja zavrnjena. Zaženi kot administrator/root.");
    case Failed:
        return tr("Namestitev ni uspela.");
    case NotSupported:
        return tr("Ta platforma ni podprta.");
    default:
        return tr("Neznana napaka.");
    }
}

QString PlatformIntegration::getPlatformName() const
{
#ifdef Q_OS_LINUX
    return "Linux";
#elif defined(Q_OS_WIN)
    return "Windows";
#elif defined(Q_OS_MACOS)
    return "macOS";
#else
    return "Unknown";
#endif
}

#ifdef Q_OS_LINUX
bool PlatformIntegration::createDesktopFile(const QString &appPath) const
{
    QString desktopDir = QStandardPaths::writableLocation(QStandardPaths::ApplicationsLocation);
    QDir dir(desktopDir);
    if (!dir.exists()) {
        dir.mkpath(".");
    }

    QString desktopFilePath = dir.filePath("PrintMašina.desktop");
    QFile file(desktopFilePath);

    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        qWarning() << "Cannot create desktop file:" << file.errorString();
        return false;
    }

    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8);

    // Properly escape the path - handle spaces and special characters
    QString escapedPath = appPath;

    // Double quotes for paths with spaces
    if (escapedPath.contains(' ')) {
        escapedPath = "\"" + escapedPath + "\"";
    }

    out << "[Desktop Entry]\n";
    out << "Type=Application\n";
    out << "Name=PrintMašina\n";
    out << "GenericName=Batch PDF Printer\n";
    out << "Comment=Batch print PDF files\n";
    out << "Exec=" << escapedPath << " %F\n";
    out << "Icon=printer\n";
    out << "Terminal=false\n";
    out << "Categories=Utility;\n";
    out << "MimeType=application/pdf;\n";
    out << "Actions=Print;\n";
    out << "Keywords=pdf;print;batch;printing;tisk;tiskanje;\n";
    out << "StartupNotify=true\n";
    out << "\n";
    out << "[Desktop Action Print]\n";
    out << "Name=Natisni z PrintMašino\n";
    out << "Exec=" << escapedPath << " %F\n";
    out << "Icon=printer\n";

    file.close();

    // Make it executable
    file.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner |
                        QFile::ReadGroup | QFile::ExeGroup |
                        QFile::ReadOther | QFile::ExeOther);

    qDebug() << "Created desktop file at:" << desktopFilePath;
    qDebug() << "Exec command:" << escapedPath << "%F";

    return true;
}

bool PlatformIntegration::removeDesktopFile() const
{
    QString desktopFilePath = getDesktopFilePath();
    if (QFile::exists(desktopFilePath)) {
        return QFile::remove(desktopFilePath);
    }
    return true; // Already removed
}

QString PlatformIntegration::getDesktopFilePath() const
{
    QString desktopDir = QStandardPaths::writableLocation(QStandardPaths::ApplicationsLocation);
    return QDir(desktopDir).filePath("PrintMašina.desktop");
}

QString PlatformIntegration::getExecutablePath() const
{
    // Get the absolute path of the current executable
    QString appPath = QCoreApplication::applicationFilePath();

    // Resolve symlinks to get actual path
    QFileInfo appInfo(appPath);
    if (appInfo.isSymLink()) {
        appPath = appInfo.symLinkTarget();
    }

    // Get absolute canonical path
    appPath = QFileInfo(appPath).canonicalFilePath();

    if (appPath.isEmpty()) {
        qWarning() << "Could not determine executable path";
        return QString();
    }

    // Verify the file exists and is executable
    if (!QFile::exists(appPath)) {
        qWarning() << "Executable does not exist:" << appPath;
        return QString();
    }

    // Check if it's executable
    QFile appFile(appPath);
    if (!appFile.permissions().testFlag(QFile::ExeUser)) {
        qWarning() << "Executable is not executable:" << appPath;

        // Try to make it executable
        appFile.setPermissions(appFile.permissions() | QFile::ExeUser | QFile::ExeGroup | QFile::ExeOther);
    }

    qDebug() << "Using executable path:" << appPath;
    return appPath;
}
#endif

#ifdef Q_OS_WIN
bool PlatformIntegration::createRegistryEntries(const QString &appPath) const
{
    QString command = QString("\"%1\" \"%2\"").arg(appPath).arg("%1");

    // Create registry entries for PDF files
    HKEY hKey;
    LONG result;

    // Create PrintMašina key
    result = RegCreateKeyExA(HKEY_CLASSES_ROOT,
                             "SystemFileAssociations\\.pdf\\Shell\\PrintWithPrintMašina",
                             0, nullptr, REG_OPTION_NON_VOLATILE,
                             KEY_WRITE, nullptr, &hKey, nullptr);

    if (result != ERROR_SUCCESS) return false;

    // Set display name
    const char *displayName = "Natistni z PrintMašino";
    result = RegSetValueExA(hKey, nullptr, 0, REG_SZ,
                            (const BYTE*)displayName, strlen(displayName) + 1);
    if (result != ERROR_SUCCESS) {
        RegCloseKey(hKey);
        return false;
    }

    RegCloseKey(hKey);

    // Create command key
    result = RegCreateKeyExA(HKEY_CLASSES_ROOT,
                             "SystemFileAssociations\\.pdf\\Shell\\PrintWithPrintMašina\\command",
                             0, nullptr, REG_OPTION_NON_VOLATILE,
                             KEY_WRITE, nullptr, &hKey, nullptr);

    if (result != ERROR_SUCCESS) return false;

    // Set command
    QByteArray commandBytes = command.toUtf8();
    result = RegSetValueExA(hKey, nullptr, 0, REG_SZ,
                            (const BYTE*)commandBytes.constData(), commandBytes.size() + 1);

    RegCloseKey(hKey);
    return (result == ERROR_SUCCESS);
}

bool PlatformIntegration::removeRegistryEntries() const
{
    // Delete the entire PrintMašina registry tree
    LONG result = RegDeleteTreeA(HKEY_CLASSES_ROOT,
                                 "SystemFileAssociations\\.pdf\\Shell\\PrintWithPrintMašina");

    return (result == ERROR_SUCCESS || result == ERROR_FILE_NOT_FOUND);
}

QString PlatformIntegration::getExecutablePath() const
{
    QString path = QCoreApplication::applicationFilePath();
    return QDir::toNativeSeparators(path);
}
#endif
