// gen: the First Centre's pit (DESIGN.md §6, §13.3; roadmap step 6).
//
// The First Centre is a circular open pit about 5 km in radius, dug out of the rock bench by bench.
// Its design follows from the rock (§13.3): each layer of the site's geological column is cut in
// benches whose faces stand as steep as the rock is strong, with a berm at the foot of each so that
// the wall as a whole keeps the chosen overall slope (45° by default, §6). Soft ground (soil, sand,
// clay) can't stand steeper than its own angle, so it is cut back in low lifts without berms, at its
// own slope.
//
// The pit is a solid of revolution: a profile of faces and berms from the rim down to the floor,
// turned about the centre. Its volume, and the tonnes of each layer dug from it, are exact sums of
// frustums, worked in whole decimetres; so the volume to any depth, the depth for any tonnage and the
// spoil are the same on every system and can feed the simulation.
//
// The spoil (§6, "the first lesson"): what the dug rock becomes, by what it is: crushed strong rock
// is aggregate for the city's concrete; limestone and volcanic ash are cement rock; the rest road
// base and fill; the soil is kept for the farms; what has no use is waste, to be placed. Rock swells
// when it is broken, so the spoil takes more room than the hole it came from.
#pragma once

#include "civic/proposal.hpp"
#include "gen/geology.hpp"
#include "planet/grid.hpp"

#include <array>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace ucbid::gen {

struct PitSettings {
    i32 radius_m = 5000;   // at the rim (§6: about 5 km)
    i32 depth_m = 500;     // to the floor, as designed
    i32 overall_deg = 45;  // the wall's overall slope, rim to floor (§6)
};

// One bench: a face from its crest down to its toe, and the berm at its foot (none at the floor's
// edge, nor in soft ground). Radii and depths in decimetres; depths below the ground's surface.
struct Bench {
    i32 top_dm = 0, bottom_dm = 0;
    i32 crest_dm = 0, toe_dm = 0;
    i32 berm_dm = 0;
    i32 face_deg = 0;
    Rock rock = Rock::Granite;
    Provenance provenance = Provenance::Generated;
};

// The face angle and bench height the rock allows (§13.3): steeper and higher the stronger it is.
struct Cut {
    i32 face_deg;
    i32 bench_m;
};
Cut cut_for(Rock rock);

struct PitDesign {
    PitSettings settings;
    i32 depth_dm = 0;       // as reached: less than designed if the walls meet first
    i32 floor_radius_dm = 0;
    std::vector<Bench> benches; // from the rim down
    i64 volume_m3 = 0;          // dug out, all of it
    i64 tonnes = 0;
};

PitDesign design_pit(const Column& column, const PitSettings& settings = {});

// The wall's radius at a depth (within the design), in decimetres: on a berm's level, the berm's
// outer edge.
i32 wall_radius_dm(const PitDesign& pit, i32 depth_dm);
// The volume dug between two depths (decimetres, top < bottom, both within the design), in m³.
i64 volume_between_m3(const PitDesign& pit, i32 top_dm, i32 bottom_dm);
// The tonnes of rock dug to a depth.
i64 tonnes_to(const PitDesign& pit, const Column& column, i32 depth_dm);
// The depth, in decimetres, the pit reaches when this many tonnes have been dug (bench by bench from
// the top down): the deepest whole decimetre not past it.
i32 depth_for_tonnes(const PitDesign& pit, const Column& column, i64 tonnes);
// How deep the pit is dug at a distance from its centre, when dug to `dug_dm`: 0 outside the rim.
i32 dug_depth_at_dm(const PitDesign& pit, i32 dug_dm, i64 radius_dm);

// The profile of the pit dug to a depth, rim to floor: (radius, depth) in decimetres, ending at the
// floor's edge. Empty when nothing is dug.
struct ProfilePoint {
    i32 radius_dm = 0, depth_dm = 0;
    Rock rock = Rock::Granite; // of the face or berm that ends here
    Provenance provenance = Provenance::Generated;
};
std::vector<ProfilePoint> pit_profile(const PitDesign& pit, i32 dug_dm);

enum class SpoilUse : u8 { Topsoil, Aggregate, CementRock, RoadBase, Fill, Waste, Count };
const char* spoil_use_name(SpoilUse use); // "aggregate for concrete"

struct Spoil {
    std::array<i64, static_cast<usize>(SpoilUse::Count)> tonnes{};
    i64 bank_m3 = 0;  // in the ground, before it was dug
    i64 loose_m3 = 0; // broken: the room it takes in heaps
    i64 total_tonnes() const;
};
// What the rock dug to a depth becomes.
Spoil pit_spoil(const PitDesign& pit, const Column& column, i32 depth_dm);

// The design a draft asks for (civic/proposal.hpp), and the AI's figures for it, to put before the
// committees (roadmap step 7): the tonnes, the spoil, the tonnes at every 100 m down to 1,000 m (or the
// floor), the weakest rock the walls are cut in and how well it is known.
PitSettings settings_of(const civic::PitDraft& draft);
civic::PitFacts pit_facts(const Column& column, const civic::PitDraft& draft);

// The First Centre: where (§6.1: Easy, the default, Kymenlaakso in southern Finland, at the OLAP grid's
// first quad station; since step 9, wherever the opening debate chose, civic/sites.hpp), the column
// beneath and the pit's design. The site is fixed by its block cell (resolution 9), so no floating point
// decides it.
inline constexpr const char* kFirstCentreCell = "8911262eda7ffff"; // 60.876° N, 26.416° E
struct FirstCentre {
    planet::CellId cell = planet::kNoCell; // the block at the pit's centre
    u32 anchor_index = 0;
    Column column;
    PitDesign design;
};
// `cell`: the site's block (civic::SiteInfo::cell); Kymenlaakso's unless another site was chosen.
std::optional<FirstCentre> first_centre(const Geology& geology, const planet::Grid& grid,
                                        const PitSettings& settings = {}, std::string_view cell = kFirstCentreCell);

} // namespace ucbid::gen
