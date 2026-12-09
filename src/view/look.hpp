// view: how the planet looks until its data arrives.
//
// The Earth's real surface comes with the baker (roadmap step 4): elevation, sea-floor depth, borders.
// Until then the globe shows a planet made from a seed: land and sea, mountains and ice, from layered
// noise over the sphere. It is a stand-in for drawing only, never part of the simulation; random planets
// proper, through the same pipeline as the Earth, are roadmap step 15.
#pragma once

#include "core/types.hpp"
#include "view/mathf.hpp"

namespace ucbid::view {

struct Rgb {
    float r = 0, g = 0, b = 0; // 0 to 1
};

class StandInPlanet {
public:
    explicit StandInPlanet(u64 seed) : seed_(seed) {}
    // Height in metres, above or below the sea, at a point of the unit sphere.
    double height_m(V3 unit) const;
    // The colour of the ground by day there.
    Rgb colour(V3 unit) const;

private:
    u64 seed_;
    double noise(V3 p, u64 salt) const; // smooth value noise, -1 to 1
};

} // namespace ucbid::view
