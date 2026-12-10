// gen: a whole planet's surface from a seed, for the random planets (DESIGN.md §10.2; roadmap 15).
//
// A random planet goes through the same pipeline as the Earth: this makes it the same thing the baker
// makes from the real datasets, a planet::Earth, cell by cell at a resolution of the grid, so that the
// geology, the globe's look, the ring lines' routes and everything else read it as they read the
// Earth. Nothing else in the game needs to know whether the planet was measured or generated.
//
// How it is made, as plate tectonics makes a surface:
//
//   1. continental crust: cratons grown from seeds over the grid until they cover the share of the
//      surface the planet's sea leaves dry, and a little more for the shelves; some seeds at OLAP
//      stations, so the grid has land stations to begin from, as the Earth's orientation was chosen to;
//   2. plates: a dozen or so (more on a more active planet), grown from seeds at random speeds, each
//      turning about its own pole at 20 to 100 mm a year;
//   3. boundaries: where neighbouring cells are on different plates, classed by how the plates move
//      there (closing, opening or sliding past) and the crust on either side, in PB2002's classes:
//      spreading ridges, rifts, subduction zones, collisions and transforms;
//   4. heights: the sea floor deepening with its age away from the ridges (2.6 km plus 350 m times the
//      square root of the age in millions of years, Parsons & Sclater 1977); the continents' shelves
//      and slopes; mountains where continents collide, ranges and arcs above subduction zones and
//      trenches beside them, rift valleys; and noise at every scale from the grid's own hierarchy;
//   5. the sea: its level set so that the planet's share of the surface is under it;
//   6. rock at the surface, in GLiM's classes, from all of that and the climate (ice where the year's
//      mean is far below freezing), the islands of oceanic crust, the continents, and countries and
//      regions grown over the land, each named in a naming tradition of its own.
//
// Determinism: everything is grown over the grid's topology, which is exact, with whole numbers. The
// only geometry used is each cell's centre, rounded to metres, for its latitude (to the whole degree,
// as the baker stores it) and the plates' motions; floating point differs between systems only in its
// last bits, so neither can change unless a value falls within a hair of a boundary.
#pragma once

#include "civic/sites.hpp"
#include "core/seed.hpp"
#include "gen/star.hpp"
#include "planet/earth.hpp"

#include <vector>

namespace ucbid::gen {

// The Earth-format surface of a random planet. Resolution 5 is the anchor's; lower ones are quicker (for
// the tests).
planet::Earth generate_earth(const planet::Grid& grid, Seed seed, const PlanetParams& params, int resolution = 5);

// The code a generated country carries: "#", then its naming tradition's number, then its own
// ("#07-12"); tradition_of() reads the tradition back from it.
std::string generated_country_code(u8 tradition, usize country);

// The OLAP stations on land, in the default orientation: their numbers, and the anchor cell each is in.
struct LandStation {
    u8 station;
    u32 index;
};
std::vector<LandStation> land_stations(const planet::EarthMap& map);

// The sites a generated planet's land stations give the opening debate (civic/sites.hpp), each with its
// figures read from the ground and the climate there: how far the sea is (through the land), the water
// (dry in the subtropical belts and far inland, plentiful by the sea, in the wet tropics and the mid
// latitudes), how much heat the air takes (by the year's mean temperature there), the old grid left
// (from the seed), earthquakes (within 250 km of a plate boundary that is not a spreading ridge), the
// rainforest (wet, hot and near the equator), and the rock. The easiest first; difficulties from Easy to
// Very hard by a sum of those.
civic::SiteTable planet_sites(const planet::EarthMap& map, const PlanetParams& params, Seed seed);

} // namespace ucbid::gen
