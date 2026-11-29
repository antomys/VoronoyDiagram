#include "geometry.h"

#include "polynomial.h"

#include <cmath>

namespace geometry {

namespace {

// Coordinates and time are divided by this factor before solving, which keeps the polynomial
// coefficients in a range where the Sturm root isolation is well conditioned.
constexpr double kScale = 200.0;
// Roots are searched on [0, kMaxScaledTime] in scaled time.
constexpr double kMaxScaledTime = 10000.0;

// Scaled coordinate of q relative to p as a polynomial in scaled time t' = t / kScale.
Polynomial relative(double pStart, double pSpeed, double qStart, double qSpeed)
{
    return {(qStart - pStart) / kScale, qSpeed - pSpeed};
}

std::vector<double> unscaledRoots(const Polynomial &p)
{
    std::vector<double> roots = p.roots(0.0, kMaxScaledTime);
    for (double &root : roots)
        root *= kScale;
    return roots;
}

} // namespace

QLineF perpendicularBisector(QPointF a, QPointF b)
{
    const QPointF middle = (a + b) / 2.0;
    const QPointF v = a - b;
    return QLineF(middle, middle + QPointF(v.y(), -v.x()));
}

bool isSameSide(QPointF a, QPointF b, const QLineF &line)
{
    const double nx = line.y1() - line.y2();
    const double ny = line.x2() - line.x1();
    const double sideA = nx * (a.x() - line.x1()) + ny * (a.y() - line.y1());
    const double sideB = nx * (b.x() - line.x1()) + ny * (b.y() - line.y1());
    return sideA * sideB >= -1e-4;
}

std::optional<QPointF> circumcenter(QPointF a, QPointF b, QPointF c)
{
    const QPointF ab = b - a;
    const QPointF ac = c - a;
    const double d = 2.0 * (ab.x() * ac.y() - ab.y() * ac.x());
    if (d == 0.0 || !std::isfinite(d))
        return std::nullopt;
    const double ab2 = QPointF::dotProduct(ab, ab);
    const double ac2 = QPointF::dotProduct(ac, ac);
    return a + QPointF((ac.y() * ab2 - ab.y() * ac2) / d, (ab.x() * ac2 - ac.x() * ab2) / d);
}

std::vector<double> cocircularTimes(const Point &a, const Point &b, const Point &c, const Point &d)
{
    // Coordinates relative to a: the in-circle polynomial is then built from differences of
    // nearby values instead of large terms that cancel, which used to leave rounding noise in
    // the leading coefficient and produce false roots.
    const Polynomial bx = relative(a.start.x(), a.speed.x(), b.start.x(), b.speed.x());
    const Polynomial by = relative(a.start.y(), a.speed.y(), b.start.y(), b.speed.y());
    const Polynomial cx = relative(a.start.x(), a.speed.x(), c.start.x(), c.speed.x());
    const Polynomial cy = relative(a.start.y(), a.speed.y(), c.start.y(), c.speed.y());
    const Polynomial dx = relative(a.start.x(), a.speed.x(), d.start.x(), d.speed.x());
    const Polynomial dy = relative(a.start.y(), a.speed.y(), d.start.y(), d.speed.y());

    const Polynomial bl = bx * bx + by * by;
    const Polynomial cl = cx * cx + cy * cy;
    const Polynomial dl = dx * dx + dy * dy;

    // In-circle determinant with a at the origin:
    //   | bx  by  bx^2 + by^2 |
    //   | cx  cy  cx^2 + cy^2 |
    //   | dx  dy  dx^2 + dy^2 |
    // It vanishes exactly when a, b, c and d are cocircular (or collinear).
    const Polynomial det = bl * (cx * dy - cy * dx) - cl * (bx * dy - by * dx)
                           + dl * (bx * cy - by * cx);
    return unscaledRoots(det);
}

std::vector<double> collinearTimes(const Point &a, const Point &b, const Point &c)
{
    const Polynomial abx = relative(a.start.x(), a.speed.x(), b.start.x(), b.speed.x());
    const Polynomial aby = relative(a.start.y(), a.speed.y(), b.start.y(), b.speed.y());
    const Polynomial acx = relative(a.start.x(), a.speed.x(), c.start.x(), c.speed.x());
    const Polynomial acy = relative(a.start.y(), a.speed.y(), c.start.y(), c.speed.y());
    return unscaledRoots(abx * acy - aby * acx);
}

std::vector<double> certificateFailureTimes(const Point &a, const Point &b, const Point &c,
                                            const Point &d)
{
    if (a.atInfinity)
        return collinearTimes(b, c, d);
    if (b.atInfinity)
        return collinearTimes(a, c, d);
    if (c.atInfinity)
        return collinearTimes(a, b, d);
    if (d.atInfinity)
        return collinearTimes(a, b, c);
    return cocircularTimes(a, b, c, d);
}

} // namespace geometry
