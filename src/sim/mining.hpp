// sim: ore deposits round the First Centre, and the mines that work them (DESIGN.md §11.3; the night's
// N10), and the works' upkeep that needs them (N7).
//
// The old cities' stock runs out: 4.4 t of steel a person, and every work must be renewed over and
// over, with only part of the old one recovered. Over geological time only the rock can supply what is
// lost, so the First Centre must mine.
//
// Deposits: drawn from the seed for the site, from the USGS's grade-tonnage models (Singer & Menzie
// 2010; Cox & Singer 1986): banded iron (median 230 Mt at 50% iron), porphyry copper (250 Mt at 0.44%
// copper), laterite bauxite (60 Mt at 45% alumina, 24% aluminium; only within 30° of the equator, where
// such weathering happens), carbonatite rare earths (40 Mt at 1.5%), sandstone uranium (5 Mt at
// 0.15%) and limestone for cement (500 Mt; 1.6 t of it to a tonne of cement); each log-normal about
// its median, so a few are giants. Within 60 km, at depths from the surface to 1,500 m. Known once the First Centre has a survey.
//
// A mine and its mill: 10 Mt of ore a year (a large mine today), 88% of the metal recovered, its
// tailings pasted back into the workings. Power: 30 kWh a tonne of ore to mine, crush and grind it,
// and to make the metal: 3.5 MWh a tonne of steel (hydrogen-reduced iron in arc furnaces), 3 MWh a
// tonne of copper, 15 MWh a tonne of aluminium (Bayer and Hall-Héroult), 25 MWh a tonne of rare earths,
// 1 MWh a tonne of uranium, 1 MWh a tonne of cement (its kiln). When a deposit is worked out the mine moves to the next of its metal; when
// there are none, to the common rock itself, at the crust's own abundances (5% iron, 8% aluminium, 60
// ppm copper, 150 ppm rare earths, 3 ppm uranium; and binders activated from the rock itself, 4%):
// ordinary rock is an ore of iron and aluminium, and a very poor one of the rest. A tenth of the waste
// rock is crushed for aggregate; the rest is pasted back.
//
// Upkeep: every work lasts so long (a geothermal plant's wells 30 years, a fission plant 60, the
// terraces' benches a century) and is then renewed for 60% of its first bill; of the old one, half is
// recovered without a recycling centre, 90% with one, 99% once recovery to 99% is researched. The
// rest is a steady draw, from the yard first (the mines' metal) and then the old cities' stock. What
// cannot be found is owed; the works' condition falls as the debt grows (to nothing at ten years of
// unmet upkeep), and with it what they give.
#pragma once

#include "civic/works.hpp"
#include "core/seed.hpp"
#include "core/types.hpp"

#include <vector>

namespace ucbid::sim {

struct Deposit {
    civic::Material metal = civic::Material::Steel; // what it yields (iron as steel)
    const char* kind = "";       // "banded iron"
    i64 ore_t = 0;               // the ore in it
    i64 grade_ppm = 0;           // the metal in the ore, in millionths
    i32 distance_km = 0;
    i32 depth_m = 0;
    bool operator==(const Deposit&) const = default;
};

// The deposits round a site, best first within each metal (by the metal in them).
std::vector<Deposit> deposits_for(Seed world, u8 site);
// The same at a site of any planet's table, at its latitude (micro-degrees).
std::vector<Deposit> deposits_for(Seed world, u8 site, i32 lat_udeg);
// The metal in a deposit.
i64 contained_t(const Deposit& d);
// The crust's own abundance of a metal, in millionths: ordinary rock as an ore.
i64 crustal_ppm(civic::Material metal);

constexpr i64 kMineOreTpy = 10'000'000;
constexpr i64 kMineRecoveryPct = 88;
constexpr i64 kMineKwhPerOreTonne = 30;
// The metals mines are put to, in the order a new mine takes them up.
constexpr civic::Material kMinedMetals[] = {civic::Material::Steel, civic::Material::Cement, civic::Material::Copper,
                                            civic::Material::Aluminium, civic::Material::RareEarths, civic::Material::Uranium};
constexpr i64 kWasteToAggregatePct = 10; // of the waste rock, crushed for aggregate; the rest pasted back
i64 processing_kwh_per_t(civic::Material metal);
// A mine's power at a grade, in watts: mining the ore and making the metal.
i64 mine_power_w(i64 grade_ppm, civic::Material metal);
// Its metal a year at a grade.
i64 mine_metal_tpy(i64 grade_ppm);

// Upkeep (N7): a work's service life, in years (0: it needs none), and what renewing it takes.
i32 service_life_years(civic::Work w);
constexpr i64 kRenewalPct = 60;
// Of a renewal, what must be found anew, in thousandths: what the recovery leaves.
i64 upkeep_new_permille(bool recycling_centre, bool researched_recovery);
// A work's upkeep a year, of a material, at that share found anew: its renewal bill over its life.
i64 upkeep_tpy(civic::Work w, civic::Material m, i64 new_permille);

} // namespace ucbid::sim
