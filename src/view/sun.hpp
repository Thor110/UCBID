// view: where the Sun is (DESIGN.md §18.4: the day and night sides).
//
// The direction of the Sun from the Earth's centre, in the Earth's own frame (x towards 0° 0°, z
// north), for a moment of game time: the season from the tilt of the Earth's axis, the time of day
// from the turn. Good to a degree or so (it leaves out the equation of time and the orbit's
// eccentricity), which is all the drawing needs.
#pragma once

#include "core/time.hpp"
#include "view/mathf.hpp"

namespace ucbid::view {

constexpr double kAxialTilt = 23.44 * kPi / 180;

struct SunPlace {
    double lat, lng; // the subsolar point, radians
};

SunPlace subsolar_point(GameSeconds t);
V3 sun_direction(GameSeconds t);

} // namespace ucbid::view
