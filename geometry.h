#ifndef GEOMETRY_H
#define GEOMETRY_H

#include <QPointF>

#include <optional>
#include <vector>

#include "point.h"

namespace geometry {

// Centre of the circle through a, b and c; empty when the points are collinear.
std::optional<QPointF> circumcenter(QPointF a, QPointF b, QPointF c);

// Times (ascending, t > 0) at which d crosses the circle through a, b and c. When the four start
// positions are exactly cocircular, t = 0 is an exact root and is not reported: the initial
// triangulation already resolves that degeneracy (see initialTriangulation()).
std::vector<double> cocircularTimes(const Point &a, const Point &b, const Point &c, const Point &d);

// Times (ascending, t > 0) at which c crosses the line through a and b. As above, an exact
// collinearity at t = 0 is not reported.
std::vector<double> collinearTimes(const Point &a, const Point &b, const Point &c);

// Times at which the Delaunay edge (a, b) with neighbours c (before b) and d (after b) around a
// stops being locally Delaunay. One of the points may be the point at infinity, which turns the
// in-circle test into an orientation test of the other three. The times depend only on the set of
// four points, not on their roles.
std::vector<double> certificateFailureTimes(const Point &a, const Point &b, const Point &c,
                                            const Point &d);

} // namespace geometry

#endif // GEOMETRY_H
