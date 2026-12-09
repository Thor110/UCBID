// sim: the dividend, the shareholders' measured quality of life (DESIGN.md §3, §11.7; roadmap step 10).
//
// What the AI is held to. Eleven measures, each from 0 to 100, for every region, for the First Centre
// and for the planet (its people's, weighted by how many live where); the dividend is their weighted
// mean. The weights are the General Meeting's to set each term (step 14); until it sits they are equal.
//
// It is worked out from the world, not stored. For now:
//
//   - The regions are the old surface cities, carried a century on: each has its own figures from the
//     seed (some well off, some struggling), less as it crowds towards what it can carry (housing, food,
//     health, travel and free time all fall as the room runs out). Their survival security is low: the
//     surface is what the long end takes first (§5.1).
//   - The First Centre is worked out from what keeps its people (sim/site.hpp): its homes, water, air,
//     food and power against how many live there; its light from how much of the pit is still open
//     (the terraces face the open centre); its travel from the tunnel; how much of the worked ground is
//     wild again from the spoil placed and grown over against what still waits in the yard.
#pragma once

#include "core/types.hpp"

#include <array>

namespace ucbid::sim {

class World;

enum class Measure : u8 {
    Survival,  // survival security
    Health,
    Housing,   // housing space
    Light,
    Food,
    AirWater,  // clean air and water
    Travel,    // travel time (shorter is better)
    FreeTime,
    Learning,
    Culture,
    Wild,      // how much of the surface is wild again
    Count
};
constexpr usize kMeasures = static_cast<usize>(Measure::Count);
const char* measure_name(Measure m); // "Survival security", ...

using Weights = std::array<i32, kMeasures>;
constexpr Weights kEqualWeights{1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1};

struct Dividend {
    std::array<i32, kMeasures> score{}; // each 0 to 100
    i64 people = 0;                     // whose it is
    i32 total(const Weights& w = kEqualWeights) const; // the weighted mean, 0 to 100
};

Dividend region_dividend(const World& world, usize region);
Dividend centre_dividend(const World& world); // its residents'; people 0 before any move in
Dividend planet_dividend(const World& world);  // every measure the people's mean, by where they live

} // namespace ucbid::sim
