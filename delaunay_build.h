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

#include "initial_triangulation.h"
#include "neighbourlist.h"
#include "point.h"

// Kinetic Delaunay triangulation of linearly moving sites.
//
// reset() builds the triangulation at t = 0. advance() finds the next moment at which an edge stops
// being Delaunay, flips it and stores a snapshot, so any computed moment can be displayed later.
// The Voronoi diagram is the dual of the stored triangulation.
class KineticDelaunay
{
public:
    // Largest supported number of sites: cache keys store each index in 16 bits.
    static constexpr std::size_t kMaxSites = 0xfffe;

    // Throws std::length_error for more than kMaxSites sites and std::invalid_argument for two
    // sites with the same start position and speed (see initialTriangulation()).
    void reset(std::vector<Point> sites);
    // Computes the next event; false when there is none or the triangulation became inconsistent.
    bool advance();
    bool undo();
    // True when advance() stopped because the neighbour lists became inconsistent.
    bool hasError() const { return m_failed; }

    int stateCount() const { return static_cast<int>(m_states.size()); }
    const Triangulation &state(int index) const { return m_states[static_cast<std::size_t>(index)]; }
    double stateTime(int index) const { return m_times[static_cast<std::size_t>(index)]; }
    // Index of the latest computed state that became valid strictly before t (or the initial state).
    // It is the state at time t only if every event before t has been computed; see computeStateAt().
    int stateIndexAt(double t) const;
    // Computes the events up to time t that are not computed yet, then returns the index of the
    // state at time t. Use this to display any moment: the state stays valid only until the next
    // event, so a state drawn with the positions of a later time is not a triangulation of them.
    int computeStateAt(double t);

    QVector<QPointF> sitePositions(double t) const;
    QVector<QLineF> delaunayEdges(const Triangulation &triangulation, double t) const;
    QVector<QLineF> voronoiEdges(const Triangulation &triangulation, double t) const;
    QString describe(double t) const;

private:
    std::optional<double> nextFailure(int a, int b, int c, int d, double now) const;
    std::optional<QPointF> voronoiVertex(int site, int first, int second, double t) const;
    bool ownsEdge(const Triangulation &triangulation, int site, int neighbour) const;

    // The quadrilateral flipped by an event, and what undo() needs to restore m_lastFlipTime.
    struct Flip
    {
        quint64 quadrilateral;
        bool hadPreviousFlip;
        double previousFlipTime;
    };

    std::vector<Point> m_points;
    std::vector<Triangulation> m_states;
    std::vector<double> m_times;
    std::vector<Flip> m_flips; // m_flips[i] leads from state i to state i + 1
    // Certificate failure times depend only on the set of four sites involved, so they are
    // computed once per set.
    mutable std::unordered_map<quint64, std::vector<double>> m_failureTimes;
    // Time of the latest flip of each quadrilateral (set of four sites); its roots up to that time
    // are consumed.
    std::unordered_map<quint64, double> m_lastFlipTime;
    bool m_failed = false;
    // True when advance() found no further event; cleared by undo().
    bool m_complete = false;
};

#endif // DELAUNAY_BUILD_H
