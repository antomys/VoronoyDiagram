#include "geometry.h"

#include "polynomial.h"
#include "predicates.h"

#include <array>
#include <cmath>
#include <cstddef>
#include <utility>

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

// Roots in (0, kMaxScaledTime * kScale]. When the predicate is exactly zero at t = 0, the constant
// coefficient (which the scaling leaves as rounding noise) is set to exactly zero, so the root at
// t = 0 is not mistaken for a root just after it.
std::vector<double> unscaledRoots(const Polynomial &p, bool zeroAtStart)
{
    // Divide out the factors t of an exact root at t = 0 (sites that start at the same position
    // give a multiple one). It does not change the roots with t > 0, and the Sturm count of the
    // root finder is unreliable when a multiple root lies at the end of the search interval.
    std::vector<double> coefficients;
    for (int i = 0; i <= p.degree(); ++i)
        coefficients.push_back(i == 0 && zeroAtStart ? 0.0 : p.coefficient(i));
    std::size_t lowest = 0;
    while (lowest + 1 < coefficients.size() && coefficients[lowest] == 0.0)
        ++lowest;
    coefficients.erase(coefficients.begin(),
                       coefficients.begin() + static_cast<std::ptrdiff_t>(lowest));
    const Polynomial polynomial(std::move(coefficients));
    std::vector<double> roots = polynomial.roots(0.0, kMaxScaledTime);
    for (double &root : roots)
        root *= kScale;
    return roots;
}

// Index of a point that starts at the same position as the largest number of the others, or 0 when
// all start positions differ. Using it as the origin makes the low-order coefficients that vanish
// because of sites starting together come out as exact zeros instead of rounding noise.
template <std::size_t N>
std::size_t coincidentOrigin(const std::array<const Point *, N> &points)
{
    std::size_t best = 0;
    int bestCount = 0;
    for (std::size_t i = 0; i < N; ++i) {
        int count = 0;
        for (std::size_t j = 0; j < N; ++j)
            count += j != i && points[i]->start.x() == points[j]->start.x()
                             && points[i]->start.y() == points[j]->start.y()
                         ? 1
                         : 0;
        if (count > bestCount) {
            best = i;
            bestCount = count;
        }
    }
    return best;
}

} // namespace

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
    // The roots do not depend on the order of the points; only the origin matters numerically.
    const std::array<const Point *, 4> points{&a, &b, &c, &d};
    if (const std::size_t origin = coincidentOrigin(points)) {
        std::array<const Point *, 4> others{};
        for (std::size_t i = 0, k = 1; i < 4; ++i) {
            if (i != origin)
                others[k++] = points[i];
        }
        return cocircularTimes(*points[origin], *others[1], *others[2], *others[3]);
    }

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
    return unscaledRoots(det, predicates::inCircleAtStart(a, b, c, d) == 0);
}

std::vector<double> collinearTimes(const Point &a, const Point &b, const Point &c)
{
    const std::array<const Point *, 3> points{&a, &b, &c};
    if (const std::size_t origin = coincidentOrigin(points)) {
        if (origin == 1)
            return collinearTimes(b, a, c);
        return collinearTimes(c, a, b);
    }

    const Polynomial abx = relative(a.start.x(), a.speed.x(), b.start.x(), b.speed.x());
    const Polynomial aby = relative(a.start.y(), a.speed.y(), b.start.y(), b.speed.y());
    const Polynomial acx = relative(a.start.x(), a.speed.x(), c.start.x(), c.speed.x());
    const Polynomial acy = relative(a.start.y(), a.speed.y(), c.start.y(), c.speed.y());
    return unscaledRoots(abx * acy - aby * acx, predicates::orientationAtStart(a, b, c) == 0);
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
