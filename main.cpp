#include "cli.h"
#include "instanceslot.h"
#include "scene.h"
#include "window.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QMessageBox>

#include <cstdio>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("VoronoyDiagram"));
    QApplication::setApplicationVersion(QStringLiteral(VORONOY_VERSION));

    // Shows --help and --version, and reports unknown options, then exits.
    QCommandLineParser parser;
    cli::setup(parser);
    parser.process(app);

    cli::Options options;
    QString error;
    if (!cli::readOptions(parser, &options, &error)) {
        std::fprintf(stderr, "%s\n", qPrintable(error));
#ifdef Q_OS_WIN
        // A Windows GUI application has no console to show the message on.
        QMessageBox::critical(nullptr, QApplication::applicationName(), error);
#endif
        return 2;
    }

    // Each running instance (a separate process) takes the next free slot, which sets the cascade
    // offset of its window and the number in its title. Declared before the window so it is released
    // after the window is destroyed.
    const InstanceSlot slot;
    Window window(scene::randomSites(options.seed), options.seed, slot.index() + 1);
    window.show();

    return app.exec();
}
