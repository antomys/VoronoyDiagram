#include "polynomial.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>
#include <utility>

namespace {

// A trailing coefficient at most this fraction of the largest coefficient involved in computing it
// is rounding noise. The threshold is relative so that it does not depend on the units of the
// coordinates.
constexpr double kRelativeCutoff = 1e-11;
// Root isolation stops subdividing intervals narrower than this.
constexpr double kIsolationWidth = 1e-6;
// Bisection stops when the bracket is narrower than this.
constexpr double kBisectionWidth = 1e-11;
// A root is accepted only if the polynomial has clearly opposite signs this far on either side.
constexpr double kSignCheckOffset = 1e-7;
// A value whose magnitude is at most this fraction of the sum of the absolute values of its terms
// has an unknown sign: it is within the rounding error of the coefficients and of the evaluation.
constexpr long double kEvaluationTolerance = 1e-12L;

int sign(double value)
{
    return (value > 0) - (value < 0);
}

// Number of sign changes in the Sturm sequence at x. Zero values are skipped, as Sturm's theorem
// requires.
int signChanges(const std::vector<Polynomial> &sequence, double x)
{
    int changes = 0;
    int previous = 0;
    for (const Polynomial &p : sequence) {
        const int current = sign(p(x));
        if (current == 0)
            continue;
        if (previous != 0 && current != previous)
            ++changes;
        previous = current;
    }
    return changes;
}

// Sign of p(x), or 0 when |p(x)| is not clearly above its rounding error.
int reliableSign(const Polynomial &p, double x)
{
    const long double lx = x;
    const long double ax = std::fabs(lx);
    long double value = 0;
    long double magnitude = 0;
    for (int i = p.degree(); i >= 0; --i) {
        const long double c = p.coefficient(i);
        value = value * lx + c;
        magnitude = magnitude * ax + std::fabs(c);
    }
    if (std::fabs(value) <= kEvaluationTolerance * magnitude)
        return 0;
    return value > 0 ? 1 : -1;
}

// True when p really changes sign at x: its values just before and just after x are clearly
// nonzero and of opposite signs.
bool crossesZeroAt(const Polynomial &p, double x)
{
    const int before = reliableSign(p, x - kSignCheckOffset);
    const int after = reliableSign(p, x + kSignCheckOffset);
    return before != 0 && after != 0 && before != after;
}

// Root of p in (lo, hi] found by bisection. Empty when p has the same sign at both ends, which
// happens for an even-multiplicity root: p touches zero there without changing sign.
std::optional<double> bisect(const Polynomial &p, double lo, double hi)
{
    const int signHi = sign(p(hi));
    if (signHi == 0)
        return hi;
    int signLo = sign(p(lo));
    if (signLo == 0) {
        // A zero at lo belongs to the interval on the left, as in the Sturm count; take the sign
        // just to the right of it.
        lo += (hi - lo) * 1e-6;
        signLo = sign(p(lo));
    }
    if (signLo == 0 || signLo == signHi)
        return std::nullopt;
    while (hi - lo > kBisectionWidth) {
        const double mid = lo + (hi - lo) / 2;
        if (mid <= lo || mid >= hi)
            break; // no representable midpoint left
        const int signMid = sign(p(mid));
        if (signMid == 0)
            return mid;
        if (signMid == signLo)
            lo = mid;
        else
            hi = mid;
    }
    return lo + (hi - lo) / 2;
}

// Collects candidate roots in (lo, hi], where the Sturm sequence has changesLo and changesHi sign
// changes at the ends.
void isolateRoots(const std::vector<Polynomial> &sturm, double lo, double hi, int changesLo,
                  int changesHi, std::vector<double> &roots)
{
    const int count = changesLo - changesHi;
    if (count <= 0)
        return;
    if (count == 1 || hi - lo < kIsolationWidth) {
        // One distinct root, or a cluster too tight to separate: only a sign change across the
        // interval means the polynomial crosses zero in it.
        if (const auto root = bisect(sturm.front(), lo, hi))
            roots.push_back(*root);
        return;
    }
    const double mid = lo + (hi - lo) / 2;
    const int changesMid = signChanges(sturm, mid);
    isolateRoots(sturm, lo, mid, changesLo, changesMid, roots);
    isolateRoots(sturm, mid, hi, changesMid, changesHi, roots);
}

} // namespace

Polynomial::Polynomial(std::initializer_list<double> coefficients) : m_coef(coefficients) {}

Polynomial::Polynomial(std::vector<double> coefficients) : m_coef(std::move(coefficients)) {}

double Polynomial::coefficient(int power) const
{
    return power >= 0 && power <= degree() ? m_coef[static_cast<std::size_t>(power)] : 0.0;
}

double Polynomial::operator()(double x) const
{
    double result = 0;
    for (auto it = m_coef.rbegin(); it != m_coef.rend(); ++it)
        result = result * x + *it;
    return result;
}

double Polynomial::magnitude() const
{
    double result = 0;
    for (double c : m_coef)
        result = std::max(result, std::abs(c));
    return result;
}

bool Polynomial::isZero() const
{
    return std::all_of(m_coef.begin(), m_coef.end(), [](double c) { return c == 0.0; });
}

Polynomial Polynomial::derivative() const
{
    if (m_coef.size() <= 1)
        return {};
    std::vector<double> result(m_coef.size() - 1);
    for (std::size_t i = 1; i < m_coef.size(); ++i)
        result[i - 1] = m_coef[i] * static_cast<double>(i);
    return Polynomial(std::move(result));
}

void Polynomial::trim(double reference)
{
    const double cutoff = kRelativeCutoff * reference;
    while (m_coef.size() > 1 && std::abs(m_coef.back()) <= cutoff)
        m_coef.pop_back();
    if (m_coef.empty())
        m_coef.push_back(0.0);
    else if (m_coef.size() == 1 && std::abs(m_coef.front()) <= cutoff)
        m_coef.front() = 0.0;
}

Polynomial Polynomial::normalized() const
{
    Polynomial copy = *this;
    copy.trim(magnitude());
    return copy;
}

Polynomial Polynomial::operator-() const
{
    Polynomial result = *this;
    for (double &c : result.m_coef)
        c = -c;
    return result;
}

Polynomial operator+(const Polynomial &a, const Polynomial &b)
{
    std::vector<double> sum(std::max(a.m_coef.size(), b.m_coef.size()));
    for (std::size_t i = 0; i < sum.size(); ++i)
        sum[i] = a.coefficient(static_cast<int>(i)) + b.coefficient(static_cast<int>(i));
    Polynomial result(std::move(sum));
    result.trim(std::max(a.magnitude(), b.magnitude()));
    return result;
}

Polynomial operator-(const Polynomial &a, const Polynomial &b)
{
    std::vector<double> difference(std::max(a.m_coef.size(), b.m_coef.size()));
    for (std::size_t i = 0; i < difference.size(); ++i)
        difference[i] = a.coefficient(static_cast<int>(i)) - b.coefficient(static_cast<int>(i));
    return Polynomial(std::move(difference));
}

Polynomial operator*(const Polynomial &a, const Polynomial &b)
{
    if (a.m_coef.empty() || b.m_coef.empty())
        return {};
    std::vector<double> product(a.m_coef.size() + b.m_coef.size() - 1, 0.0);
    for (std::size_t i = 0; i < a.m_coef.size(); ++i)
        for (std::size_t j = 0; j < b.m_coef.size(); ++j)
            product[i + j] += a.m_coef[i] * b.m_coef[j];
    return Polynomial(std::move(product));
}

Polynomial operator%(const Polynomial &a, const Polynomial &b)
{
    const int n = a.degree();
    const int m = b.degree();
    std::vector<double> rest = a.m_coef;
    // Largest magnitude met during the division: the rounding error of the remainder scales
    // with it.
    double reference = a.magnitude();
    if (m >= 0 && n >= m) {
        const double lead = b.m_coef[static_cast<std::size_t>(m)];
        for (int top = n; top >= m; --top) {
            const double factor = rest[static_cast<std::size_t>(top)] / lead;
            for (int i = 0; i <= m; ++i) {
                const double term = factor * b.m_coef[static_cast<std::size_t>(i)];
                reference = std::max(reference, std::abs(term));
                rest[static_cast<std::size_t>(top - m + i)] -= term;
            }
        }
        rest.resize(static_cast<std::size_t>(m));
    }
    Polynomial result(std::move(rest));
    result.trim(reference);
    return result;
}

std::vector<double> Polynomial::roots(double lo, double hi) const
{
    const Polynomial p = normalized();
    if (p.degree() < 1)
        return {}; // a constant: no roots, or zero everywhere and no sign change
    std::vector<Polynomial> sturm{p, p.derivative()};
    // Degrees strictly decrease, so the sequence is finite. A zero remainder means p has repeated
    // roots; the sequence then ends with gcd(p, p') and still counts distinct roots.
    while (sturm.back().degree() > 0) {
        Polynomial next = -(sturm[sturm.size() - 2] % sturm.back());
        if (next.isZero())
            break;
        sturm.push_back(std::move(next));
    }

    std::vector<double> candidates;
    isolateRoots(sturm, lo, hi, signChanges(sturm, lo), signChanges(sturm, hi), candidates);

    std::vector<double> result;
    for (double root : candidates) {
        if (crossesZeroAt(p, root))
            result.push_back(root);
    }
    std::sort(result.begin(), result.end());
    return result;
}
