// Unit checks of the polynomial root finder and of two regressions found in review.

#include "delaunay_build.h"
#include "geometry.h"
#include "polynomial.h"
#include "scene.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

int failures = 0;

void expect(bool condition, const std::string &what)
{
    std::printf("%s: %s\n", condition ? "ok  " : "FAIL", what.c_str());
    if (!condition)
        ++failures;
}

Polynomial fromRoots(std::initializer_list<double> roots)
{
    Polynomial p{1.0};
    for (double r : roots)
        p = p * Polynomial{-r, 1.0};
    return p;
}

bool rootsAre(const std::vector<double> &found, std::initializer_list<double> expected)
{
    if (found.size() != expected.size())
        return false;
    std::size_t i = 0;
    for (double r : expected) {
        if (std::fabs(found[i++] - r) > 1e-8)
            return false;
    }
    return true;
}

std::string list(const std::vector<double> &values)
{
    std::string text = "[";
    for (double v : values)
        text += (text.size() > 1 ? ", " : "") + std::to_string(v);
    return text + "]";
}

void polynomialRoots()
{
    auto r = fromRoots({1, 2, 3}).roots(0, 10);
    expect(rootsAre(r, {1, 2, 3}), "simple roots of (t-1)(t-2)(t-3): " + list(r));

    r = fromRoots({-1, 0, 1}).roots(-2, 2);
    expect(rootsAre(r, {-1, 0, 1}),
           "roots of t^3 - t, with an exact zero at the first bisection point: " + list(r));

    r = fromRoots({2, 2, 5}).roots(0, 10);
    expect(rootsAre(r, {5}), "double root of (t-2)^2 (t-5) is not a sign change: " + list(r));

    r = fromRoots({3, 3}).roots(0, 10);
    expect(r.empty(), "(t-3)^2 never changes sign: " + list(r));

    r = fromRoots({1, 1, 4, 4}).roots(0, 10);
    expect(r.empty(), "(t-1)^2 (t-4)^2 never changes sign: " + list(r));

    expect(Polynomial{0.0}.roots(0, 10).empty() && Polynomial{2.0}.roots(0, 10).empty(),
           "constants have no roots");

    // Rounding noise in the leading coefficient must not create a far-away root.
    Polynomial noisy = fromRoots({1, 4}) + Polynomial{0, 0, 0, -1e-15};
    r = noisy.roots(0, 1e6);
    expect(rootsAre(r, {1, 4}), "negligible leading coefficient is dropped: " + list(r));
}

// Review item: in the default scene the in-circle polynomial of sites (16, 0, 26, 13) had a
// spurious t^4 coefficient, which produced a false flip of edge 16-0 at t = 1746.89.
void noFalseRootInDefaultScene()
{
    const std::vector<Point> sites = scene::randomSites(0);
    const std::vector<double> times = geometry::cocircularTimes(sites[16], sites[0], sites[26],
                                                                sites[13]);
    bool spurious = false;
    for (double t : times)
        spurious = spurious || std::fabs(t - 1746.89) < 0.5;
    expect(!spurious, "sites 16, 0, 26, 13 are not cocircular near t = 1746.89: " + list(times));
}

// Review item: for seed 5 an event at t = 187.81525 was dropped because it came 0.00377 after the
// event at t = 187.81149.
void closeEventsAreKept()
{
    KineticDelaunay kinetic;
    kinetic.reset(scene::randomSites(5));
    while (kinetic.stateTime(kinetic.stateCount() - 1) < 190.0 && kinetic.advance()) {
    }
    bool first = false, second = false;
    for (int i = 1; i < kinetic.stateCount(); ++i) {
        first = first || std::fabs(kinetic.stateTime(i) - 187.81149) < 1e-4;
        second = second || std::fabs(kinetic.stateTime(i) - 187.81525) < 1e-4;
    }
    expect(first && second, "seed 5 keeps both events at t = 187.81149 and t = 187.81525");
}

void tooManySitesAreRejected()
{
    bool thrown = false;
    try {
        KineticDelaunay kinetic;
        kinetic.reset(std::vector<Point>(KineticDelaunay::kMaxSites + 1));
    } catch (const std::length_error &) {
        thrown = true;
    }
    expect(thrown, "more sites than the 16-bit cache keys can index are rejected");
}

} // namespace

int main()
{
    polynomialRoots();
    noFalseRootInDefaultScene();
    closeEventsAreKept();
    tooManySitesAreRejected();
    std::printf(failures == 0 ? "PASS\n" : "FAILED (%d)\n", failures);
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
