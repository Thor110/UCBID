// gen: the maglev lines along the OLAP grid's rings (DESIGN.md §13.2, §15.1; roadmap step 11).
//
// A ring line runs along a ring of the OLAP grid from one station to the next: a great circle, so it
// never bends but with the Earth. Its track is worked out from the Earth anchor every 5 km along it:
// the ground (or the sea floor) beneath it, whether it is under land or sea, and the guideway's level,
// at least 100 m beneath the ground or the sea floor and never steeper than 4%: the highest level that
// keeps both, which is the lower envelope of the ground less its cover, widened by the gradient (two
// passes, one each way). Where it is under land, an ordinary station every 80 km, one at least on any
// stretch of 20 km or more. Its figures (civic::LineFacts) are what the AI puts to the committees.
//
// The places along it come from the grid's own whole-number geometry (olap::Layout); only the lookup
// of the anchor cell under each goes through the hexagon grid's floating point, as the baker's does,
// and the figures are kept in the log, so nothing kept depends on it.
#pragma once

#include "civic/works.hpp"
#include "core/trig.hpp"
#include "olap/grid.hpp"
#include "planet/earth.hpp"

#include <vector>

namespace ucbid::gen {

constexpr i64 kTrackStepM = 5'000;
constexpr i64 kStopRunM = 20'000; // the shortest stretch under land that has a station

struct TrackPoint {
    i64 along_m = 0;
    LatLngNd at;
    i32 ground_m = 0; // the ground's height, or the sea floor's (negative)
    bool land = false;
    i32 level_m = 0;  // the guideway's
};

struct Track {
    civic::LineFacts facts;
    std::vector<TrackPoint> points; // from `from` to `to`
    std::vector<i64> stops_m;       // its ordinary stations, along it
};

// The line along `arc` (olap::arcs()) bored from station `from` (one of its two ends).
Track track_for(u8 arc, u8 from, const planet::EarthMap& earth, const olap::Layout& layout);

} // namespace ucbid::gen
