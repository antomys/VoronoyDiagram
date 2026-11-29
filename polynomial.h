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

    Polynomial derivative() const;
    // Copy without trailing (near-)zero coefficients; the zero polynomial keeps a single 0.
    Polynomial normalized() const;

    // Real roots in [lo, hi] in ascending order, isolated with a Sturm sequence and refined by
    // bisection.
    std::vector<double> roots(double lo, double hi) const;

    Polynomial operator-() const;
    // Addition and remainder normalize their result; subtraction and multiplication do not.
    friend Polynomial operator+(const Polynomial &a, const Polynomial &b);
    friend Polynomial operator-(const Polynomial &a, const Polynomial &b);
    friend Polynomial operator*(const Polynomial &a, const Polynomial &b);
    friend Polynomial operator%(const Polynomial &a, const Polynomial &b);

private:
    void normalize();

    std::vector<double> m_coef;
};

#endif // POLYNOMIAL_H
