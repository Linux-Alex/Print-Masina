#include "settingsmanager.h"
#include <QStandardPaths>
#include <QDir>
#include <QPageSize>

SettingsManager::SettingsManager()
    : settings("PrintMašina", "PrintMašina")
{
}

SettingsManager& SettingsManager::instance()
{
    static SettingsManager instance;
    return instance;
}

QString SettingsManager::displayLanguage() const
{
    return settings.value("options/displayLanguage").toString();
}

void SettingsManager::setDisplayLanguage(const QString &language)
{
    settings.setValue("options/displayLanguage", language);
}

QString SettingsManager::lastUsedPrinter() const
{
    return settings.value("printer/lastUsed", "").toString();
}

void SettingsManager::setLastUsedPrinter(const QString &printer)
{
    settings.setValue("printer/lastUsed", printer);
}

bool SettingsManager::colorMode() const
{
    return settings.value("printer/colorMode", true).toBool();
}

void SettingsManager::setColorMode(bool color)
{
    settings.setValue("printer/colorMode", color);
}

bool SettingsManager::duplexMode() const
{
    return settings.value("printer/duplexMode", true).toBool();
}

void SettingsManager::setDuplexMode(bool duplex)
{
    settings.setValue("printer/duplexMode", duplex);
}

QByteArray SettingsManager::windowGeometry() const
{
    return settings.value("window/geometry").toByteArray();
}

void SettingsManager::setWindowGeometry(const QByteArray &geometry)
{
    settings.setValue("window/geometry", geometry);
}

QByteArray SettingsManager::windowState() const
{
    return settings.value("window/state").toByteArray();
}

void SettingsManager::setWindowState(const QByteArray &state)
{
    settings.setValue("window/state", state);
}

QStringList SettingsManager::recentFiles() const
{
    return settings.value("files/recent", QStringList()).toStringList();
}

void SettingsManager::addRecentFile(const QString &file)
{
    QStringList recent = recentFiles();
    recent.removeAll(file);
    recent.prepend(file);

    // Keep only last 10 files
    while (recent.size() > 10) {
        recent.removeLast();
    }

    settings.setValue("files/recent", recent);
}

void SettingsManager::clearRecentFiles()
{
    settings.remove("files/recent");
}

QString SettingsManager::paperSize() const
{
    return settings.value("printer/paperSize", "A4").toString();
}

void SettingsManager::setPaperSize(const QString &size)
{
    settings.setValue("printer/paperSize", size);
}

QPageSize SettingsManager::getPageSize() const
{
    QString sizeName = paperSize();

    // Map string names to QPageSize::PageSizeId
    if (sizeName == "A4") return QPageSize(QPageSize::A4);
    else if (sizeName == "A3") return QPageSize(QPageSize::A3);
    else if (sizeName == "Letter") return QPageSize(QPageSize::Letter);
    else if (sizeName == "Legal") return QPageSize(QPageSize::Legal);
    else if (sizeName == "A5") return QPageSize(QPageSize::A5);

    // Default to A4
    return QPageSize(QPageSize::A4);
}

int SettingsManager::copies() const
{
    return settings.value("printer/copies", 1).toInt();
}

void SettingsManager::setCopies(int copies)
{
    if (copies > 0 && copies <= 99) {
        settings.setValue("printer/copies", copies);
    }
}

QString SettingsManager::orientation() const
{
    return settings.value("printer/orientation", "Portrait").toString();
}

void SettingsManager::setOrientation(const QString &orientation)
{
    settings.setValue("printer/orientation", orientation);
}

bool SettingsManager::showPreview() const
{
    return settings.value("options/showPreview", false).toBool();
}

void SettingsManager::setShowPreview(bool show)
{
    settings.setValue("options/showPreview", show);
}

int SettingsManager::totalFilesPrinted() const
{
    return settings.value("statistics/totalFiles", 0).toInt();
}

void SettingsManager::incrementTotalFilesPrinted(int count)
{
    int current = totalFilesPrinted();
    settings.setValue("statistics/totalFiles", current + count);
}

int SettingsManager::totalPagesPrinted() const
{
    return settings.value("statistics/totalPages", 0).toInt();
}

void SettingsManager::incrementTotalPagesPrinted(int pages)
{
    int current = totalPagesPrinted();
    settings.setValue("statistics/totalPages", current + pages);
}

bool SettingsManager::contextMenuInstalled() const
{
    return settings.value("integration/contextMenuInstalled", false).toBool();
}

void SettingsManager::setContextMenuInstalled(bool installed)
{
    settings.setValue("integration/contextMenuInstalled", installed);
}

void SettingsManager::resetStatistics()
{
    settings.remove("statistics");
}
