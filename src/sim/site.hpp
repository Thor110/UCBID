// sim: the First Centre's stocks and flows (DESIGN.md §11.2 to §11.5; roadmap step 8).
//
// The site keeps its stocks (the yard's materials, the heat stored in the rock round the works, the
// heat it has put into the deep ocean, and running totals of what has flowed); the flows between them
// are worked out from the state at any moment (World::flows), constant between one event and the next,
// and integrated over each stretch of time exactly, in whole numbers, however long the stretch.
//
//   power   the legacy grid (2 GW, and 3 GW more for each tie), fed by the legacy uranium, to the works
//           camp and the digging; the digging takes what the grid has after the camp, so a pace the grid
//           cannot carry is held to one it can
//   heat    all that power, and the crew's own, leaves through the camp's cooling and the open pit to
//           the air, through the sea loops to the deep water, and what cannot leave warms the rock
//   spoil   the dug rock to the yard, by use (topsoil, aggregate, cement rock, road base, fill, waste)
//   works   each work's bill of materials, from the yard first and then the old cities' stock
//   waste   the crew's: the jars of organics to the compost printers (with the pit's topsoil), metals,
//           glass and polymers to the recycling centre, or, without one, all of it to be placed
#pragma once

#include "civic/works.hpp"

namespace ucbid::sim {

struct Site {
    civic::Tonnes yard{};        // what lies in the yard, by material
    i64 rock_heat_gj = 0;        // stored in the rock round the works, above what it held
    i64 ocean_heat_gj = 0;       // put into the deep ocean
    // running totals
    i64 energy_mwh = 0;          // delivered by the grid
    i64 fuel_t = 0;              // legacy uranium burned for it
    i64 heat_air_gj = 0, heat_sea_gj = 0, heat_rock_gj = 0;
    i64 jars_t = 0;              // organics brought to the jars
    i64 compost_t = 0;           // compost printed
    i64 recovered_t = 0;         // recovered by the recycling centre
    i64 shortfall_t = 0;         // of the works' bills, found nowhere
    i32 pit_radius_m = 0;        // the pit's mouth, once the first blast has opened it
    i32 rock_warned_k = 0;       // the last whole degree of the rock's warming the world warned of
    bool fuel_spent = false;     // the legacy uranium is gone, and the grid with it
    bool operator==(const Site&) const = default;
};

// The flows at a moment, all in watts or tonnes a year.
struct Flows {
    i64 supply_w = 0;      // the grid's
    i64 camp_w = 0;        // the works camp's
    i64 dig_w = 0;         // the digging's, its crew's included
    i64 demand_w = 0;
    i64 crew = 0;          // the camp and the dig
    i64 pace_asked = 0;    // the pit's pace as approved, while it is dug
    i64 pace = 0;          // and as the power allows
    i64 heat_w = 0;        // made at the site
    i64 air_w = 0, sea_w = 0; // what can leave, to the air and to the sea
    i64 to_air_w = 0, to_sea_w = 0, to_rock_w = 0;
    i64 rock_leak_w = 0;   // the stored heat spreading to the rock beyond
    i64 fuel_tpy = 0;
    i64 jars_tpy = 0;      // the crew's organics
    i64 printing_tpy = 0;  // what the compost printers can take
    i32 grid_ties = 0, sea_loops = 0, recycling = 0, printers = 0; // works in service
};

} // namespace ucbid::sim
