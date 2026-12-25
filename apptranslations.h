#ifndef APPTRANSLATIONS_H
#define APPTRANSLATIONS_H

#include <QMap>
#include <QStringList>
#include <QTranslator>

class AppTranslations
{
public:
    AppTranslations();

    QStringList availableLanguages() const;
    QString language() const;
    void setLanguage(const QString &requested);

private:
    QMap<QString, QString> catalogs;
    QString currentLanguage;
    QTranslator uiTranslation;
    QTranslator qtTranslation;
};

#endif
