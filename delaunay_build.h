#ifndef DELAUNAY_BUILD_H
#define DELAUNAY_BUILD_H

#include <QLineF>
#include <QPointF>
#include <QString>
#include <QVector>
#include <QtGlobal>

#include <cstddef>
#include <optional>
#include <unordered_map>
#include <vector>

#include "neighbourlist.h"
#include "point.h"

// Neighbour lists of every site, indexed like the sites. The last site is the point at infinity:
// it appears in the lists of convex-hull sites but has no list of its own.
using Triangulation = QVector<NeighbourList>;

// Kinetic Delaunay triangulation of linearly moving sites.
//
// reset() builds the triangulation at t = 0. advance() finds the next moment at which an edge stops
// being Delaunay, flips it and stores a snapshot, so any computed moment can be displayed later.
// The Voronoi diagram is the dual of the stored triangulation.
class KineticDelaunay
{
public:
    void reset(std::vector<Point> sites);
    bool advance();
    bool undo();

    int stateCount() const { return static_cast<int>(m_states.size()); }
    const Triangulation &state(int index) const { return m_states[static_cast<std::size_t>(index)]; }
    double stateTime(int index) const { return m_times[static_cast<std::size_t>(index)]; }
    // Index of the latest state that became valid strictly before t (or the initial state).
    int stateIndexAt(double t) const;

    QVector<QPointF> sitePositions(double t) const;
    QVector<QLineF> delaunayEdges(const Triangulation &triangulation, double t) const;
    QVector<QLineF> voronoiEdges(const Triangulation &triangulation, double t) const;
    QString describe(double t) const;

private:
    NeighbourList initialNeighbours(int site, int infinity) const;
    std::optional<double> nextFailure(int a, int b, int c, int d, double after) const;
    std::optional<QPointF> voronoiVertex(int site, int first, int second, double t) const;
    bool ownsEdge(const Triangulation &triangulation, int site, int neighbour) const;

    std::vector<Point> m_points;
    std::vector<Triangulation> m_states;
    std::vector<double> m_times;
    // Certificate failure times depend only on the four sites involved, so they are computed once.
    mutable std::unordered_map<quint64, std::vector<double>> m_failureTimes;
};

#endif // DELAUNAY_BUILD_H
