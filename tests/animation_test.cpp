// Headless check of what the application draws while it animates.
//
// Usage: animation_test [--quiet]
//
// The window draws, at every frame time t, the sites at t together with the state that
// KineticDelaunay::computeStateAt(t) returns, computing the events up to t on demand. This test does
// the same without a GUI: for generated scenes of 10 to 60 sites it plays the animation at speed 20
// (t advances by 2 per frame) and also jumps straight to a later time, as Showtime does, and checks
// at every frame that the triangulation is a valid Delaunay triangulation of the current positions,
// that no two Delaunay edges cross, and that the Voronoi diagram is its dual.

#include "delaunay_checker.h"
#include "scene.h"

#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace {

// One frame of the animation timer advances the time by speed / 10.
constexpr double kFrameStep = 20.0 / 10.0;
constexpr double kEndTime = 1000.0;

bool checkFrame(checker::Checker &checker, KineticDelaunay &kinetic, double t)
{
    const int before = checker.violations();
    const int index = kinetic.computeStateAt(t);
    // Frames may land exactly on an event, where a triangle is flat or four sites are cocircular.
    checker.check(kinetic, index, t, true);
    checker.checkNoCrossings(kinetic, index, t);
    checker.checkVoronoi(kinetic, index, t);
    return checker.violations() == before;
}

bool runScene(unsigned seed, int count, bool quiet)
{
    const std::vector<Point> sites = scene::randomSites(seed, count);
    const std::string name = "seed " + std::to_string(seed) + ", " + std::to_string(count) + " sites";
    checker::Checker checker(name, sites);

    // Showtime right after start-up: jump to t = 724 without computing any event first (the time
    // of the bug report), then to a later and back to an earlier time.
    {
        KineticDelaunay kinetic;
        kinetic.reset(sites);
        for (double t : {724.0, 2500.0, 100.0, 724.0})
            checkFrame(checker, kinetic, t);
    }

    // Start at t = 0 with speed 20.
    KineticDelaunay kinetic;
    kinetic.reset(sites);
    int frames = 0;
    for (double t = 0.0; t <= kEndTime; t += kFrameStep, ++frames) {
        if (!checkFrame(checker, kinetic, t) && checker.violations() > checker::kMaxReportedViolations)
            break;
    }
    if (kinetic.hasError())
        checker.fail("the triangulation became inconsistent");

    const bool ok = checker.violations() == 0;
    if (!quiet || !ok)
        std::printf("%s: %d frames, %d events, %d violations\n", name.c_str(), frames,
                    kinetic.stateCount() - 1, checker.violations());
    return ok;
}

} // namespace

int main(int argc, char *argv[])
{
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    const bool quiet = argc > 1 && std::string(argv[1]) == "--quiet";

    int scenes = 0, failed = 0;
    // The scene the application shows (seed 0, 32 sites) and other default-size scenes.
    for (unsigned seed = 0; seed < 8; ++seed) {
        ++scenes;
        failed += runScene(seed, scene::kDefaultSiteCount, quiet) ? 0 : 1;
    }
    for (int count : {10, 20, 31, 45, 60}) {
        for (unsigned seed = 0; seed < 4; ++seed) {
            ++scenes;
            failed += runScene(seed, count, quiet) ? 0 : 1;
        }
    }
    std::printf("%d scenes animated up to t = %g, %d failed\n", scenes, kEndTime, failed);
    std::printf(failed == 0 ? "PASS\n" : "FAILED\n");
    return failed == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
