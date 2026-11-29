#include "window.h"

#include <QApplication>

#include <cmath>
#include <cstdint>
#include <vector>

namespace {

// Same sequence as the MSVC/MinGW rand() the original program was seeded with (srand(0)), so every
// platform shows the scene the application has always shown on Windows.
class LegacyRandom
{
public:
    explicit LegacyRandom(std::uint32_t seed) : m_state(seed) {}

    int next()
    {
        m_state = m_state * 214013u + 2531011u;
        return static_cast<int>((m_state >> 16) & 0x7fffu);
    }

private:
    std::uint32_t m_state;
};

std::vector<Point> randomSites(int count, int width, int height)
{
    LegacyRandom random(0);
    std::vector<Point> sites;
    sites.reserve(static_cast<std::size_t>(count));
    for (int i = 0; i < count; ++i) {
        const int x = random.next() % (width - 40) + 20;
        const int y = random.next() % (height - 40) + 20;
        // The direction is an integer taken as radians, exactly as in the original program.
        const double direction = random.next() % 360;
        sites.push_back(Point{QPointF(x, y), QPointF(std::sin(direction), std::cos(direction))});
    }
    return sites;
}

} // namespace

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("VoronoyDiagram"));

    Window window(randomSites(32, 900, 600));
    window.show();

    return app.exec();
}
