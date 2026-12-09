// planet: addresses (DESIGN.md §9.4).
//
// Every place has an address down the levels: continent, country, first-level region (the heritage
// boundaries), sector, district, block. An address is also how a place gets its own seed (§10.2): each
// level's seed is derived from the level above and its index.
#pragma once

#include "core/seed.hpp"

#include <array>
#include <string>

namespace ucbid::planet {

enum class Level : int { Planet = 0, Continent, Country, Region, Sector, District, Block };
constexpr int kLevels = 7;

struct Address {
    // Indices at each level below the planet; -1 where the address stops.
    std::array<i32, kLevels - 1> index{-1, -1, -1, -1, -1, -1};

    Level level() const;
    Address child(i32 i) const; // one level down
    Address parent() const;     // one level up
    Seed seed(Seed planet) const;
    std::string to_string() const; // "3/41/7/12" (continent/country/region/sector...)
    static bool parse(const std::string& text, Address& out);

    bool operator==(const Address&) const = default;
};

} // namespace ucbid::planet
