// Initial triangulation of hand-made degenerate configurations: collinear rows, cocircular grids
// and rings, collinear hull sites and duplicate start positions.
//
// Every configuration is checked both with resting sites, where the degeneracies persist, and with
// moving sites, where the triangulation built at t = 0 must also be the one that is Delaunay just
// after t = 0. The kinetic events that follow are checked as well.

#include "delaunay_checker.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {

int failures = 0;

using Positions = std::vector<std::pair<int, int>>;

std::vector<Point> resting(const Positions &positions)
{
    std::vector<Point> sites;
    for (const auto &p : positions)
        sites.push_back(Point{QPointF(p.first, p.second), QPointF(0, 0)});
    return sites;
}

// Unit speed in a direction taken from the site index, like the scene generator does.
std::vector<Point> moving(const Positions &positions, int salt = 0)
{
    std::vector<Point> sites = resting(positions);
    for (std::size_t i = 0; i < sites.size(); ++i) {
        const double direction = static_cast<double>((static_cast<int>(i) * 37 + salt * 11) % 360);
        sites[i].speed = QPointF(std::sin(direction), std::cos(direction));
    }
    return sites;
}

void run(const std::string &name, const std::vector<Point> &sites, double endTime, bool checkStart)
{
    bool ok = false;
    try {
        ok = checker::runKinetic(name, sites, endTime, checkStart);
    } catch (const std::exception &e) {
        std::printf("  FAIL %s: exception: %s\n", name.c_str(), e.what());
    }
    if (!ok)
        ++failures;
}

// Checks the configuration at rest and moving.
void runBoth(const std::string &name, const Positions &positions)
{
    run(name + " (resting)", resting(positions), 50.0, true);
    for (int salt = 0; salt < 3; ++salt)
        run(name + " (moving " + std::to_string(salt) + ")", moving(positions, salt), 200.0, true);
}

Positions grid(int columns, int rows, int step, int x0 = 100, int y0 = 100)
{
    Positions positions;
    for (int r = 0; r < rows; ++r)
        for (int c = 0; c < columns; ++c)
            positions.emplace_back(x0 + c * step, y0 + r * step);
    return positions;
}

Positions collinearRows()
{
    Positions positions;
    for (int k = 0; k < 7; ++k) {
        positions.emplace_back(100 + 40 * k, 100);
        positions.emplace_back(90 + 50 * k, 160);
        positions.emplace_back(120 + 30 * k, 250);
    }
    return positions;
}

// The 12 integer points of the circle x^2 + y^2 = 25, scaled and shifted.
Positions ring(bool withCentre)
{
    const int offsets[][2] = {{5, 0}, {4, 3}, {3, 4}, {0, 5}, {-3, 4}, {-4, 3},
                              {-5, 0}, {-4, -3}, {-3, -4}, {0, -5}, {3, -4}, {4, -3}};
    Positions positions;
    for (const auto &o : offsets)
        positions.emplace_back(400 + 20 * o[0], 300 + 20 * o[1]);
    if (withCentre)
        positions.emplace_back(400, 300);
    return positions;
}

// A triangle with sites along all three edges and two inside.
Positions collinearHull()
{
    Positions positions;
    for (int k = 0; k <= 8; ++k)
        positions.emplace_back(100 + 50 * k, 100);
    for (int k = 1; k <= 5; ++k) {
        positions.emplace_back(100 + 40 * k, 100 + 60 * k);
        if (k < 5)
            positions.emplace_back(500 - 40 * k, 100 + 60 * k);
    }
    positions.emplace_back(300, 200);
    positions.emplace_back(250, 180);
    return positions;
}

// A row of sites and one apex: every triangle is a fan from the apex.
Positions rowAndApex()
{
    Positions positions;
    for (int k = 0; k < 10; ++k)
        positions.emplace_back(100 + 30 * k, 200);
    positions.emplace_back(250, 300);
    return positions;
}

void degenerateConfigurations()
{
    // Moving, three sites eventually become collinear, which the flip-based kinetic update cannot
    // represent (the only triangle turns over), so they are checked at rest only.
    run("three sites (resting)", resting({{100, 100}, {300, 120}, {180, 260}}), 50.0, true);
    runBoth("square", {{100, 100}, {200, 100}, {200, 200}, {100, 200}});
    runBoth("square with a site on an edge", {{100, 100}, {200, 100}, {200, 200}, {100, 200},
                                              {150, 100}});
    runBoth("collinear rows", collinearRows());
    runBoth("square grid 6x6", grid(6, 6, 50));
    runBoth("rectangular grid 9x3", grid(9, 3, 40));
    runBoth("cocircular ring", ring(false));
    runBoth("cocircular ring with centre", ring(true));
    runBoth("collinear hull", collinearHull());
    runBoth("row and apex", rowAndApex());
}

// Sites that start at the same position but move apart are separated by their motion: the initial
// triangulation is the one just after t = 0. (At t = 0 itself their triangles are degenerate, so
// the start is not checked.)
void duplicateStarts()
{
    Positions positions = grid(4, 4, 60);
    positions.push_back(positions[5]);  // interior site
    positions.push_back(positions[0]);  // hull corner
    positions.push_back(positions[2]);  // hull edge
    positions.push_back(positions[5]);  // a third site at the same position
    for (int salt = 0; salt < 3; ++salt)
        run("duplicate starts (moving " + std::to_string(salt) + ")", moving(positions, salt),
            200.0, false);

    // Two sites that move together are at the same position at every moment: no triangulation
    // exists, and reset() must refuse them instead of building an inconsistent one.
    std::vector<Point> identical = moving(grid(3, 3, 50));
    identical.push_back(identical[4]);
    bool thrown = false;
    try {
        KineticDelaunay kinetic;
        kinetic.reset(identical);
    } catch (const std::invalid_argument &) {
        thrown = true;
    }
    std::printf("%s: sites that coincide at every moment are rejected\n", thrown ? "ok  " : "FAIL");
    if (!thrown)
        ++failures;
}

} // namespace

int main()
{
    std::setvbuf(stdout, nullptr, _IONBF, 0); // keep the log if an assertion aborts the run
    degenerateConfigurations();
    duplicateStarts();
    std::printf(failures == 0 ? "PASS\n" : "FAILED (%d)\n", failures);
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
