#ifndef SCENE_H
#define SCENE_H

#include <cstdint>
#include <vector>

#include "point.h"

namespace scene {

constexpr int kDefaultSiteCount = 32;
constexpr int kDefaultWidth = 900;
constexpr int kDefaultHeight = 600;

// Sites with distinct integer start positions inside a width x height box (20 px margin) and unit
// speed in a pseudo-random direction. Seed 0 is the scene the application shows. The box must hold
// at least count positions.
std::vector<Point> randomSites(std::uint32_t seed, int count = kDefaultSiteCount,
                               int width = kDefaultWidth, int height = kDefaultHeight);

} // namespace scene

#endif // SCENE_H
