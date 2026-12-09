// core: integer geometry (DESIGN.md §16.3).
//
// Positions are 64-bit integers, Earth-centred, in millimetres, so a tunnel can run all the way round
// the planet with no drift. (Earth's radius is about 6.4e9 mm; 64 bits reach 9.2e18.)
#pragma once

#include "core/types.hpp"

namespace ucbid {

struct Vec3i {
    i64 x = 0, y = 0, z = 0;

    constexpr Vec3i operator+(Vec3i o) const { return {x + o.x, y + o.y, z + o.z}; }
    constexpr Vec3i operator-(Vec3i o) const { return {x - o.x, y - o.y, z - o.z}; }
    constexpr Vec3i operator*(i64 k) const { return {x * k, y * k, z * k}; }
    constexpr bool operator==(const Vec3i&) const = default;
};

constexpr i64 kMillimetresPerMetre = 1000;
constexpr i64 kMillimetresPerKilometre = 1000000;

} // namespace ucbid
