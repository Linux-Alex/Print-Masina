#include "mainwindow.h"
#include "singleinstance.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QFileInfo>
#include <QLibraryInfo>
#include <QLocale>
#include <QMessageBox>
#include <QTimer>
#include <QTranslator>

#ifdef Q_OS_WIN
#include "windowsshell.h"
#endif

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationDisplayName("PrintMašina");
    app.setApplicationName("PrintMašina");
    app.setApplicationVersion(PRINTMASINA_VERSION);
    app.setWindowIcon(QIcon(":/icons/app.ico"));

    QStringList arguments = app.arguments();
    bool embedding = false;
#ifdef Q_OS_WIN
    if (arguments.size() == 2 &&
        (arguments.at(1).compare("-Embedding", Qt::CaseInsensitive) == 0 ||
         arguments.at(1).compare("/Embedding", Qt::CaseInsensitive) == 0)) {
        embedding = true;
        arguments.removeLast();
    }
#endif

    QCommandLineParser parser;
    parser.setApplicationDescription("PrintMašina — batch PDF printing");
    parser.addHelpOption();
    parser.addVersionOption();
    const QCommandLineOption language("language", "Set the display language (en, sl, de).", "code");
    parser.addOption(language);
    parser.addPositionalArgument("files", "PDF files to add to the queue.", "[files…]");
    parser.process(arguments);

    const QString localeName = parser.isSet(language) ? parser.value(language) : QLocale::system().name();
    const QLocale locale(localeName);
    const QString code = locale.name().section('_', 0, 0);
    QTranslator uiTranslation;
    QTranslator qtTranslation;
    if (uiTranslation.load(":/i18n/PrintMasina_" + code + ".qm")) {
        app.installTranslator(&uiTranslation);
        const QString qtCatalog = (code == "sl" ? "qt_" : "qtbase_") + code;
        if (qtTranslation.load(qtCatalog, QLibraryInfo::path(QLibraryInfo::TranslationsPath))
            || qtTranslation.load(qtCatalog, QApplication::applicationDirPath() + "/translations")) {
            app.installTranslator(&qtTranslation);
        }
    }

    QStringList files;
    for (const QString &file : parser.positionalArguments()) {
        files.append(QFileInfo(file).absoluteFilePath());
    }

    SingleInstance instance;
    if (!instance.tryToRun()) {
        if (embedding || instance.sendArguments(files)) {
            return 0;
        }
        QMessageBox::critical(nullptr, "PrintMašina",
            QApplication::translate("Application", "Could not reach the running instance of PrintMašina."));
        return 1;
    }

    MainWindow window(nullptr, files);
    const auto queueFiles = [&window](const QStringList &paths) {
        window.addFilesToList(paths);
        window.showNormal();
        window.raise();
        window.activateWindow();
    };
    QObject::connect(&instance, &SingleInstance::newInstanceStarted, &window, queueFiles);

#ifdef Q_OS_WIN
    WindowsShell shell;
    QObject::connect(&shell, &WindowsShell::filesSelected, &window, queueFiles);
    if (embedding && !shell.isAvailable()) {
        return 1;
    }
#endif
    if (embedding) {
        QTimer::singleShot(20000, &window, [&window]() {
            if (!window.isVisible()) {
                QApplication::quit();
            }
        });
    } else {
        window.show();
    }

    return app.exec();
}
