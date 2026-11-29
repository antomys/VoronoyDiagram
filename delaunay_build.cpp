#include "delaunay_build.h"

#include "geometry.h"

#include <QTextStream>
#include <QtDebug>

#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>
#include <string>
#include <utility>

namespace {

// Voronoi rays that go to infinity are drawn as segments this many half-edge lengths long.
constexpr double kFarAway = 1000.0;

QPointF rotated(QPointF v)
{
    return {v.y(), -v.x()};
}

// Key of the set {a, b, c, d}: the four indices in ascending order, 16 bits each.
quint64 quadrilateralKey(int a, int b, int c, int d)
{
    std::array<int, 4> sites{a, b, c, d};
    std::sort(sites.begin(), sites.end());
    quint64 key = 0;
    for (int site : sites)
        key = (key << 16) | quint64(quint16(site));
    return key;
}

int siteOfKey(quint64 key, int slot)
{
    return static_cast<int>((key >> (16 * (3 - slot))) & 0xffffu);
}

} // namespace

void KineticDelaunay::reset(std::vector<Point> sites)
{
    // Cache keys hold every index, including the point at infinity (index sites.size()), in
    // 16 bits.
    if (sites.size() > kMaxSites)
        throw std::length_error("KineticDelaunay supports at most " + std::to_string(kMaxSites)
                                + " sites, got " + std::to_string(sites.size()));
    m_points = std::move(sites);
    m_states.clear();
    m_times.clear();
    m_flips.clear();
    m_failureTimes.clear();
    m_lastFlipTime.clear();
    m_failed = false;

    const int infinity = static_cast<int>(m_points.size());
    Triangulation initial(infinity + 1);
    for (int i = 0; i < infinity; ++i)
        initial[i] = initialNeighbours(i, infinity);

    Point pointAtInfinity;
    pointAtInfinity.atInfinity = true;
    m_points.push_back(pointAtInfinity);

    m_states.push_back(std::move(initial));
    m_times.push_back(0.0);
}

NeighbourList KineticDelaunay::initialNeighbours(int site, int infinity) const
{
    const QPointF centre = m_points[static_cast<std::size_t>(site)].start;

    std::vector<QPointF> others;
    std::vector<int> indices;
    std::vector<QLineF> bisectors;
    for (int j = 0; j < infinity; ++j) {
        if (j == site)
            continue;
        const QPointF other = m_points[static_cast<std::size_t>(j)].start;
        others.push_back(other);
        indices.push_back(j);
        bisectors.push_back(geometry::perpendicularBisector(centre, other));
    }

    // Two sites border this Voronoi cell when the centre of their circle with this site is a vertex
    // of the cell, i.e. lies on this site's side of every bisector.
    std::vector<bool> isNeighbour(others.size(), false);
    for (std::size_t g = 0; g < others.size(); ++g) {
        for (std::size_t k = g + 1; k < others.size(); ++k) {
            if (isNeighbour[g] && isNeighbour[k])
                continue;
            const auto vertex = geometry::circumcenter(centre, others[g], others[k]);
            if (!vertex)
                continue;
            const bool insideCell = std::all_of(bisectors.begin(), bisectors.end(),
                                                [&](const QLineF &bisector) {
                                                    return geometry::isSameSide(centre, *vertex,
                                                                                bisector);
                                                });
            if (insideCell)
                isNeighbour[g] = isNeighbour[k] = true;
        }
    }

    // Cyclic order around the site; the flip logic relies on this orientation.
    std::vector<std::pair<double, int>> byAngle;
    for (std::size_t g = 0; g < others.size(); ++g) {
        if (!isNeighbour[g])
            continue;
        const QPointF d = others[g] - centre;
        byAngle.emplace_back(std::atan2(d.x(), d.y()), indices[g]);
    }
    std::sort(byAngle.begin(), byAngle.end());

    NeighbourList neighbours;
    for (const auto &entry : byAngle)
        neighbours.append(entry.second);

    // A convex-hull site has an angular gap wider than 180 degrees between two consecutive
    // neighbours; the point at infinity fills that gap.
    const std::size_t count = byAngle.size();
    for (std::size_t k = 0; k < count; ++k) {
        const int current = byAngle[k].second;
        const int next = byAngle[(k + 1) % count].second;
        const QPointF v1 = m_points[static_cast<std::size_t>(current)].start - centre;
        const QPointF v2 = centre - m_points[static_cast<std::size_t>(next)].start;
        if (v1.x() * v2.y() - v1.y() * v2.x() < 0)
            neighbours.insertAfter(infinity, current);
    }
    return neighbours;
}

std::optional<double> KineticDelaunay::nextFailure(int a, int b, int c, int d, double now) const
{
    // The failure times of a certificate depend only on its set of four points (see
    // geometry::certificateFailureTimes), so they are computed once per set, with the points in a
    // canonical order. Both diagonals of a quadrilateral therefore see bit-identical times.
    const quint64 key = quadrilateralKey(a, b, c, d);
    auto it = m_failureTimes.find(key);
    if (it == m_failureTimes.end()) {
        const auto point = [this, key](int slot) -> const Point & {
            return m_points[static_cast<std::size_t>(siteOfKey(key, slot))];
        };
        it = m_failureTimes
                 .emplace(key, geometry::certificateFailureTimes(point(0), point(1), point(2),
                                                                 point(3)))
                 .first;
    }

    // Flipping a quadrilateral consumes its root at the flip time; the new diagonal must not flip
    // back at that same root. Only this quadrilateral's consumed roots are skipped: other
    // certificates may fail at any time from now on, however close to the last event.
    const auto flipped = m_lastFlipTime.find(key);
    const std::vector<double> &times = it->second;
    const auto found = std::find_if(times.begin(), times.end(), [&](double t) {
        return t >= now && (flipped == m_lastFlipTime.end() || t > flipped->second);
    });
    if (found == times.end())
        return std::nullopt;
    return *found;
}

bool KineticDelaunay::advance()
{
    if (m_states.empty() || m_failed)
        return false;

    const Triangulation &current = m_states.back();
    const double now = m_times.back();

    std::optional<double> best;
    int na = -1, nb = -1, nc = -1, nd = -1;
    for (int a = 0; a < current.size(); ++a) {
        const NeighbourList &around = current[a];
        if (around.size() <= 1)
            continue;
        for (int b : around.items()) {
            const int c = around.previous(b);
            const int d = around.next(b);
            if (c == d)
                continue; // no quadrilateral, nothing to flip
            const std::optional<double> t = nextFailure(a, b, c, d, now);
            if (t && (!best || *t < *best)) {
                best = t;
                na = a;
                nb = b;
                nc = c;
                nd = d;
            }
        }
    }
    if (!best)
        return false;

    // Flip edge (a, b) into edge (c, d). Copying the snapshot is cheap: unchanged neighbour lists
    // stay implicitly shared with the previous state.
    Triangulation next = current;
    const auto atInfinity = [this](int i) { return m_points[static_cast<std::size_t>(i)].atInfinity; };
    bool consistent = true;
    if (!atInfinity(nc))
        consistent = next[nc].insertBefore(nd, na) && consistent;
    if (!atInfinity(nd))
        consistent = next[nd].insertAfter(nc, na) && consistent;
    consistent = next[na].remove(nb) && consistent;
    if (!atInfinity(nb))
        consistent = next[nb].remove(na) && consistent;
    if (!consistent) {
        // Never store a corrupted state; stop computing events instead.
        qWarning("KineticDelaunay: inconsistent neighbour lists while flipping edge %d-%d at t = %g",
                 na, nb, *best);
        m_failed = true;
        return false;
    }

    const quint64 key = quadrilateralKey(na, nb, nc, nd);
    Flip flip{key, false, 0.0};
    const auto previous = m_lastFlipTime.find(key);
    if (previous != m_lastFlipTime.end()) {
        flip.hadPreviousFlip = true;
        flip.previousFlipTime = previous->second;
    }
    m_lastFlipTime[key] = *best;
    m_flips.push_back(flip);

    m_states.push_back(std::move(next));
    m_times.push_back(*best);
    return true;
}

bool KineticDelaunay::undo()
{
    if (m_states.size() <= 1)
        return false;
    const Flip &flip = m_flips.back();
    if (flip.hadPreviousFlip)
        m_lastFlipTime[flip.quadrilateral] = flip.previousFlipTime;
    else
        m_lastFlipTime.erase(flip.quadrilateral);
    m_flips.pop_back();
    m_states.pop_back();
    m_times.pop_back();
    m_failed = false;
    return true;
}

int KineticDelaunay::stateIndexAt(double t) const
{
    const auto it = std::lower_bound(m_times.begin(), m_times.end(), t);
    return std::max(0, static_cast<int>(it - m_times.begin()) - 1);
}

QVector<QPointF> KineticDelaunay::sitePositions(double t) const
{
    QVector<QPointF> positions;
    positions.reserve(static_cast<int>(m_points.size()));
    for (const Point &p : m_points) {
        if (!p.atInfinity)
            positions.append(p.at(t));
    }
    return positions;
}

bool KineticDelaunay::ownsEdge(const Triangulation &triangulation, int site, int neighbour) const
{
    // Each edge is listed by both endpoints; draw it once, from the endpoint with the lower index
    // (or from whichever endpoint lists it if the lists disagree).
    if (m_points[static_cast<std::size_t>(neighbour)].atInfinity)
        return false;
    return site < neighbour || !triangulation[neighbour].contains(site);
}

QVector<QLineF> KineticDelaunay::delaunayEdges(const Triangulation &triangulation, double t) const
{
    QVector<QLineF> edges;
    for (int p = 0; p < triangulation.size(); ++p) {
        if (m_points[static_cast<std::size_t>(p)].atInfinity)
            continue;
        const QPointF from = m_points[static_cast<std::size_t>(p)].at(t);
        for (int q : triangulation[p].items()) {
            if (ownsEdge(triangulation, p, q))
                edges.append(QLineF(from, m_points[static_cast<std::size_t>(q)].at(t)));
        }
    }
    return edges;
}

std::optional<QPointF> KineticDelaunay::voronoiVertex(int site, int first, int second, double t) const
{
    const Point &s = m_points[static_cast<std::size_t>(site)];
    const Point &a = m_points[static_cast<std::size_t>(first)];
    const Point &b = m_points[static_cast<std::size_t>(second)];
    const QPointF centre = s.at(t);

    if (a.atInfinity) {
        const QPointF q = b.at(t);
        const QPointF middle = (centre + q) / 2.0;
        return middle - kFarAway * rotated(q - middle);
    }
    if (b.atInfinity) {
        const QPointF q = a.at(t);
        const QPointF middle = (centre + q) / 2.0;
        return middle + kFarAway * rotated(q - middle);
    }
    return geometry::circumcenter(centre, a.at(t), b.at(t));
}

QVector<QLineF> KineticDelaunay::voronoiEdges(const Triangulation &triangulation, double t) const
{
    // The Voronoi edge dual to Delaunay edge (p, q) joins the circumcentres of the two triangles
    // on either side of it: (p, previous(q), q) and (p, q, next(q)).
    QVector<QLineF> edges;
    for (int p = 0; p < triangulation.size(); ++p) {
        const NeighbourList &around = triangulation[p];
        if (m_points[static_cast<std::size_t>(p)].atInfinity || around.size() < 2)
            continue;
        for (int q : around.items()) {
            if (!ownsEdge(triangulation, p, q))
                continue;
            const auto from = voronoiVertex(p, around.previous(q), q, t);
            const auto to = voronoiVertex(p, q, around.next(q), t);
            if (from && to)
                edges.append(QLineF(*from, *to));
        }
    }
    return edges;
}

QString KineticDelaunay::describe(double t) const
{
    QString text;
    if (m_states.empty())
        return text;

    const int index = stateIndexAt(t);
    const Triangulation &current = state(index);
    QTextStream out(&text);
    out << "State " << index << " of " << stateCount() - 1 << ", valid from t = " << stateTime(index)
        << "; showing t = " << t << "\n";
    for (int i = 0; i < current.size(); ++i) {
        const Point &p = m_points[static_cast<std::size_t>(i)];
        if (p.atInfinity) {
            out << "Site " << i << " is the point at infinity\n";
            continue;
        }
        const QPointF position = p.at(t);
        out << "Site " << i << " at (" << position.x() << ", " << position.y() << "), neighbours:";
        for (int neighbour : current[i].items())
            out << ' ' << neighbour;
        out << "\n";
    }
    return text;
}
