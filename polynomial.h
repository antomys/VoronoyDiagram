#ifndef POLYNOMIAL_H
#define POLYNOMIAL_H

#include <initializer_list>
#include <vector>

// Dense real polynomial with coefficients stored in ascending order of power.
// An empty coefficient list is the "no polynomial" value produced by differentiating a constant.
class Polynomial
{
public:
    Polynomial() = default;
    Polynomial(std::initializer_list<double> coefficients);
    explicit Polynomial(std::vector<double> coefficients);

    int degree() const { return static_cast<int>(m_coef.size()) - 1; }
    double coefficient(int power) const;
    double operator()(double x) const;
    // Largest absolute value of a coefficient.
    double magnitude() const;
    bool isZero() const;

    Polynomial derivative() const;
    // Copy without trailing coefficients that are negligible relative to the largest one; the
    // zero polynomial keeps a single 0.
    Polynomial normalized() const;

    // Real roots in [lo, hi] at which the polynomial changes sign, in ascending order. Roots are
    // isolated with a Sturm sequence, refined by bisection and accepted only if direct evaluation
    // shows a sign change around them, so even-multiplicity roots (touching zero without crossing
    // it) are not reported.
    std::vector<double> roots(double lo, double hi) const;

    Polynomial operator-() const;
    // Addition and remainder drop trailing coefficients that are rounding noise relative to their
    // operands; subtraction and multiplication keep every coefficient.
    friend Polynomial operator+(const Polynomial &a, const Polynomial &b);
    friend Polynomial operator-(const Polynomial &a, const Polynomial &b);
    friend Polynomial operator*(const Polynomial &a, const Polynomial &b);
    friend Polynomial operator%(const Polynomial &a, const Polynomial &b);

private:
    // Drops trailing coefficients whose magnitude is negligible compared with reference.
    void trim(double reference);

    std::vector<double> m_coef;
};

#endif // POLYNOMIAL_H
