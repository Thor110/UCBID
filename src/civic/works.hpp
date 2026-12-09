// civic: what the works are made of and what they take (DESIGN.md §11.2 to §11.5; roadmap step 8).
//
// The catalogue the committees and the simulation share: the materials (§11.3: about fifteen kinds,
// with the spoil's own), each with the legacy stock a person's share of the old cities holds; the works
// that can be put to the committees besides the pit (a tie into the legacy grid, a heat loop to the
// sea, a recycling centre, a compost printer), each with its bill of materials, its build time and the
// committees it goes to; and the site's arithmetic: the power the digging takes, the crew it needs, the
// heat that leaves through the open pit, the warming of the rock and of the deep ocean.
//
// Figures, so they can be checked (all whole numbers):
//
//   - Digging (blasting, loading, hauling, crushing) takes 3 kWh a tonne; a worker moves 250,000 t a
//     year (the big open-pit mines of the 2020s manage about 50,000 with far less automation); the
//     works camp holds 1,000 people (planners, surveyors, the committees' staff) before a blast, and
//     each person draws 3 kW (homes, light, services) and gives off 100 W.
//   - The site starts tied to the legacy grid for 2 GW; each grid tie adds 3 GW. The legacy fleet's
//     fuel is the legacy uranium: 200 tonnes of natural uranium for every gigawatt-year delivered.
//   - Heat leaves the works camp's cooling at 100 MW, and the open pit at 25 W for every square metre
//     of its mouth (79 km² at 5 km radius: about 2 GW). Each heat loop to the sea takes 2 GW to the
//     deep water. What cannot leave goes into the rock round the works: 22 million GJ to warm it a
//     degree (some 10 km³ of granite), losing a fiftieth of its stored heat a year to the rock beyond.
//     The deep ocean takes 5 billion PJ a degree.
//   - Legacy stock a person (the in-use stocks of the 2020s, carried to 2126): 4.4 t of steel, 60 t of
//     concrete (recovered as aggregate), 50 kg of cement in store, 60 kg of copper, 125 kg of aluminium,
//     300 kg of glass, 900 kg of polymers (with the landfill), 0.6 kg of rare earths, 0.5 kg of lithium,
//     0.2 kg of uranium.
//   - The crew's waste a person a year: 120 kg of organics (the jars of §11.4), 25 kg of steel and 5 of
//     aluminium, 30 of glass, 40 of polymers. A recycling centre recovers 95% of the metals, 90% of the
//     glass and 60% of the polymers; a compost printer takes 20,000 t of jars a year and mixes each
//     tonne with a tonne of the pit's topsoil.
#pragma once

#include "core/time.hpp"

#include <array>
#include <span>
#include <string_view>

namespace ucbid::civic {

enum class Material : u8 {
    Steel, Cement, Aggregate, RoadBase, Fill, Topsoil, CementRock, Copper, Aluminium, Glass, Polymers,
    RareEarths, Lithium, Uranium, Organics, Compost, Waste, Count
};
constexpr usize kMaterialCount = static_cast<usize>(Material::Count);
using Tonnes = std::array<i64, kMaterialCount>;

struct MaterialInfo {
    std::string_view id;   // "steel"
    std::string_view name; // "steel"
    i64 legacy_g_per_person; // the old cities' stock of it, a person's share, in grams
};
const MaterialInfo& material_info(Material m);
inline usize index(Material m) { return static_cast<usize>(m); }

// The works that can be put to the committees.
enum class Work : u8 { Pit, GridTie, SeaLoop, Recycling, CompostPrinter, Count };
constexpr usize kWorks = static_cast<usize>(Work::Count);

struct WorkInfo {
    std::string_view id;   // "sea_loop"
    std::string_view name; // "a heat loop to the sea"
    std::string_view tag;  // "sea loop": short, for the events
    std::string_view what; // a line on what it does
    GameSeconds build_time;
    i32 most;              // how many the First Centre can have
    std::array<bool, 12> committees; // by starting_committees() index: the ones it goes to
    Tonnes bill;           // what it takes, drawn when the work begins
    i64 spoil_t;           // rock it digs (a tunnel's), to the yard when it is done
};
const WorkInfo& work_info(Work w);
// By id ("grid_tie"); Work::Count if there is none.
Work work_by_id(std::string_view id);
i64 bill_tonnes(Work w); // the bill, all of it

// The site's arithmetic (see above).
constexpr i64 kDigWhPerTonne = 3000;
constexpr i64 kTonnesPerWorkerYear = 250'000;
constexpr i64 kCampCrew = 1000;
constexpr i64 kWattsPerPerson = 3000;
constexpr i64 kHeatPerPerson = 100; // W
constexpr i64 kGridStartW = 2'000'000'000;
constexpr i64 kGridTieW = 3'000'000'000;
constexpr i64 kUraniumTonnesPerGWYear = 200;
constexpr i64 kCampCoolingW = 100'000'000;
constexpr i64 kPitCoolingWPerM2 = 25;
constexpr i64 kSeaLoopW = 2'000'000'000;
constexpr i64 kRockGJPerK = 22'000'000;
constexpr i64 kRockLeakYears = 50;
constexpr i64 kOceanPJPerK = 5'000'000'000;
constexpr i64 kPrinterTonnesPerYear = 20'000;

i64 dig_crew(i64 pace_tpy);  // the workers a pace takes
i64 dig_power_w(i64 pace_tpy); // the power digging at a pace takes, its crew's included
i64 dig_heat_w(i64 pace_tpy);  // and the heat it gives off: all its power, and its crew's own
// The fastest pace a power will carry (dig_power_w(pace) <= w), and a heat leave (dig_heat_w <= w).
i64 pace_for_power(i64 w);
i64 pace_for_heat(i64 w);
i64 pit_cooling_w(i32 radius_m); // the open pit's mouth, at kPitCoolingWPerM2
// The rock's warming, in thousandths of a degree, for some stored heat; and the excess heat that warms
// it at a rate in thousandths of a degree a year.
i64 rock_warming_mk(i64 heat_gj);
i64 rock_warming_mk_per_year(i64 excess_w);

// The site's figures when a proposal is put (the world works them out; they are kept with the
// proposal, so the teams read what the AI showed them).
struct SiteFigures {
    i64 supply_w = 0;     // the power the site can draw
    i64 demand_w = 0;     // already drawn: the camp and the works under way
    i64 rejection_w = 0;  // the heat that can leave: the camp's cooling, the open pit, the sea loops
    i64 heat_w = 0;       // the heat already made
    i64 rock_mk = 0;      // the rock's warming so far
    i64 uranium_t = 0;    // the legacy fuel left
    i64 yard_aggregate_t = 0;
    bool pit_open = false; // digging has begun: the pit's mouth is in rejection_w already
    bool operator==(const SiteFigures&) const = default;
};

} // namespace ucbid::civic
