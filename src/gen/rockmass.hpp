// gen: the rock mass round an opening, and the stresses in it (the night's N8; DESIGN.md §13.3).
//
// A column gives the rock at every depth and its intact strength. What decides how a tunnel or a hall
// stands is the rock *mass*: the intact rock cut by its joints. This rates it the ways the profession
// does, from the rock and seeded joint sets:
//
//   - RMR, Bieniawski's Rock Mass Rating (1989): the intact strength, RQD (the share of a core in sticks
//     of 10 cm and more), the joints' spacing and condition, the water, and an adjustment for the joints'
//     orientation (fair, for an opening whose line is not yet chosen). Five classes, very good to very
//     poor, each with its stand-up time: how long an unsupported span stands.
//   - GSI, Hoek's Geological Strength Index: RMR89 dry and unadjusted, less 5.
//   - Q, Barton's (1974; 2002): from RMR by Bieniawski's fit, RMR = 9 ln Q + 44, and then divided by the
//     stress reduction factor (SRF) the stresses round the opening give.
//   - The stresses: vertical, the weight of everything above (and the sea); horizontal, Sheorey's (1994)
//     ratio k = 0.25 + 7 Eh (0.001 + 1/z), from the rock's stiffness, high near the surface and falling
//     towards about 1 at depth, as the world's measurements do; varied ±20% by a seed.
//   - The rock mass's modulus (Hoek & Diederichs 2006) and its global strength (Hoek, Carranza-Torres
//     & Corkum 2002, with a = 0.5): what its walls can carry.
//   - Its behaviour: sound; blocky (wedges fall unless bolted); weak (it ravels); spalling and rockburst
//     where the stress at an opening's wall (3σ1 − σ3, Kirsch) passes 0.5 and 0.65 of the intact strength
//     in brittle rock (Barton 2002's SRF table; the damage starts at 0.4, Martin et al. 1999);
//     squeezing where the wall would close by more than 1% (Hoek & Marinos 2000: 0.2% × (σcm/p0)^−2);
//     creep in rock salt and ice.
//
// The joints are drawn from the column's own seed, layer by layer: the same in every run. They close
// with depth (fewer, tighter, fresher), and the top 30 m are weathered. Whole-number arithmetic only.
#pragma once

#include "gen/geology.hpp"

namespace ucbid::gen {

enum class Behaviour : u8 { Ground, Sound, Blocky, Weak, Spalling, Rockburst, Squeezing, Creep, Count };
const char* behaviour_name(Behaviour b);  // "spalling"
const char* behaviour_about(Behaviour b); // a line for the panels

struct RockMass {
    Rock rock = Rock::Gneiss;
    i32 depth_m = 0;
    bool rock_mass = true;    // false in soil, sand, sediment and ice: dug, not bored, and not rated
    i32 ucs_mpa = 0;          // intact strength, σci
    i32 rqd_pct = 0;
    i32 spacing_mm = 0;       // between joints
    i32 condition = 0;        // RMR's rating of the joints' condition, 0–30
    i32 water = 0;            // RMR's rating of the water, 0–15
    i32 rmr = 0;              // 0–100, with the orientation adjustment
    u8 rmr_class = 3;         // 1 very good … 5 very poor
    i32 gsi = 0;
    i64 q_milli = 0;          // Barton's Q, thousandths, with the stresses' SRF
    i32 srf_tenths = 10;
    i32 sv_kpa = 0;           // vertical stress
    i32 sh_kpa = 0;           // horizontal stress (the greater)
    i32 ei_mpa = 0;           // intact modulus
    i32 em_mpa = 0;           // rock mass modulus
    i32 cm_kpa = 0;           // rock mass strength, global
    i32 closure_ppm = 0;      // the closure of an unsupported tunnel's wall (squeezing), millionths of its radius
    Behaviour behaviour = Behaviour::Sound;
};

const char* rmr_class_name(u8 c); // "good"
// Bieniawski's stand-up time for a class: its span, and how long it stands unsupported, in hours.
struct StandUp {
    i32 span_dm;
    i64 hours;
};
StandUp stand_up(u8 rmr_class);

// The rock mass at a depth below the column's top; `seed` the cell's own (ColumnSeeds::cell).
RockMass rock_mass_at(const Column& column, Seed seed, i32 depth_m);
// The vertical stress at a depth, kPa: the weight of the sea and the layers above.
i32 vertical_stress_kpa(const Column& column, i32 depth_m);

} // namespace ucbid::gen
