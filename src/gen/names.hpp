// gen: generated names (DESIGN.md §13.6).
//
// The named groups, the "businesses" of the new world, have made-up names generated from their seeds.
// No real company's name appears in the game (§19). This is the first generator; logos, places and
// people follow the same pattern: a seed in, the same result out, everywhere.
#pragma once

#include "core/seed.hpp"

#include <string>

namespace ucbid::gen {

enum class Industry { Excavation, Transport, Habitat, Energy, Water, Food, Materials, Research, Health,
                      Ecology, Resilience, Culture };

std::string group_name(Seed seed, Industry industry);

} // namespace ucbid::gen
