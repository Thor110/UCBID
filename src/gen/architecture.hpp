// gen: the first buildings, grown by shape grammars in the style of §14 (DESIGN.md §13.4, §14;
// roadmap step 12).
//
// Three to begin with:
//   - the terrace block, the pit's housing (§6): a plinth of workshops on the berm, homes above it in
//     storeys stepped back from the face so each has a garden on the roof of the one below, lift cores
//     against the rock, a roof garden, light lines along the parapets;
//   - the hall, a cavern under a ribbed vault: the vault's bay and its columns as far apart as the rock
//     allows, the rock left showing where it is sound and sprayed concrete where it is not, a park
//     down the middle, a daylight well at the crown;
//   - the station, glass and steel (§14): two platforms behind glass screen doors either side of the
//     guideways, under a roof of glass on steel ribs.
// Warm lit glass where people live, cold glass where machines work. Each is its brief (its kind, its
// footprint, its height and the rock round it), its seed and these rules, and nothing more.
#pragma once

#include "gen/shapes.hpp"

#include <array>

namespace ucbid::gen {

enum class BuildingKind : u8 { Terrace, Hall, Station, Count };
constexpr usize kBuildingKinds = static_cast<usize>(BuildingKind::Count);
const char* building_kind_name(BuildingKind k); // "terrace block"

struct Brief {
    BuildingKind kind = BuildingKind::Terrace;
    i32 frontage_cm = 6000; // x: along its front (a hall's span; a station's width)
    i32 depth_cm = 2400;    // y: back from its front (a hall's or a station's length)
    i32 height_cm = 2150;   // z
    i32 rock_mpa = 150;     // the rock round it: its unconfined compressive strength
};
Brief default_brief(BuildingKind k);

// The dimensions the rules work in (§14), for the tests and the panels.
constexpr i32 kStoreyCm = 320;
constexpr i32 kPlinthCm = 450;
constexpr i32 kRoofCm = 100;     // the roof slab and its garden
constexpr i32 kTerraceStepCm = 240; // each storey set back from the one below
constexpr i32 kHomeBayCm = 650;
constexpr i32 kWingCm = 3000;       // a lift core every wing
constexpr i32 kPeoplePerTenHomes = 24;
// A hall's bay: as long as the rock allows its vault to span unpropped.
i32 hall_bay_cm(i32 rock_mpa);

Grammar grammar_for(const Brief& brief);
Building design_building(const Brief& brief, Seed seed, int lod = 1);

} // namespace ucbid::gen
