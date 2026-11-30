// Headless check of the kinetic Delaunay triangulation on generated scenes.
//
// Usage: kinetic_delaunay_test [--end-time T] [--sites N] [--quiet] [seed | first-last ...]
//        (default: seeds 0 to 5, T = 2500, N = 32)
//
// For every scene it checks the initial triangulation at exactly t = 0, then computes every event up
// to endTime and, for each state, verifies at the middle of the time interval in which the state is
// shown that the triangulation is consistent and that every triangle satisfies the empty-circle
// property, and that every point of the drawn Voronoi edges has two nearest sites. --sites sets the
// number of sites of the generated scenes. --end-time 0 checks only the initial triangulation (at t = 0 and just after it).
// --quiet prints only failing scenes and the summary.

#include "delaunay_checker.h"
#include "scene.h"

#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace {

// Parses "seed" or "first-last".
bool parseSeeds(const std::string &argument, std::vector<unsigned> &seeds)
{
    char *end = nullptr;
    const unsigned long first = std::strtoul(argument.c_str(), &end, 10);
    if (end == argument.c_str())
        return false;
    unsigned long last = first;
    if (*end == '-') {
        const char *rest = end + 1;
        last = std::strtoul(rest, &end, 10);
        if (end == rest)
            return false;
    }
    if (*end != '\0' || last < first)
        return false;
    for (unsigned long seed = first; seed <= last; ++seed)
        seeds.push_back(static_cast<unsigned>(seed));
    return true;
}

} // namespace

int main(int argc, char *argv[])
{
    std::setvbuf(stdout, nullptr, _IONBF, 0); // keep the log if an assertion aborts the run
    double endTime = 2500.0;
    int siteCount = scene::kDefaultSiteCount;
    bool quiet = false;
    std::vector<unsigned> seeds;
    for (int i = 1; i < argc; ++i) {
        const std::string argument = argv[i];
        if (argument == "--end-time" && i + 1 < argc) {
            endTime = std::strtod(argv[++i], nullptr);
        } else if (argument == "--sites" && i + 1 < argc) {
            siteCount = std::atoi(argv[++i]);
            if (siteCount < 3 || siteCount > 1000) {
                std::printf("invalid site count: %s\n", argv[i]);
                return EXIT_FAILURE;
            }
        } else if (argument == "--quiet") {
            quiet = true;
        } else if (!parseSeeds(argument, seeds)) {
            std::printf("invalid argument: %s\n", argument.c_str());
            return EXIT_FAILURE;
        }
    }
    if (seeds.empty())
        seeds = {0, 1, 2, 3, 4, 5};

    int failed = 0;
    for (unsigned seed : seeds) {
        std::string name = "seed " + std::to_string(seed);
        if (siteCount != scene::kDefaultSiteCount)
            name += ", " + std::to_string(siteCount) + " sites";
        if (!checker::runKinetic(name, scene::randomSites(seed, siteCount), endTime, true, !quiet))
            ++failed;
    }
    std::printf("%zu scenes up to t = %g, %d failed\n", seeds.size(), endTime, failed);
    std::printf(failed == 0 ? "PASS\n" : "FAILED\n");
    return failed == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
