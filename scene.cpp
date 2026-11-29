#include "scene.h"

#include <cmath>
#include <cstddef>
#include <set>
#include <utility>

namespace scene {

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

} // namespace

std::vector<Point> randomSites(std::uint32_t seed, int count, int width, int height)
{
    LegacyRandom random(seed);
    std::vector<Point> sites;
    sites.reserve(static_cast<std::size_t>(count));
    std::set<std::pair<int, int>> taken;
    for (int i = 0; i < count; ++i) {
        int x = 0, y = 0;
        // A position that is already taken is drawn again, so no two sites start at the same
        // point. Scenes without such a collision, including seed 0, are unchanged.
        do {
            x = random.next() % (width - 40) + 20;
            y = random.next() % (height - 40) + 20;
        } while (!taken.emplace(x, y).second);
        // The direction is an integer taken as radians, exactly as in the original program.
        const double direction = random.next() % 360;
        sites.push_back(Point{QPointF(x, y), QPointF(std::sin(direction), std::cos(direction))});
    }
    return sites;
}

} // namespace scene
