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

template <typename T>
T det3(const T &a1, const T &a2, const T &a3, const T &b1, const T &b2, const T &b3, const T &c1,
       const T &c2, const T &c3)
{
    return a1 * b2 * c3 - a1 * b3 * c2 + b1 * c2 * a3 - b1 * c3 * a2 + c1 * a2 * b3 - c1 * a3 * b2;
}

// Scaled coordinate as a polynomial in scaled time: start / kScale + speed * t'.
Polynomial coordinate(double start, double speed)
{
    return {start / kScale, speed};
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
    const Polynomial x1 = coordinate(a.start.x(), a.speed.x());
    const Polynomial y1 = coordinate(a.start.y(), a.speed.y());
    const Polynomial x2 = coordinate(b.start.x(), b.speed.x());
    const Polynomial y2 = coordinate(b.start.y(), b.speed.y());
    const Polynomial x3 = coordinate(c.start.x(), c.speed.x());
    const Polynomial y3 = coordinate(c.start.y(), c.speed.y());
    const Polynomial x4 = coordinate(d.start.x(), d.speed.x());
    const Polynomial y4 = coordinate(d.start.y(), d.speed.y());

    const Polynomial one{1.0};
    const Polynomial s1 = x1 * x1 + y1 * y1;
    const Polynomial s2 = x2 * x2 + y2 * y2;
    const Polynomial s3 = x3 * x3 + y3 * y3;

    // Circle through a, b, c: pa * (x^2 + y^2) + pb * x + pc * y + pd = 0.
    const Polynomial pa = det3(x1, y1, one, x2, y2, one, x3, y3, one);
    const Polynomial pb = -det3(s1, y1, one, s2, y2, one, s3, y3, one);
    const Polynomial pc = det3(s1, x1, one, s2, x2, one, s3, x3, one);
    const Polynomial pd = -det3(s1, x1, y1, s2, x2, y2, s3, x3, y3);

    return unscaledRoots(pa * x4 * x4 + pb * x4 + pa * y4 * y4 + pc * y4 + pd);
}

std::vector<double> collinearTimes(const Point &a, const Point &b, const Point &c)
{
    const Polynomial abx{(b.start.x() - a.start.x()) / kScale, b.speed.x() - a.speed.x()};
    const Polynomial aby{(b.start.y() - a.start.y()) / kScale, b.speed.y() - a.speed.y()};
    const Polynomial acx{(c.start.x() - a.start.x()) / kScale, c.speed.x() - a.speed.x()};
    const Polynomial acy{(c.start.y() - a.start.y()) / kScale, c.speed.y() - a.speed.y()};
    return unscaledRoots(abx * acy - aby * acx);
}

std::vector<double> certificateFailureTimes(const Point &a, const Point &b, const Point &c,
                                            const Point &d)
{
    if (a.atInfinity)
        return {};
    if (b.atInfinity)
        return collinearTimes(a, c, d);
    if (c.atInfinity)
        return collinearTimes(a, b, d);
    if (d.atInfinity)
        return collinearTimes(a, b, c);
    return cocircularTimes(a, b, c, d);
}

double nextEventThreshold(double now)
{
    double step = 0.001;
    while ((now + step) - now <= 1e-7)
        step *= 2;
    return now + 4 * step;
}

} // namespace geometry
