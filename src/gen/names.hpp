// gen: generated names (DESIGN.md §13.6).
//
// The named groups, the "businesses" of the new world, have made-up names generated from their seeds.
// No real company's name appears in the game (§19). This is the first generator; logos, places and
// people follow the same pattern: a seed in, the same result out, everywhere.
#pragma once

#include "core/seed.hpp"

#include <span>
#include <string>
#include <vector>

namespace ucbid::gen {

enum class Industry { Excavation, Transport, Habitat, Energy, Water, Food, Materials, Research, Health,
                      Ecology, Resilience, Culture };

std::string group_name(Seed seed, Industry industry);

// The same, its first word from the word parts of a naming tradition (gen/people.hpp), so that a
// group founded where the First Centre is sounds like it (the night's N14). The trade word stays the
// game's language.
enum class Tradition : u8;
std::string group_name(Seed seed, Industry industry, Tradition tradition);

// The named group behind each of the committees' teams (civic::teams()): its name and its logo's seed.
struct TeamGroup {
    std::string name;
    Seed seed;
};
TeamGroup team_group(Seed world, u8 team, Industry industry, Tradition tradition);
// The groups of all the teams together, no two sharing their first word (each redrawn until it is new).
std::vector<TeamGroup> team_groups(Seed world, std::span<const Industry> industries, Tradition tradition);

} // namespace ucbid::gen
