#include "mainwindow.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QLocale>
#include <QTranslator>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    // Set application metadata
    a.setApplicationDisplayName("PrintMašina");
    a.setApplicationName("PrintMašina");
    a.setApplicationVersion("1.0.0");

    // Set Slovenian locale
    QLocale local("sl_SI");
    QLocale::setDefault(local);

    // Parse command line arguments
    QCommandLineParser parser;
    parser.setApplicationDescription("PrintMašina - Batch PDF printer");
    parser.addHelpOption();
    parser.addVersionOption();
    parser.addPositionalArgument("files", "PDF datoteke za tisanje", "[datoteke...]");
    parser.process(a);

    // Get files from command line
    QStringList files = parser.positionalArguments();

    QTranslator translator;
    const QStringList uiLanguages = QLocale::system().uiLanguages();
    for (const QString &locale : uiLanguages) {
        const QString baseName = "PrintMasina_" + QLocale(locale).name();
        if (translator.load(":/i18n/" + baseName)) {
            a.installTranslator(&translator);
            break;
        }
    }

    MainWindow w(nullptr, files);
    w.show();

    return a.exec();
}
