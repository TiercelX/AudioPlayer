#include "automationoptions.h"
#include "mainwindow.h"

#include <QApplication>
#include <QCommandLineParser>

#ifdef AUDIOPLAYER_TERMINAL_UI
#include <cstring>

int runTerminalPlayer(int argc, char *argv[]);
#endif

int main(int argc, char *argv[])
{
#ifdef AUDIOPLAYER_TERMINAL_UI
    if (argc > 1 && std::strcmp(argv[1], "--cli") == 0) {
        return runTerminalPlayer(argc, argv);
    }
#endif
    QApplication a(argc, argv);

    QCoreApplication::setApplicationName(QStringLiteral("AudioPlayer"));
    QCoreApplication::setApplicationVersion(QStringLiteral("1.0"));

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("Audio player"));
    parser.addHelpOption();
    parser.addVersionOption();

    registerAutomationOptions(parser);
    parser.addPositionalArgument(QStringLiteral("source"), QStringLiteral("Optional audio file to load on startup."));
    parser.process(a);

#if defined(Q_OS_WINDOWS) || defined(Q_OS_LINUX)
    if (const auto inventoryExit = exportOutputDevicesIfRequested(parser)) {
        return *inventoryExit;
    }
#endif
    if (const auto probeExit = runAsioProbeIfRequested(parser)) {
        return *probeExit;
    }

    MainWindow w;
    w.show();

    setupAutomationFromCli(parser, w);

    return QCoreApplication::exec();
}
