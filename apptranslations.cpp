#include "apptranslations.h"

#include <QCoreApplication>
#include <QDir>
#include <QLibraryInfo>
#include <QLocale>

namespace
{
const QString catalogPrefix = QStringLiteral("PrintMasina_");
const QString catalogSuffix = QStringLiteral(".qm");

QString normalizedCode(QString code)
{
    return code.trimmed().replace('-', '_').toLower();
}

QStringList languagePreferences(const QString &requested)
{
    const QLocale locale = requested.isEmpty() ? QLocale::system() : QLocale(requested);
    QStringList preferences = locale.uiLanguages();
    if (!requested.isEmpty()) {
        preferences.prepend(requested);
    }

    for (QString &code : preferences) {
        code = normalizedCode(code);
    }

    // Older Qt versions omit some parent languages from uiLanguages().
    QStringList candidates = preferences;
    for (QString code : preferences) {
        int separator = code.lastIndexOf('_');
        while (separator > 0) {
            code.truncate(separator);
            candidates.append(code);
            separator = code.lastIndexOf('_');
        }
    }
    candidates.removeDuplicates();
    return candidates;
}
}

AppTranslations::AppTranslations()
{
    const QDir directory(":/i18n");
    const auto files = directory.entryList({catalogPrefix + "*" + catalogSuffix}, QDir::Files);
    for (const QString &file : files) {
        const auto length = file.size() - catalogPrefix.size() - catalogSuffix.size();
        const QString code = normalizedCode(file.mid(catalogPrefix.size(), length));
        if (!code.isEmpty()) {
            catalogs.insert(code, directory.filePath(file));
        }
    }
}

QStringList AppTranslations::availableLanguages() const
{
    QStringList languages = catalogs.keys();
    languages.removeAll("en");
    languages.prepend("en");
    return languages;
}

QString AppTranslations::language() const
{
    return currentLanguage;
}

void AppTranslations::setLanguage(const QString &requested)
{
    QCoreApplication::removeTranslator(&uiTranslation);
    QCoreApplication::removeTranslator(&qtTranslation);

    QString selected = "en";
    bool loaded = false;
    for (const QString &code : languagePreferences(requested)) {
        const auto catalog = catalogs.constFind(code);
        if (catalog != catalogs.constEnd() && uiTranslation.load(catalog.value())) {
            selected = code;
            loaded = true;
            break;
        }
        if (code == "en") {
            break;
        }
    }

    currentLanguage = requested.isEmpty() ? QString() : selected;
    if (!loaded) {
        return;
    }

    const QLocale locale(selected);
    const QStringList directories = {QLibraryInfo::path(QLibraryInfo::TranslationsPath),
                                     QCoreApplication::applicationDirPath() + "/translations"};
    for (const QString &directory : directories) {
        if (qtTranslation.load(locale, "qtbase", "_", directory)
            || qtTranslation.load(locale, "qt", "_", directory)) {
            QCoreApplication::installTranslator(&qtTranslation);
            break;
        }
    }
    QCoreApplication::installTranslator(&uiTranslation);
}
