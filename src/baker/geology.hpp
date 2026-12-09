// baker: the anchor's geological layers (roadmap step 5): the rock at the surface from GLiM, and the
// plates and their boundaries from PB2002.
#pragma once

#include "planet/earth.hpp"
#include "planet/grid.hpp"

#include <functional>
#include <span>
#include <string>
#include <vector>

namespace ucbid::baker {

using Log = std::function<void(const std::string&)>;

// GLiM's 0.5-degree grid (an ESRI ASCII grid, as its zip holds it).
struct AsciiGrid {
    u32 cols = 0, rows = 0;
    double west = 0, south = 0, cell = 0; // degrees
    i32 nodata = -9999;
    std::vector<i32> values; // row by row from the north
    std::string error;

    // The value of the pixel holding a point (degrees), or nodata.
    i32 at(double lng, double lat) const;
    i32 pixel(i64 col, i64 row) const; // wrapping round in longitude; nodata past the poles
    void locate(double lng, double lat, i64& col, i64& row) const;
};
AsciiGrid read_ascii_grid(std::span<const u8> text);

// Each land cell's rock from GLiM: its centre's pixel, or else the commonest class among the nearest
// pixels that have one (marked inferred). Fills e.rock; needs e.land.
void bake_rock(planet::Earth& e, const std::vector<planet::CellId>& cells, const planet::Grid& grid,
               const AsciiGrid& glim, const Log& log);

// The plates and their boundary steps from PB2002's GeoJSON (fraxen/tectonicplates): fills e.plates,
// e.boundaries, e.plate, e.edge, e.edge_km, e.ridge, e.ridge_km and e.island. Needs e.land and e.elevation (a
// ridge's reach goes only through the sea). False with the reason in error if the files don't read.
bool bake_plates(planet::Earth& e, const std::vector<planet::CellId>& cells, const planet::Grid& grid,
                 std::span<const u8> plates_json, std::span<const u8> steps_json, unsigned threads, const Log& log,
                 std::string& error);

} // namespace ucbid::baker
