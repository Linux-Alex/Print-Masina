#include "mainwindow.h"
#include "apptranslations.h"
#include "settingsmanager.h"
#include "singleinstance.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QFileInfo>
#include <QMessageBox>
#include <QTimer>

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
    const QCommandLineOption language("language", "Override the display language (for example de-AT).", "code");
    parser.addOption(language);
    parser.addPositionalArgument("files", "PDF files to add to the queue.", "[files…]");
    parser.process(arguments);

    AppTranslations translations;
    translations.setLanguage(parser.isSet(language) ? parser.value(language)
                                                    : SettingsManager::instance().displayLanguage());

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

    MainWindow window(translations, nullptr, files);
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
