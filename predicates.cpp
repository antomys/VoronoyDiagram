#include "predicates.h"

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <optional>

namespace predicates {

namespace {

using Real = long double;

// A coefficient whose magnitude is at most this fraction of the sum of the magnitudes of its terms
// is rounding noise and counts as zero.
constexpr Real kRelativeZero = 1e-12L;

// Truncated power series in t (the predicates are polynomials of degree at most 4), with the sum of
// the magnitudes of the terms of each coefficient as a bound for its rounding error.
constexpr std::size_t kTerms = 5;

struct Series
{
    std::array<Real, kTerms> value{};
    std::array<Real, kTerms> magnitude{};
};

Series operator+(const Series &a, const Series &b)
{
    Series r;
    for (std::size_t k = 0; k < kTerms; ++k) {
        r.value[k] = a.value[k] + b.value[k];
        r.magnitude[k] = a.magnitude[k] + b.magnitude[k];
    }
    return r;
}

Series operator-(const Series &a, const Series &b)
{
    Series r;
    for (std::size_t k = 0; k < kTerms; ++k) {
        r.value[k] = a.value[k] - b.value[k];
        r.magnitude[k] = a.magnitude[k] + b.magnitude[k];
    }
    return r;
}

Series operator*(const Series &a, const Series &b)
{
    Series r;
    for (std::size_t i = 0; i < kTerms; ++i) {
        for (std::size_t j = 0; i + j < kTerms; ++j) {
            r.value[i + j] += a.value[i] * b.value[j];
            r.magnitude[i + j] += a.magnitude[i] * b.magnitude[j];
        }
    }
    return r;
}

int sign(Real value)
{
    return (value > 0) - (value < 0);
}

int sign(std::int64_t value)
{
    return (value > 0) - (value < 0);
}

// Sign of coefficient k, or 0 when it is within rounding error of zero.
int coefficientSign(const Series &s, std::size_t k)
{
    return std::fabs(s.value[k]) > kRelativeZero * s.magnitude[k] ? sign(s.value[k]) : 0;
}

int signAfterStart(const Series &s, std::optional<int> exactStart)
{
    const int start = exactStart ? *exactStart : coefficientSign(s, 0);
    if (start != 0)
        return start;
    for (std::size_t k = 1; k < kTerms; ++k) {
        if (const int coefficient = coefficientSign(s, k))
            return coefficient;
    }
    return 0;
}

// Coordinate of q relative to p as a series in t.
Series relativeX(const Point &p, const Point &q)
{
    Series r;
    r.value[0] = Real(q.start.x()) - Real(p.start.x());
    r.value[1] = Real(q.speed.x()) - Real(p.speed.x());
    r.magnitude[0] = std::fabs(r.value[0]);
    r.magnitude[1] = std::fabs(r.value[1]);
    return r;
}

Series relativeY(const Point &p, const Point &q)
{
    Series r;
    r.value[0] = Real(q.start.y()) - Real(p.start.y());
    r.value[1] = Real(q.speed.y()) - Real(p.speed.y());
    r.magnitude[0] = std::fabs(r.value[0]);
    r.magnitude[1] = std::fabs(r.value[1]);
    return r;
}

bool isExactCoordinate(double v)
{
    return std::fabs(v) <= kExactCoordinateLimit && v == std::floor(v);
}

// True when the start positions are integers small enough for exact 64-bit determinants:
// differences are at most 2^14 in magnitude, so the largest determinant, the in-circle test, stays
// below 3 * 2^58.
bool isExact(std::initializer_list<const Point *> points)
{
    for (const Point *p : points) {
        if (!isExactCoordinate(p->start.x()) || !isExactCoordinate(p->start.y()))
            return false;
    }
    return true;
}

struct Integer2
{
    std::int64_t x;
    std::int64_t y;
};

Integer2 relativeStart(const Point &p, const Point &q)
{
    return {static_cast<std::int64_t>(q.start.x()) - static_cast<std::int64_t>(p.start.x()),
            static_cast<std::int64_t>(q.start.y()) - static_cast<std::int64_t>(p.start.y())};
}

Series orientationSeries(const Point &a, const Point &b, const Point &c)
{
    return relativeX(a, b) * relativeY(a, c) - relativeY(a, b) * relativeX(a, c);
}

std::optional<int> exactOrientation(const Point &a, const Point &b, const Point &c)
{
    if (!isExact({&a, &b, &c}))
        return std::nullopt;
    const Integer2 ab = relativeStart(a, b);
    const Integer2 ac = relativeStart(a, c);
    return sign(ab.x * ac.y - ab.y * ac.x);
}

Series inCircleSeries(const Point &a, const Point &b, const Point &c, const Point &d)
{
    const Series ax = relativeX(d, a), ay = relativeY(d, a);
    const Series bx = relativeX(d, b), by = relativeY(d, b);
    const Series cx = relativeX(d, c), cy = relativeY(d, c);
    const Series alift = ax * ax + ay * ay;
    const Series blift = bx * bx + by * by;
    const Series clift = cx * cx + cy * cy;
    return alift * (bx * cy - by * cx) + blift * (cx * ay - cy * ax) + clift * (ax * by - ay * bx);
}

std::optional<int> exactInCircle(const Point &a, const Point &b, const Point &c, const Point &d)
{
    if (!isExact({&a, &b, &c, &d}))
        return std::nullopt;
    const Integer2 da = relativeStart(d, a), db = relativeStart(d, b), dc = relativeStart(d, c);
    const std::int64_t alift = da.x * da.x + da.y * da.y;
    const std::int64_t blift = db.x * db.x + db.y * db.y;
    const std::int64_t clift = dc.x * dc.x + dc.y * dc.y;
    return sign(alift * (db.x * dc.y - db.y * dc.x) + blift * (dc.x * da.y - dc.y * da.x)
                + clift * (da.x * db.y - da.y * db.x));
}

Series dotSeries(const Point &a, const Point &b, const Point &c, const Point &d)
{
    return relativeX(a, b) * relativeX(c, d) + relativeY(a, b) * relativeY(c, d);
}

std::optional<int> exactDot(const Point &a, const Point &b, const Point &c, const Point &d)
{
    if (!isExact({&a, &b, &c, &d}))
        return std::nullopt;
    const Integer2 ab = relativeStart(a, b), cd = relativeStart(c, d);
    return sign(ab.x * cd.x + ab.y * cd.y);
}

} // namespace

int orientationAtStart(const Point &a, const Point &b, const Point &c)
{
    if (const auto exact = exactOrientation(a, b, c))
        return *exact;
    return coefficientSign(orientationSeries(a, b, c), 0);
}

int orientationAfterStart(const Point &a, const Point &b, const Point &c)
{
    return signAfterStart(orientationSeries(a, b, c), exactOrientation(a, b, c));
}

int inCircleAtStart(const Point &a, const Point &b, const Point &c, const Point &d)
{
    if (const auto exact = exactInCircle(a, b, c, d))
        return *exact;
    return coefficientSign(inCircleSeries(a, b, c, d), 0);
}

int inCircleAfterStart(const Point &a, const Point &b, const Point &c, const Point &d)
{
    return signAfterStart(inCircleSeries(a, b, c, d), exactInCircle(a, b, c, d));
}

int dotAfterStart(const Point &a, const Point &b, const Point &c, const Point &d)
{
    return signAfterStart(dotSeries(a, b, c, d), exactDot(a, b, c, d));
}

} // namespace predicates
