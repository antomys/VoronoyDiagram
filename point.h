#ifndef POINT_H
#define POINT_H

#include <QPointF>

// A site moving with constant velocity: position(t) = start + speed * t.
// The triangulation also uses one symbolic "point at infinity" that closes the convex hull.
struct Point
{
    QPointF start;
    QPointF speed;
    bool atInfinity = false;

    QPointF at(double t) const { return start + speed * t; }
};

#endif // POINT_H
