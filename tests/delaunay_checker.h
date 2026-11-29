// Independent checks of a kinetic Delaunay triangulation, shared by the headless tests.
//
// Predicates are evaluated in long double on the exact current positions, independently of the
// polynomial machinery and of the exact predicates under test.

#ifndef DELAUNAY_CHECKER_H
#define DELAUNAY_CHECKER_H

#include "delaunay_build.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

namespace checker {

using Real = long double;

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

inline RealPoint position(const Point &p, double t)
{
    return {Real(p.start.x()) + Real(p.speed.x()) * Real(t),
            Real(p.start.y()) + Real(p.speed.y()) * Real(t)};
}

// Twice the signed area of abc: positive when c lies to the left of a->b (y axis pointing up).
inline Real orientation(RealPoint a, RealPoint b, RealPoint c, Real &magnitude)
{
    const Real bx = b.x - a.x, by = b.y - a.y;
    const Real cx = c.x - a.x, cy = c.y - a.y;
    magnitude = std::fabs(bx * cy) + std::fabs(by * cx);
    return bx * cy - by * cx;
}

// Positive when d lies inside the circle through a, b, c given in counter-clockwise order.
inline Real inCircle(RealPoint a, RealPoint b, RealPoint c, RealPoint d, Real &magnitude)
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
    Checker(std::string name, const std::vector<Point> &sites)
        : m_name(std::move(name)), m_sites(sites)
    {
    }

    int violations() const { return m_violations; }

    // Checks the given state at time t. Neighbours of a site are stored clockwise (y axis up), so
    // site a, neighbour b and the following neighbour c form the clockwise triangle (a, b, c).
    //
    // With allowFlat, triangles of zero area are accepted (but inverted ones are not). That is
    // needed exactly at a moment of degeneracy such as t = 0: three collinear start positions form
    // a flat triangle when the middle site moves into the hull, and sites that start at the same
    // position form flat triangles until they separate.
    void check(const KineticDelaunay &kinetic, int index, double t, bool allowFlat = false)
    {
        const Triangulation &tri = kinetic.state(index);
        const int infinity = static_cast<int>(m_sites.size());
        m_index = index;
        m_time = t;

        if (tri.size() != infinity + 1) {
            fail("triangulation has " + std::to_string(tri.size()) + " lists");
            return;
        }
        if (!tri[infinity].isEmpty())
            fail("the point at infinity has a neighbour list");

        std::vector<RealPoint> at;
        at.reserve(m_sites.size());
        for (const Point &p : m_sites)
            at.push_back(position(p, t));

        // Euler's formula for the triangulated sphere (the point at infinity closes the hull):
        // V - E + F = 2. The local checks alone would miss neighbour lists that wind around a
        // site twice.
        long long listedEdges = 0, hullSites = 0, finiteCorners = 0, infiniteCorners = 0;
        bool listsValid = true;

        for (int a = 0; a < infinity; ++a) {
            const NeighbourList &around = tri[a];
            listedEdges += around.size();
            hullSites += around.contains(infinity) ? 1 : 0;
            if (around.size() < 2) {
                fail("site " + std::to_string(a) + " has fewer than two neighbours");
                listsValid = false;
                continue;
            }
            for (int b : around.items()) {
                const int c = around.next(b);
                if (b < 0 || b > infinity || c < 0 || c > infinity || b == a) {
                    fail("site " + std::to_string(a) + " has an invalid neighbour");
                    listsValid = false;
                    continue;
                }
                if (b == infinity || c == infinity)
                    ++infiniteCorners;
                else
                    ++finiteCorners;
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
                    if (allowFlat && !(area > kRelativeTolerance * magnitude))
                        continue; // flat: its circumcircle is a line, nothing to check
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

        if (listsValid && infinity >= 3) {
            const long long vertices = infinity + 1;
            const long long edges = listedEdges + hullSites;
            if (edges % 2 != 0 || finiteCorners % 3 != 0 || infiniteCorners % 2 != 0) {
                fail("neighbour lists do not pair up into edges and triangles");
            } else {
                const long long faces = finiteCorners / 3 + infiniteCorners / 2;
                const long long euler = vertices - edges / 2 + faces;
                if (euler != 2)
                    fail("V - E + F = " + std::to_string(euler) + " instead of 2");
            }
        }
    }

    void fail(const std::string &message)
    {
        if (++m_violations <= kMaxReportedViolations)
            std::printf("  FAIL %s, state %d, t = %.6f: %s\n", m_name.c_str(), m_index, m_time,
                        message.c_str());
    }

private:
    static std::string edge(int a, int b) { return std::to_string(a) + "-" + std::to_string(b); }
    static std::string triangle(int a, int b, int c)
    {
        return "(" + std::to_string(a) + ", " + std::to_string(b) + ", " + std::to_string(c) + ")";
    }

    std::string m_name;
    const std::vector<Point> &m_sites;
    int m_violations = 0;
    int m_index = 0;
    double m_time = 0;
};

// Computes every event up to endTime and checks each state at the middle of the time interval in
// which it is shown. With checkStart, the initial state is also checked at exactly t = 0, where
// flat triangles are allowed.
inline bool runKinetic(const std::string &name, const std::vector<Point> &sites, double endTime,
                       bool checkStart, bool verbose = true)
{
    KineticDelaunay kinetic;
    kinetic.reset(sites);
    Checker checker(name, sites);

    if (checkStart)
        checker.check(kinetic, 0, 0.0, true);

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
    const bool ok = checker.violations() == 0 && index < kMaxEvents;
    if (verbose || !ok)
        std::printf("%s: %d events up to t = %.3f, %d violations\n", name.c_str(), events,
                    kinetic.stateTime(events), checker.violations());
    if (index >= kMaxEvents)
        std::printf("  FAIL %s: more than %d events\n", name.c_str(), kMaxEvents);
    return ok;
}

} // namespace checker

#endif // DELAUNAY_CHECKER_H
