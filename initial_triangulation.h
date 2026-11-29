#ifndef INITIAL_TRIANGULATION_H
#define INITIAL_TRIANGULATION_H

#include <QVector>

#include <vector>

#include "neighbourlist.h"
#include "point.h"

// Neighbour lists of every site, indexed like the sites. The last index is the point at infinity:
// it appears in the lists of convex-hull sites but has no list of its own. Each list is in
// clockwise order (y axis pointing up) and starts with the finite neighbour of smallest
// atan2(dx, dy).
using Triangulation = QVector<NeighbourList>;

// Delaunay triangulation of the sites at t = 0, built by Bowyer-Watson insertion with the exact
// predicates of predicates.h. The result has sites.size() + 1 lists; the last one, for the point at
// infinity, is empty.
//
// Degenerate start positions (collinear, cocircular, or equal) are resolved by the motion of the
// sites: the triangulation is the one that is Delaunay just after t = 0. Degeneracies that the
// motion does not resolve (for example sites at rest) are handled exactly: sites on a hull edge are
// hull vertices, and any of the valid diagonals of cocircular sites may be chosen, so no triangle is
// ever flat.
//
// Throws std::invalid_argument when two sites have the same start position and the same speed:
// they coincide at every moment, so no triangulation exists. When all sites are collinear at every
// moment (or there are fewer than three), the result is only a chain along the line, which the
// kinetic simulation does not support.
Triangulation initialTriangulation(const std::vector<Point> &sites);

#endif // INITIAL_TRIANGULATION_H
