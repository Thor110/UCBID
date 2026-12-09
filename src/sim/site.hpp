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
//   waste   the crew's and the people's: the jars of organics to the compost printers (with the pit's
//           topsoil), metals, glass and polymers to the recycling centre, or, without one, all of it to
//           be placed; a placing lays the fill and the waste on the worked-out ground
//   people  (step 9) the First Centre's own: they move in, a party a month, while there are homes on
//           the terraces and under the roof, water, air, food from the terraces' farms (their soil the
//           printers' compost) and power for them all; they leave when any of it fails. The site's
//           place (civic/sites.hpp) sets the grid on its doorstep, the air's cooling and the water's cost
#pragma once

#include "civic/works.hpp"
#include "sim/people.hpp"

#include <array>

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
    // since step 9
    i64 placed_t = 0;            // fill and waste laid by the placings
    i64 residents = 0;           // the First Centre's people
    i64 moved_in = 0, moved_out = 0; // running totals
    i64 farmed_t = 0;            // compost the farms have taken
    i64 hungry_t = 0;            // and what they wanted and did not find
    GameSeconds next_arrival = 0;   // the next party may move in no sooner
    GameSeconds next_reckoning = -1; // when the people are next reckoned with by themselves, or -1
    GameSeconds sustained_at = -1;  // when it first sustained its first population on its own loops
    // what each steady flow has run up below its next whole unit, so that its totals are the same
    // however finely the time is stepped (World::integrate's Carry names the slots)
    std::array<i64, 20> carry{};
    // since step 10
    Cohorts cohorts;             // the residents', by age
    // since step 11
    i64 line_spoil_t = 0;        // the ring lines' spoil, placed along them
    GameSeconds round_at = -1;   // when the first line round the planet was complete
    // since the night's N6
    i64 sea_uranium_t = 0;       // uranium taken from the sea, once researched
    bool operator==(const Site&) const = default;
};

// What the First Centre can keep its people with, each in people.
struct Keeps {
    i64 homes = 0, water = 0, air = 0, food = 0, power = 0;
    i64 least() const;
    const char* short_of() const; // what the least is: "homes", "water"...
};

// The flows at a moment, all in watts or tonnes a year.
struct Flows {
    i64 supply_w = 0;      // the grid's and the geothermal plants'
    i64 own_w = 0;         // of which the geothermal plants' (step 14): no fuel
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
    // since step 9
    i64 residents = 0;
    i64 life_w = 0;        // the people's: their homes, their water and their air
    i64 farms_tpy = 0;     // the compost the terraces' farms take
    i64 placing_tpy = 0;   // what the placings can lay
    Keeps keeps;
    i32 surveys = 0, placings = 0, terraces = 0, waterworks = 0, air_plants = 0, roofs = 0, tunnels = 0;
    i32 geothermal = 0; // since step 14
    // food (the night's N4)
    i64 sun_fed = 0;       // the people the sunlit benches feed
    i64 food_w = 0;        // what the rest's food takes, of life_w
    // power of its own (the night's N6)
    i32 fission = 0, fusion = 0;
    i64 fission_w = 0;     // what the fission plants give, while they have fuel
    i64 free_w = 0;        // what needs no uranium: the geothermal and fusion plants
    // mines and upkeep (the night's N7 and N10)
    i64 mines_w = 0;       // the mines' power, as far as there is power for them
    i64 mines_share = 0;   // thousandths of their full work
    i64 condition = 1000;  // the works', thousandths
};

} // namespace ucbid::sim
