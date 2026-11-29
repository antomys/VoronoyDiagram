#ifndef PREDICATES_H
#define PREDICATES_H

#include "point.h"

// Signs of the geometric predicates of linearly moving sites at t = 0 and just after it.
//
// "At start" signs use the start positions only. They are exact when every start coordinate
// involved is an integer of magnitude at most kExactCoordinateLimit (generated scenes always are):
// the determinants are then evaluated in 64-bit integer arithmetic. Other coordinates are evaluated
// in long double, and a value within rounding error of zero counts as zero.
//
// "After start" signs are the signs at t = e for an arbitrarily small e > 0, i.e. the sign of the
// first non-vanishing coefficient of the predicate as a polynomial in t. The constant coefficient is
// the exact "at start" value; the others depend on the floating-point speeds and count as zero when
// they are within rounding error of it. An "after start" sign is 0 only when the predicate vanishes
// for all t, for example when the sites are at rest. Resolving the degeneracies of the start
// positions this way yields the triangulation that stays valid right after t = 0, which is the one
// the kinetic simulation starts from.
//
// None of the points may be the point at infinity.
namespace predicates {

constexpr double kExactCoordinateLimit = 8192.0;

// Positive when c lies to the left of a->b (counter-clockwise with the y axis pointing up),
// negative when it lies to the right, zero when the three points are collinear.
int orientationAtStart(const Point &a, const Point &b, const Point &c);
int orientationAfterStart(const Point &a, const Point &b, const Point &c);

// Positive when d lies inside the circle through a, b, c given counter-clockwise, negative when it
// lies outside, zero when the four points are cocircular (or a, b, c are collinear).
int inCircleAtStart(const Point &a, const Point &b, const Point &c, const Point &d);
int inCircleAfterStart(const Point &a, const Point &b, const Point &c, const Point &d);

// Sign of the dot product (b - a) . (d - c).
int dotAfterStart(const Point &a, const Point &b, const Point &c, const Point &d);

} // namespace predicates

#endif // PREDICATES_H
