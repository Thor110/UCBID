// view: the First Centre's pit and its spoil heap, as shapes to draw (DESIGN.md §6, §9.6; roadmap step 6).
//
// The pit is drawn from its profile (gen/pit.hpp): faces and berms from the rim to the floor, turned
// about the centre, each coloured by its rock in the view the globe shows (the rock's own colour on the
// surface, the geological map's on the geology view, its temperature on the heat view, its provenance
// on the provenance view). Beside it, the spoil dug so far, in one heap at its angle of rest: the first
// lesson of §6, in sight.
//
// All of it is for drawing only: floating point, from the simulation's whole-number pit.
#pragma once

#include "gen/pit.hpp"
#include "view/look.hpp"
#include "view/mathf.hpp"

#include <vector>

namespace ucbid::view {

struct PitRing {
    double radius_km = 0, depth_km = 0;
    Rgb colour; // of the face or berm from the ring before down to this one
};

// A row of terrace blocks along a berm (§6; step 12): their massing, from the terrace grammar, standing
// against the face above. One block a segment, with a gap between: their tops and the fronts that face
// the pit's centre, lit warm where people live.
struct PitTerrace {
    double outer_km = 0, depth_km = 0; // the berm's outer edge and its level
    double deep_km = 0, height_km = 0; // the blocks' depth from the face, and their height
};

struct PitShape {
    V3 centre{1, 0, 0}, east{0, 1, 0}, north{0, 0, 1}; // the site, and the ground's directions there
    double rim_km = 5;           // the design's rim (drawn as the plan's footprint, dug or not)
    std::vector<PitRing> rings;  // the dug pit, rim to the floor's edge; empty while nothing is dug
    // the spoil heap, east of the pit
    double heap_offset_km = 0;   // from the pit's centre to the heap's
    double heap_base_km = 0, heap_top_km = 0, heap_height_km = 0;
    Rgb heap_colour;
    std::vector<PitTerrace> terraces; // the housing on the terrace levels in service
    u64 key = 0; // changes whenever any of the above does
};

// A point of the site: so far from the centre, at an angle from east towards north, so deep (negative:
// above the ground).
V3 pit_point(const PitShape& s, double radius_km, double angle, double depth_km);
V3 pit_point_at(const PitShape& s, double east_km, double north_km, double depth_km);

// The triangles to draw: each with its outward normal and its colour. `in_pit` marks those inside the
// rim, which the ground round the pit hides from a low camera (the renderer clips them to the rim).
struct PitTri {
    V3 p[3];
    V3 normal;
    Rgb colour;
    bool in_pit = false;
};
void pit_mesh(const PitShape& s, int segments, std::vector<PitTri>& out);

// A heap of loose spoil at its angle of rest, no higher than max_height_m: a cone, or once that high a
// flat-topped one.
struct HeapSize {
    double base_km = 0, top_km = 0, height_km = 0;
};
HeapSize heap_for(double loose_m3, double max_height_m = 120, double slope_deg = 37);

// The colour of a rock as it looks in daylight, for the surface view: its geological map colour, much
// greyed.
Rgb natural_rock_colour(gen::Rock rock);
// Rock temperature on the heat view: cool blue at 0 °C to red at the buildable limit and past it.
Rgb temperature_colour(double celsius);

} // namespace ucbid::view
