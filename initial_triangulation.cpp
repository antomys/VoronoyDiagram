#include "initial_triangulation.h"

#include "predicates.h"

#include <QtGlobal>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <numeric>
#include <stdexcept>
#include <string>
#include <tuple>
#include <unordered_map>
#include <utility>

namespace {

// A counter-clockwise triangle. Infinite triangles have the point at infinity as their last vertex:
// (u, w, infinity) lies outside the hull edge u-w, every site lies on or to the right of u->w.
struct Triangle
{
    std::array<int, 3> v;
    bool alive;
};

class Builder
{
public:
    explicit Builder(const std::vector<Point> &sites)
        : m_sites(sites), m_infinity(static_cast<int>(sites.size()))
    {
    }

    Triangulation build();

private:
    const Point &site(int i) const { return m_sites[static_cast<std::size_t>(i)]; }

    static quint64 edgeKey(int from, int to)
    {
        return (quint64(quint32(from)) << 32) | quint64(quint32(to));
    }

    void addTriangle(int a, int b, int c);
    void removeTriangle(int t);
    bool inConflict(const Triangle &triangle, int p) const;
    void insert(int p);
    Triangulation chain() const;
    Triangulation neighbourLists() const;

    const std::vector<Point> &m_sites;
    const int m_infinity;
    std::vector<Triangle> m_triangles;
    // Directed edge (from, to) -> the live triangle that has it in counter-clockwise order.
    std::unordered_map<quint64, int> m_edges;
};

void Builder::addTriangle(int a, int b, int c)
{
    // Keep the point at infinity in the last slot; rotation preserves the orientation.
    if (a == m_infinity)
        std::tie(a, b, c) = std::make_tuple(b, c, a);
    else if (b == m_infinity)
        std::tie(a, b, c) = std::make_tuple(c, a, b);
    const int index = static_cast<int>(m_triangles.size());
    m_triangles.push_back(Triangle{{a, b, c}, true});
    m_edges[edgeKey(a, b)] = index;
    m_edges[edgeKey(b, c)] = index;
    m_edges[edgeKey(c, a)] = index;
}

void Builder::removeTriangle(int t)
{
    Triangle &triangle = m_triangles[static_cast<std::size_t>(t)];
    triangle.alive = false;
    for (int i = 0; i < 3; ++i) {
        const auto it = m_edges.find(edgeKey(triangle.v[i], triangle.v[(i + 1) % 3]));
        if (it != m_edges.end() && it->second == t)
            m_edges.erase(it);
    }
}

bool Builder::inConflict(const Triangle &triangle, int p) const
{
    const Point &point = site(p);
    if (triangle.v[2] == m_infinity) {
        // The open half-plane beyond the hull edge u-w, plus the open segment u-w itself, plays
        // the role of the circumcircle of an infinite triangle.
        const Point &u = site(triangle.v[0]);
        const Point &w = site(triangle.v[1]);
        const int side = predicates::orientationAfterStart(u, w, point);
        if (side != 0)
            return side > 0;
        return predicates::dotAfterStart(u, w, u, point) > 0
               && predicates::dotAfterStart(w, u, w, point) > 0;
    }
    return predicates::inCircleAfterStart(site(triangle.v[0]), site(triangle.v[1]),
                                          site(triangle.v[2]), point)
           > 0;
}

void Builder::insert(int p)
{
    // Bowyer-Watson: remove every triangle whose (open) circumcircle contains p and connect p to
    // the boundary of the cavity. The cavity is star-shaped from p, so the new triangles are
    // counter-clockwise and not flat.
    std::vector<int> cavity;
    std::vector<char> inCavity(m_triangles.size(), 0);
    for (std::size_t t = 0; t < m_triangles.size(); ++t) {
        if (m_triangles[t].alive && inConflict(m_triangles[t], p)) {
            cavity.push_back(static_cast<int>(t));
            inCavity[t] = 1;
        }
    }
    if (cavity.empty())
        throw std::logic_error("initialTriangulation: site " + std::to_string(p)
                               + " conflicts with no triangle");

    std::vector<std::pair<int, int>> boundary;
    for (int t : cavity) {
        const Triangle &triangle = m_triangles[static_cast<std::size_t>(t)];
        for (int i = 0; i < 3; ++i) {
            const int from = triangle.v[i];
            const int to = triangle.v[(i + 1) % 3];
            const auto twin = m_edges.find(edgeKey(to, from));
            if (twin == m_edges.end())
                throw std::logic_error("initialTriangulation: an edge has no twin");
            if (!inCavity[static_cast<std::size_t>(twin->second)])
                boundary.emplace_back(from, to);
        }
    }
    for (int t : cavity)
        removeTriangle(t);
    for (const auto &edge : boundary)
        addTriangle(edge.first, edge.second, p);
}

Triangulation Builder::chain() const
{
    // All sites lie on one line at every moment: link them in order along it.
    Triangulation result(m_infinity + 1);
    const int n = m_infinity;
    if (n < 2)
        return result;
    std::vector<int> order(static_cast<std::size_t>(n));
    std::iota(order.begin(), order.end(), 0);
    const Point &first = site(0);
    const Point &second = site(1);
    std::sort(order.begin(), order.end(), [&](int i, int j) {
        return predicates::dotAfterStart(first, second, site(i), site(j)) > 0;
    });
    for (int k = 0; k < n; ++k) {
        NeighbourList &list = result[order[static_cast<std::size_t>(k)]];
        if (k > 0)
            list.append(order[static_cast<std::size_t>(k - 1)]);
        list.append(m_infinity);
        if (k + 1 < n)
            list.append(order[static_cast<std::size_t>(k + 1)]);
    }
    return result;
}

Triangulation Builder::neighbourLists() const
{
    // In a counter-clockwise triangle (x, y, z), y follows z in the clockwise list of x.
    std::vector<std::vector<std::pair<int, int>>> follows(static_cast<std::size_t>(m_infinity));
    for (const Triangle &triangle : m_triangles) {
        if (!triangle.alive)
            continue;
        for (int i = 0; i < 3; ++i) {
            const int x = triangle.v[i];
            if (x == m_infinity)
                continue;
            follows[static_cast<std::size_t>(x)].emplace_back(triangle.v[(i + 2) % 3],
                                                              triangle.v[(i + 1) % 3]);
        }
    }

    Triangulation result(m_infinity + 1);
    for (int x = 0; x < m_infinity; ++x) {
        const auto &pairs = follows[static_cast<std::size_t>(x)];
        const auto successor = [&pairs](int z) {
            for (const auto &pair : pairs) {
                if (pair.first == z)
                    return pair.second;
            }
            return -1;
        };

        // Start with the finite neighbour of smallest atan2(dx, dy), as the lists always have.
        const QPointF centre = site(x).start;
        int start = -1;
        double startAngle = 0;
        for (const auto &pair : pairs) {
            const int z = pair.first;
            if (z == m_infinity)
                continue;
            const QPointF d = site(z).start - centre;
            const double angle = std::atan2(d.x(), d.y());
            if (start < 0 || angle < startAngle || (angle == startAngle && z < start)) {
                start = z;
                startAngle = angle;
            }
        }
        if (start < 0)
            throw std::logic_error("initialTriangulation: site " + std::to_string(x)
                                   + " has no finite neighbour");

        NeighbourList &list = result[x];
        int current = start;
        for (std::size_t k = 0; k < pairs.size(); ++k) {
            list.append(current);
            current = successor(current);
            if (current < 0)
                break;
        }
        if (current != start || list.size() != static_cast<int>(pairs.size()))
            throw std::logic_error("initialTriangulation: the triangles around site "
                                   + std::to_string(x) + " do not form a cycle");
    }
    return result;
}

Triangulation Builder::build()
{
    const int n = m_infinity;

    // Sites with the same start and the same speed coincide forever.
    std::vector<int> order(static_cast<std::size_t>(n));
    std::iota(order.begin(), order.end(), 0);
    const auto key = [this](int i) {
        const Point &p = site(i);
        return std::make_tuple(p.start.x(), p.start.y(), p.speed.x(), p.speed.y());
    };
    std::sort(order.begin(), order.end(), [&](int i, int j) { return key(i) < key(j); });
    for (std::size_t k = 1; k < order.size(); ++k) {
        if (key(order[k - 1]) == key(order[k]))
            throw std::invalid_argument("sites " + std::to_string(order[k - 1]) + " and "
                                        + std::to_string(order[k])
                                        + " have the same start position and speed");
    }

    if (n < 3)
        return chain();
    int third = -1;
    for (int i = 2; i < n && third < 0; ++i) {
        if (predicates::orientationAfterStart(site(0), site(1), site(i)) != 0)
            third = i;
    }
    if (third < 0)
        return chain();

    int a = 0, b = 1, c = third;
    if (predicates::orientationAfterStart(site(a), site(b), site(c)) < 0)
        std::swap(b, c);
    addTriangle(a, b, c);
    addTriangle(b, a, m_infinity);
    addTriangle(c, b, m_infinity);
    addTriangle(a, c, m_infinity);

    for (int p = 2; p < n; ++p) {
        if (p != third)
            insert(p);
    }
    return neighbourLists();
}

} // namespace

Triangulation initialTriangulation(const std::vector<Point> &sites)
{
    return Builder(sites).build();
}
