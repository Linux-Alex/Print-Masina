#include "mainwindow.h"

#include "singleinstance.h"
#include <QApplication>
#include <QCommandLineParser>
#include <QLocale>
#include <QTranslator>
#include <QMessageBox>
#include <QDebug>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    // Set application metadata
    a.setApplicationDisplayName("Print Mašina");
    a.setApplicationName("PrintMašina");
    a.setApplicationVersion("1.0.0");
    a.setWindowIcon(QIcon(":/icons/app.ico"));

    // Parse command line arguments BEFORE checking single instance
    QCommandLineParser parser;
    parser.setApplicationDescription("PrintMašina - Batch PDF printer");
    parser.addHelpOption();
    parser.addVersionOption();
    parser.addPositionalArgument("files", "PDF datoteke za tisanje", "[datoteke...]");
    parser.process(a);

    // Get files from command line
    QStringList files = parser.positionalArguments();

    qDebug() << "Command line files:" << files;

    // Check for single instance
    SingleInstance instance("PrintMašina_Instance");

    if (instance.isAnotherRunning()) {
        // Another instance is already running
        qDebug() << "Another instance is running, sending files to it";

        if (!files.isEmpty()) {
            // Send files to existing instance
            instance.sendArguments(files);
        }

        // Show notification
        // QMessageBox::information(nullptr, "PrintMašina",
        //                          "PrintMašina je že zagnana.\n"
        //                          "Datoteke so dodane v obstoječo instanco.");
        return 0;
    }

    // This is the first instance
    if (!instance.tryToRun()) {
        QMessageBox::critical(nullptr, "PrintMašina",
                              "Napaka pri zagonu aplikacije.");
        return 1;
    }

    // Set Slovenian locale
    QLocale local("sl_SI");
    QLocale::setDefault(local);

    QTranslator translator;
    const QStringList uiLanguages = QLocale::system().uiLanguages();
    for (const QString &locale : uiLanguages) {
        const QString baseName = "PrintMasina_" + QLocale(locale).name();
        if (translator.load(":/i18n/" + baseName)) {
            a.installTranslator(&translator);
            break;
        }
    }

    // Create main window
    MainWindow w;

    // Connect to receive files from other instances
    QObject::connect(&instance, &SingleInstance::newInstanceStarted,
                     &w, [&w](const QStringList &newFiles) {
                         qDebug() << "MainWindow received files from another instance:" << newFiles;
                         w.addFilesToList(newFiles);

                         // Optional: Bring window to front
                         w.show();
                         w.raise();
                         w.activateWindow();
                     });

    // Add initial files from command line
    if (!files.isEmpty()) {
        w.addFilesToList(files);
    }

    w.show();

    return a.exec();
}
