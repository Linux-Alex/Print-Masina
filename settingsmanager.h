#ifndef SETTINGSMANAGER_H
#define SETTINGSMANAGER_H

#include <QPageSize>
#include <QSettings>
#include <QString>
#include <QStringList>

class SettingsManager
{
public:
    static SettingsManager& instance();

    QString displayLanguage() const;
    void setDisplayLanguage(const QString &language);

    // Printer settings
    QString lastUsedPrinter() const;
    void setLastUsedPrinter(const QString &printer);

    bool colorMode() const;
    void setColorMode(bool color);

    bool duplexMode() const;
    void setDuplexMode(bool duplex);

    // Window geometry
    QByteArray windowGeometry() const;
    void setWindowGeometry(const QByteArray &geometry);

    QByteArray windowState() const;
    void setWindowState(const QByteArray &state);

    // Recent files
    QStringList recentFiles() const;
    void addRecentFile(const QString &file);
    void clearRecentFiles();

    // Advanced settings
    QString paperSize() const;
    QPageSize getPageSize() const;
    void setPaperSize(const QString &size);

    int copies() const;
    void setCopies(int copies);

    QString orientation() const;
    void setOrientation(const QString &orientation);

    bool showPreview() const;
    void setShowPreview(bool show);

    // Statistics
    int totalFilesPrinted() const;
    void incrementTotalFilesPrinted(int count = 1);

    int totalPagesPrinted() const;
    void incrementTotalPagesPrinted(int pages = 1);

    // Context menu settings
    bool contextMenuInstalled() const;
    void setContextMenuInstalled(bool installed);

    void resetStatistics();
private:
    SettingsManager();
    SettingsManager(const SettingsManager&) = delete;
    SettingsManager& operator=(const SettingsManager&) = delete;

    QSettings settings;
};


#endif // SETTINGSMANAGER_H
