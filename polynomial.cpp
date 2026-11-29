#include "polynomial.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <utility>

namespace {

constexpr double kNegligibleCoefficient = 1e-5;
constexpr double kIsolationWidth = 1e-5;
constexpr double kResidualTolerance = 1e-3;
constexpr double kBisectionWidth = 1e-7;

int signChanges(const std::vector<Polynomial> &sequence, double x)
{
    int changes = 0;
    double previous = sequence.front()(x);
    for (std::size_t i = 1; i < sequence.size(); ++i) {
        const double current = sequence[i](x);
        if (previous * current < 0)
            ++changes;
        previous = current;
    }
    return changes;
}

// Bisection on an interval known to contain exactly one root of p.
double bisect(const Polynomial &p, double lo, double hi)
{
    double valueLo = p(lo);
    while (hi - lo > kBisectionWidth) {
        const double mid = (lo + hi) / 2;
        const double valueMid = p(mid);
        if (valueLo * valueMid <= 0) {
            hi = mid;
        } else {
            lo = mid;
            valueLo = valueMid;
        }
    }
    return lo;
}

void isolateRoots(const std::vector<Polynomial> &sturm, double lo, double hi, int changesLo,
                  int changesHi, std::vector<double> &roots)
{
    if (hi - lo < kIsolationWidth) {
        if (std::abs(sturm.front()(hi)) <= kResidualTolerance)
            roots.push_back(hi);
        return;
    }

    const double mid = (lo + hi) / 2;
    const int changesMid = signChanges(sturm, mid);

    if (changesLo != changesMid) {
        if (changesLo - changesMid == 1)
            roots.push_back(bisect(sturm.front(), lo, mid));
        else
            isolateRoots(sturm, lo, mid, changesLo, changesMid, roots);
    }
    if (changesMid != changesHi) {
        if (changesMid - changesHi == 1)
            roots.push_back(bisect(sturm.front(), mid, hi));
        else
            isolateRoots(sturm, mid, hi, changesMid, changesHi, roots);
    }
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

Polynomial Polynomial::derivative() const
{
    if (m_coef.size() <= 1)
        return {};
    std::vector<double> result(m_coef.size() - 1);
    for (std::size_t i = 1; i < m_coef.size(); ++i)
        result[i - 1] = m_coef[i] * static_cast<double>(i);
    return Polynomial(std::move(result));
}

void Polynomial::normalize()
{
    while (!m_coef.empty() && std::abs(m_coef.back()) <= kNegligibleCoefficient)
        m_coef.pop_back();
    if (m_coef.empty())
        m_coef.push_back(0.0);
}

Polynomial Polynomial::normalized() const
{
    Polynomial copy = *this;
    copy.normalize();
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
    result.normalize();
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
    if (m >= 0 && n >= m) {
        const double lead = b.m_coef[static_cast<std::size_t>(m)];
        for (int top = n; top >= m; --top) {
            const double factor = rest[static_cast<std::size_t>(top)] / lead;
            for (int i = 0; i <= m; ++i)
                rest[static_cast<std::size_t>(top - m + i)] -= factor * b.m_coef[static_cast<std::size_t>(i)];
        }
        rest.resize(static_cast<std::size_t>(m));
    }
    Polynomial result(std::move(rest));
    result.normalize();
    return result;
}

std::vector<double> Polynomial::roots(double lo, double hi) const
{
    std::vector<Polynomial> sturm{normalized()};
    sturm.push_back(sturm.front().derivative());
    // Degrees strictly decrease, so the sequence is finite.
    while (sturm.back().degree() > 0) {
        Polynomial next = -(sturm[sturm.size() - 2] % sturm.back());
        sturm.push_back(std::move(next));
    }

    std::vector<double> result;
    isolateRoots(sturm, lo, hi, signChanges(sturm, lo), signChanges(sturm, hi), result);
    return result;
}
