// gen: caverns and tunnels, and the support the rock asks of them (the night's N9; DESIGN.md §13.3).
//
// From the rock mass (gen/rockmass.hpp), the Q-system's design (Barton, Lien & Lunde 1974; Grimstad &
// Barton 1993; Barton 2002; NGI's handbook, 2015):
//
//   - The excavation support ratio, ESR, by what the opening is for: 1.6 for a water tunnel or a mine's
//     permanent drive, 1.3 for a store or a minor tunnel, 1.0 for a main line or a power station, 0.8
//     for where people gather: homes, halls, stations, factories.
//   - The equivalent dimension De = span / ESR, and the largest span that needs no support, 2 ESR Q^0.4.
//   - The bolts: their length 2 + 0.15 B / ESR in the roof (and H in the walls), their spacing from Q
//     (2.5 m in very good rock, 1 m in exceptionally poor), and sprayed fibre-reinforced concrete
//     thickening as Q falls and the span grows (none in good rock at small spans; 25 cm, with ribs of
//     reinforced concrete, in the worst). Below Q of 0.01, or where the rock squeezes, a cast
//     concrete lining. Rock salt creeps: it is bolted and trimmed as it closes, as salt mines are.
//   - The roof's support pressure, P = 200 Q^(-1/3) / Jr (Jr 1.5), kPa.
//   - The widest span that can be held with the heaviest support the chart gives: about 25 Q^0.35 times
//     ESR (the Gjøvik hall: 61 m in gneiss of Q about 20). [My fit to the chart's envelope.]
//   - A section: an arched roof (a half-circle over the span) on vertical walls; what is dug a metre of
//     its length, and the steel and cement its support takes (25 mm bars, 3.85 kg a metre; shotcrete at
//     400 kg of cement a cubic metre; a lining 40 cm thick).
#pragma once

#include "gen/rockmass.hpp"

namespace ucbid::gen {

enum class Opening : u8 { MineDrive, Store, MainLine, Hall, Count };
const char* opening_name(Opening o); // "hall"
i32 esr_tenths(Opening o);

struct Support {
    i32 span_dm = 0, height_dm = 0;
    i32 esr_tenths = 10;
    i32 de_dm = 0;                // span / ESR
    i32 unsupported_dm = 0;       // the largest span that stands without support
    i32 most_dm = 0;              // the widest the rock will take, supported
    bool feasible = true;         // span ≤ most
    bool unsupported = false;     // none needed
    i32 bolt_roof_dm = 0, bolt_wall_dm = 0;
    i32 bolt_spacing_cm = 0;      // 0: spot bolts only
    i32 shotcrete_mm = 0;
    bool lining = false;          // cast concrete
    i32 pressure_kpa = 0;         // on the roof
    // a metre of it
    i64 dug_m3_milli = 0;         // thousandths of a cubic metre
    i64 dug_kg = 0;
    i64 steel_kg = 0;
    i64 cement_kg = 0;
    std::string category;         // the Q-chart's words: "spot bolting", "systematic bolting and 50 mm of shotcrete"
};

// The support of an opening of `span_dm` × `height_dm` in that rock mass.
Support design_support(const RockMass& rock, Opening o, i32 span_dm, i32 height_dm);

} // namespace ucbid::gen
