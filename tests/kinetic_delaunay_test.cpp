// Headless check of the kinetic Delaunay triangulation.
//
// Usage: kinetic_delaunay_test [--end-time T] [seed...]   (default: seeds 0 to 5, T = 2500)
//
// For several scenes it computes every event up to endTime and, for each state, verifies at the
// middle of the time interval in which the state is shown that the triangulation is consistent and
// that every triangle satisfies the empty-circle property. Predicates are evaluated in long double
// on the exact current positions, independently of the polynomial machinery under test.

#include "delaunay_build.h"
#include "scene.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace {

using Real = long double;

// Events are computed up to this time unless --end-time is given.
double endTime = 2500.0;
constexpr int kMaxEvents = 100000;
constexpr int kMaxReportedViolations = 10;
// A predicate value counts as having the wrong sign only beyond this fraction of the magnitude of
// its terms, far above the rounding error of the long double evaluation.
constexpr Real kRelativeTolerance = 1e-9L;

struct RealPoint
{
    Real x;
    Real y;
};

RealPoint position(const Point &p, double t)
{
    return {Real(p.start.x()) + Real(p.speed.x()) * Real(t),
            Real(p.start.y()) + Real(p.speed.y()) * Real(t)};
}

// Twice the signed area of abc: positive when c lies to the left of a->b (y axis pointing up).
Real orientation(RealPoint a, RealPoint b, RealPoint c, Real &magnitude)
{
    const Real bx = b.x - a.x, by = b.y - a.y;
    const Real cx = c.x - a.x, cy = c.y - a.y;
    magnitude = std::fabs(bx * cy) + std::fabs(by * cx);
    return bx * cy - by * cx;
}

// Positive when d lies inside the circle through a, b, c given in counter-clockwise order.
Real inCircle(RealPoint a, RealPoint b, RealPoint c, RealPoint d, Real &magnitude)
{
    const Real adx = a.x - d.x, ady = a.y - d.y;
    const Real bdx = b.x - d.x, bdy = b.y - d.y;
    const Real cdx = c.x - d.x, cdy = c.y - d.y;
    const Real alift = adx * adx + ady * ady;
    const Real blift = bdx * bdx + bdy * bdy;
    const Real clift = cdx * cdx + cdy * cdy;
    magnitude = alift * (std::fabs(bdx * cdy) + std::fabs(bdy * cdx))
                + blift * (std::fabs(cdx * ady) + std::fabs(cdy * adx))
                + clift * (std::fabs(adx * bdy) + std::fabs(ady * bdx));
    return alift * (bdx * cdy - bdy * cdx) + blift * (cdx * ady - cdy * adx)
           + clift * (adx * bdy - ady * bdx);
}

class Checker
{
public:
    Checker(unsigned seed, const std::vector<Point> &sites) : m_seed(seed), m_sites(sites) {}

    int violations() const { return m_violations; }

    // Checks the given state at time t. Neighbours of a site are stored clockwise (y axis up), so
    // site a, neighbour b and the following neighbour c form the clockwise triangle (a, b, c).
    void check(const KineticDelaunay &kinetic, int index, double t)
    {
        const Triangulation &tri = kinetic.state(index);
        const int infinity = static_cast<int>(m_sites.size());
        m_index = index;
        m_time = t;

        if (tri.size() != infinity + 1) {
            fail("triangulation has " + std::to_string(tri.size()) + " lists");
            return;
        }

        std::vector<RealPoint> at;
        at.reserve(m_sites.size());
        for (const Point &p : m_sites)
            at.push_back(position(p, t));

        for (int a = 0; a < infinity; ++a) {
            const NeighbourList &around = tri[a];
            if (around.size() < 2) {
                fail("site " + std::to_string(a) + " has fewer than two neighbours");
                continue;
            }
            for (int b : around.items()) {
                const int c = around.next(b);
                if (b < 0 || b > infinity || c < 0 || c > infinity) {
                    fail("site " + std::to_string(a) + " has an invalid neighbour");
                    continue;
                }
                if (b != infinity && !tri[b].contains(a))
                    fail("edge " + edge(a, b) + " is listed by " + std::to_string(a) + " only");
                if (b == infinity)
                    continue; // the hull edge (c, a) is checked from site c

                if (c == infinity) {
                    // Hull edge a->b; the point at infinity lies to its right, every site to its
                    // left.
                    for (int p = 0; p < infinity; ++p) {
                        if (p == a || p == b)
                            continue;
                        Real magnitude = 0;
                        const Real side = orientation(at[a], at[b], at[p], magnitude);
                        if (side < -kRelativeTolerance * magnitude)
                            fail("site " + std::to_string(p) + " lies outside hull edge "
                                 + edge(a, b));
                    }
                    continue;
                }

                if (tri[b].contains(c) && tri[b].next(c) != a)
                    fail("triangle " + triangle(a, b, c) + " is not consistent around site "
                         + std::to_string(b));

                Real magnitude = 0;
                const Real area = orientation(at[a], at[b], at[c], magnitude);
                if (!(area < -kRelativeTolerance * magnitude)) {
                    fail("triangle " + triangle(a, b, c) + " is inverted or degenerate");
                    continue;
                }
                for (int p = 0; p < infinity; ++p) {
                    if (p == a || p == b || p == c)
                        continue;
                    // (a, c, b) is counter-clockwise.
                    const Real inside = inCircle(at[a], at[c], at[b], at[p], magnitude);
                    if (inside > kRelativeTolerance * magnitude)
                        fail("site " + std::to_string(p) + " lies inside the circumcircle of "
                             + triangle(a, b, c) + " (relative violation "
                             + std::to_string(static_cast<double>(inside / magnitude)) + ")");
                }
            }
        }
    }

    void fail(const std::string &message)
    {
        if (++m_violations <= kMaxReportedViolations)
            std::printf("  FAIL seed %u, state %d, t = %.6f: %s\n", m_seed, m_index, m_time,
                        message.c_str());
    }

private:
    static std::string edge(int a, int b) { return std::to_string(a) + "-" + std::to_string(b); }
    static std::string triangle(int a, int b, int c)
    {
        return "(" + std::to_string(a) + ", " + std::to_string(b) + ", " + std::to_string(c) + ")";
    }

    unsigned m_seed;
    const std::vector<Point> &m_sites;
    int m_violations = 0;
    int m_index = 0;
    double m_time = 0;
};

bool runScene(unsigned seed)
{
    const std::vector<Point> sites = scene::randomSites(seed);
    KineticDelaunay kinetic;
    kinetic.reset(sites);
    Checker checker(seed, sites);

    int index = 0;
    for (;;) {
        const double from = kinetic.stateTime(index);
        bool hasNext = index + 1 < kinetic.stateCount();
        if (!hasNext && from <= endTime && index < kMaxEvents)
            hasNext = kinetic.advance();
        const double to = hasNext ? kinetic.stateTime(index + 1) : std::max(from, endTime) + 1.0;
        if (to < from) {
            checker.fail("event times go backwards: " + std::to_string(to) + " after "
                         + std::to_string(from));
            break;
        }
        checker.check(kinetic, index, (from + to) / 2);
        if (!hasNext || to > endTime)
            break;
        ++index;
    }

    if (kinetic.hasError())
        checker.fail("the triangulation became inconsistent");

    const int events = kinetic.stateCount() - 1;
    std::printf("seed %u: %d events up to t = %.3f, %d violations\n", seed, events,
                kinetic.stateTime(events), checker.violations());
    if (index >= kMaxEvents)
        std::printf("  FAIL seed %u: more than %d events\n", seed, kMaxEvents);
    return checker.violations() == 0 && index < kMaxEvents;
}

} // namespace

int main(int argc, char *argv[])
{
    std::setvbuf(stdout, nullptr, _IONBF, 0); // keep the log if an assertion aborts the run
    std::vector<unsigned> seeds;
    for (int i = 1; i < argc; ++i) {
        const std::string argument = argv[i];
        if (argument == "--end-time" && i + 1 < argc)
            endTime = std::strtod(argv[++i], nullptr);
        else
            seeds.push_back(static_cast<unsigned>(std::strtoul(argv[i], nullptr, 10)));
    }
    if (seeds.empty())
        seeds = {0, 1, 2, 3, 4, 5};

    bool ok = true;
    for (unsigned seed : seeds)
        ok = runScene(seed) && ok;
    std::printf(ok ? "PASS\n" : "FAILED\n");
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
