// civic: what the works are made of and what they take (DESIGN.md §11.2 to §11.5; roadmap steps 8, 9).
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
//   - Since step 9, the tutorial's works (§6.2): a survey of the site and its aquifer (a year); a
//     placing of the spoil (a year: then 3 billion t a year of waste and fill laid on the worked
//     ground); terrace levels (two years each: the benches of 100 m of the pit's wall, with 10,000 t of
//     compost for their farms' soil); waterworks (a year and a half, dearer where water is scarce); air
//     plants (a year); roof stages (five years, four of them, each over a quarter of the pit's mouth and
//     each closing a quarter of the heat the open pit lets out); and the first tunnel (three years,
//     10 km from the pit's floor, 2.16 Mt of spoil). A sea loop's tunnel runs as far as the site is from
//     the coast (civic/sites.hpp): its bill and spoil scale with it, and it takes a year and a year for
//     every 10 km.
//   - Since step 11, the ring lines (§13.2, §15.1): the maglev along the OLAP grid's rings, an arc from
//     one station to the next at a time (35 to 55 degrees of the ring: 3,900 to 6,100 km). Twin bores
//     of 9.5 m, 380 t of rock a metre; the guideway, its linings and power: 1,200 t of steel a km,
//     4,000 of cement, 24,000 of aggregate, 40 of copper, 30 of aluminium, 20 of polymers and half a
//     tonne of rare earths for the linear motors. A tunnel boring machine advances 20 m a day (7.3 km
//     a year). On land the line is bored from shafts every 50 km, two headings from each, so any
//     length takes the same 3.4 years; under the sea it can only be bored from the shores, so the
//     longest stretch of sea, bored from both ends, sets the time. Then two years to fit it out. Its
//     spoil is placed along the line, not brought to the First Centre's yard.
//   - Since step 14, the First Centre's own power: a deep geothermal plant, an enhanced geothermal system
//     of the kind first proved in the 2020s, its wells 5 km down into rock at 150 to 200 degrees, water
//     sent down one well and brought up hot through another, a binary-cycle plant and its own cooling
//     towers. 1 GW, for as long as the rock stays hot (the game's horizon is far shorter than the time a
//     field takes to cool for good, if it is rested and its wells moved), with no fuel; its towers carry
//     its own waste heat away, so the site takes only the heat of what its power is used for. Six years
//     to build, eight at most; its wells bring up 20,000 t of rock. The legacy grid's fuel is drawn only
//     for what the geothermal plants cannot give.
#pragma once

#include "civic/sites.hpp"
#include "core/time.hpp"

#include <array>
#include <span>
#include <string>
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

// The works that can be put to the committees: the pit and what keeps it going (step 8), and the rest
// of the tutorial's works (step 9, §6.2): the survey, the spoil's placing, the terraces, the waterworks
// and air plants, the roof's stages and the first tunnel.
enum class Work : u8 {
    Pit, GridTie, SeaLoop, Recycling, CompostPrinter,
    Survey, Placing, Terraces, Waterworks, AirPlant, Roof, Tunnel, RingLine, Geothermal, Fission, Fusion, Mine, ReliefCity, TrainingCentre,
    Accelerator, FlywheelHall, Asteroid, ColonyShip, Count // the far end-game's (roadmap 16, §15)
};
constexpr usize kWorks = static_cast<usize>(Work::Count);

struct WorkInfo {
    std::string_view id;   // "sea_loop"
    std::string_view name; // "a heat loop to the sea"
    std::string_view tag;  // "sea loop": short, for the events
    std::string_view what; // a line on what it does
    GameSeconds build_time;
    i32 most;              // how many the First Centre can have
    std::array<bool, 12> committees; // by starting_committees() index: the ones it goes to
    Tonnes bill;           // what it takes, drawn when the work begins (at Kymenlaakso: see work_bill)
    i64 spoil_t;           // rock it digs (a tunnel's), to the yard when it is done
};
const WorkInfo& work_info(Work w);
// By id ("grid_tie"); Work::Count if there is none.
Work work_by_id(std::string_view id);
i64 bill_tonnes(const Tonnes& bill); // the bill, all of it
i64 bill_tonnes(Work w);

// A work as it would be built at a site (civic/sites.hpp): the sea loop's tunnel is as long as the way
// to the coast, its bill, spoil and time in proportion; the waterworks' bill grows as the water is
// scarcer. The rest are the same everywhere.
struct SiteInfo;
struct WorkAtSite {
    Tonnes bill{};
    GameSeconds build_time = 0;
    i64 spoil_t = 0;
};
WorkAtSite work_at(Work w, const SiteInfo& site);

// A ring line (step 11): the arc of the OLAP grid it runs along, and the AI's figures for it, worked out
// from the Earth anchor by gen::track_for. They are kept with the proposal and in the log, so the log
// replays without the anchor.
struct LineFacts {
    u8 arc = 0;            // into olap::arcs()
    u8 from = 0, to = 0;   // the stations it runs between, bored from `from`
    i64 length_m = 0;
    i64 land_m = 0, sea_m = 0;
    i64 longest_sea_m = 0; // the longest stretch of it under the sea
    i32 deepest_m = 0, highest_m = 0; // the guideway's level against the sea's, at its lowest and highest
    i32 grade_pm = 0;      // its steepest gradient, per mille
    i32 stops = 0;         // ordinary stations along it, where it is under land
    bool operator==(const LineFacts&) const = default;
};
// "arc=3 from=4 to=9 length=5000000 ...", and back.
std::string line_to_text(const LineFacts& f);
bool line_from_text(std::string_view text, LineFacts& f);
// What it takes to build: its bill, its time and its spoil.
WorkAtSite line_work(const LineFacts& f);

constexpr i64 kLineSpoilTPerM = 380;      // twin bores of 9.5 m
constexpr i64 kBoreMPerYear = 7'300;      // a tunnel boring machine: 20 m a day
constexpr i64 kLineHeadingM = 50'000;     // a shaft every 50 km on land, two headings from each
constexpr GameSeconds kLineFitOut = 2 * kYear;
constexpr i32 kLineCoverM = 100;          // the guideway at least this far beneath the ground or the sea floor
constexpr i32 kLineGradePm = 40;          // and never steeper than 4%
constexpr i64 kLineStopEveryM = 80'000;   // an ordinary station every 80 km under land

// The site's arithmetic (see above).
constexpr i64 kDigWhPerTonne = 3000;
constexpr i64 kTonnesPerWorkerYear = 250'000;
constexpr i64 kCampCrew = 1000;
constexpr i64 kWattsPerPerson = 3000;
constexpr i64 kHeatPerPerson = 100; // W
constexpr i64 kGridStartW = 2'000'000'000;
constexpr i64 kGridTieW = 3'000'000'000;
constexpr i64 kGeothermalW = 1'000'000'000; // a deep geothermal plant's (step 14)
// Power of its own (the night's N6): a fission plant of 1.1 GW (a pressurised-water reactor's), burning
// 200 t of natural uranium a GW-year, or 3.3 t once fast breeders are researched (sixty times the
// energy from the same uranium); a fusion plant of 1 GW once fusion is researched, its fuel deuterium
// from water and tritium bred from lithium, a few hundred kilograms a year.
constexpr i64 kFissionW = 1'100'000'000;
constexpr i64 kFusionW = 1'000'000'000;
constexpr i64 kBreederTonnesPerGWYearTenths = 33; // 3.3 t
constexpr i64 kUraniumTonnesPerGWYear = 200;
constexpr i64 kCampCoolingW = 100'000'000;
constexpr i64 kPitCoolingWPerM2 = 25;
constexpr i64 kSeaLoopW = 2'000'000'000;
constexpr i64 kRockGJPerK = 22'000'000;
constexpr i64 kRockLeakYears = 50;
constexpr i64 kOceanPJPerK = 5'000'000'000;
constexpr i64 kPrinterTonnesPerYear = 20'000;
// The tutorial's works (step 9): each terrace level (the benches of 100 m of the pit's wall) and each
// roofed quarter of the pit gives homes, workshops and farms for 25,000 people; each waterworks and each
// air plant serves 100,000; an air plant takes 100 W a person served. The farms take 50 kg of compost a
// person a year to build their soil. A placing lays 3 billion tonnes of fill and waste a year. The first
// people move in 5,000 at a time, a month apart, while there is room for them and all that keeps them.
constexpr i64 kHomesPerTerrace = 25'000;
constexpr i64 kHomesPerRoof = 25'000;
constexpr i32 kTerraceEveryM = 100;
constexpr i64 kServedPerPlant = 100'000;
constexpr i64 kAirWPerPerson = 100;
constexpr i64 kCompostKgPerPerson = 50;
constexpr i64 kPlacingTonnesPerYear = 3'000'000'000;
constexpr i64 kArrivalParty = 5'000;
constexpr GameSeconds kArrivalGap = 30 * kDay;
constexpr i32 kRoofStages = 4;
// The first population the tutorial asks the First Centre to sustain on its own loops (§6.2.9).
constexpr i64 kFirstPopulation = 50'000;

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
    // since step 9
    u8 site = 0;             // where the First Centre is (civic/sites.hpp)
    SiteInfo where;          // and that site's own figures, from the world's table (random planets have their own)
    bool surveyed = false;   // a survey is in service
    i64 unplaced_t = 0;      // fill and waste in the yard
    i32 placings = 0;        // in service, or open
    i32 terraces = 0;        // in service
    i32 terraces_open = 0;   // dug far enough for, and not yet fitted out
    i32 roofs = 0;           // in service
    i32 life = 0;            // waterworks and air plants in service or open
    i64 residents = 0;
    bool operator==(const SiteFigures&) const = default;
};

} // namespace ucbid::civic
