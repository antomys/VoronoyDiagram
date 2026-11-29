#include "scene.h"
#include "window.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("VoronoyDiagram"));
    QApplication::setApplicationVersion(QStringLiteral(VORONOY_VERSION));

    Window window(scene::randomSites(0));
    window.show();

    return app.exec();
}
