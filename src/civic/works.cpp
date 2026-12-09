// civic: the materials, the works and the site's arithmetic (see works.hpp).
#include "civic/works.hpp"

#include "civic/sites.hpp"
#include "core/fixed.hpp"

namespace ucbid::civic {

namespace {

using M = Material;

constexpr std::array<MaterialInfo, kMaterialCount> kMaterialList{{
    {"steel", "steel", 4'400'000},
    {"cement", "cement", 50'000},
    {"aggregate", "aggregate", 60'000'000},
    {"road_base", "road base", 0},
    {"fill", "fill", 0},
    {"topsoil", "topsoil", 0},
    {"cement_rock", "cement rock", 0},
    {"copper", "copper", 60'000},
    {"aluminium", "aluminium", 125'000},
    {"glass", "glass", 300'000},
    {"polymers", "polymers", 900'000},
    {"rare_earths", "rare earths", 600},
    {"lithium", "lithium", 500},
    {"uranium", "uranium", 200},
    {"organics", "organics (the jars)", 0},
    {"compost", "compost", 0},
    {"waste", "waste, to be placed", 0},
}};

constexpr Tonnes bill(std::initializer_list<std::pair<M, i64>> items) {
    Tonnes t{};
    for (const auto& [m, n] : items) t[static_cast<usize>(m)] = n;
    return t;
}

// committees by starting_committees() index: 0 Excavation, 1 Transport, 2 Habitat, 3 Energy & Heat,
// 4 Water & Atmosphere, 6 Materials, 9 Ecology & Surface
constexpr std::array<bool, 12> on(std::initializer_list<int> committees) {
    std::array<bool, 12> c{};
    for (int i : committees) c[static_cast<usize>(i)] = true;
    return c;
}

const std::array<WorkInfo, kWorks> kWorkList{{
    {"pit", "the First Centre's pit", "pit", "the pit itself: its depth, its walls, its pace", 0, 1, on({0, 3, 4, 6, 9}), {}, 0},
    {"grid_tie", "a tie into the legacy grid", "grid tie",
     "3 GW more from the old plants: a line and a substation from the legacy grid, fed by its fuel", 2 * kYear, 4,
     on({3, 6}),
     bill({{M::Steel, 30'000}, {M::Cement, 20'000}, {M::Aggregate, 150'000}, {M::RoadBase, 50'000}, {M::Copper, 2'000},
           {M::Aluminium, 10'000}, {M::Glass, 500}, {M::Polymers, 1'000}}),
     0},
    {"sea_loop", "a heat loop to the sea", "sea loop",
     "2 GW of heat to the deep water: a tunnel to the coast, pipes and exchangers beyond the shallows", 4 * kYear, 3,
     on({0, 3, 6}),
     bill({{M::Steel, 60'000}, {M::Cement, 150'000}, {M::Aggregate, 900'000}, {M::Copper, 5'000}, {M::Polymers, 3'000}}),
     4'860'000},
    {"recycling", "a recycling centre", "recycling centre",
     "the street recycling centre of the OLAP Initiative: the camp's metals, glass and polymers back into stock", kYear, 1,
     on({6}),
     bill({{M::Steel, 5'000}, {M::Cement, 8'000}, {M::Aggregate, 50'000}, {M::Copper, 200}, {M::Aluminium, 300},
           {M::Glass, 200}, {M::Polymers, 500}, {M::RareEarths, 2}}),
     0},
    {"compost_printer", "a compost printer", "compost printer",
     "the jars of what is otherwise thrown away, mixed with the pit's topsoil into compost for the farms to come",
     kYear / 2, 4, on({6}),
     bill({{M::Steel, 200}, {M::Cement, 300}, {M::Aggregate, 2'000}, {M::Copper, 10}, {M::Polymers, 50}}), 0},
    {"survey", "a survey of the site", "survey",
     "boreholes, seismic lines and pumping tests across the site and its aquifer: the ground known, not guessed",
     kYear, 1, on({0, 4}),
     bill({{M::Steel, 500}, {M::Cement, 200}, {M::Copper, 20}, {M::Polymers, 100}}), 0},
    {"placing", "a placing of the spoil", "placing",
     "the fill and the waste laid as a landform on the worked-out ground, 3 billion tonnes a year, and grown over",
     kYear, 1, on({0, 6, 9}),
     bill({{M::Steel, 2'000}, {M::Aggregate, 20'000}, {M::RoadBase, 30'000}, {M::Polymers, 500}}), 0},
    {"terraces", "a terrace level", "terraces",
     "the benches of 100 m of the pit's wall made into terraces: homes, workshops and farms for 25,000, facing the open centre",
     2 * kYear, 50, on({0, 2, 4}),
     bill({{M::Steel, 40'000}, {M::Cement, 60'000}, {M::Aggregate, 400'000}, {M::Copper, 2'000}, {M::Aluminium, 3'000},
           {M::Glass, 8'000}, {M::Polymers, 4'000}, {M::Compost, 10'000}}),
     0},
    {"waterworks", "waterworks", "waterworks",
     "wells, treatment and the grey-water loop for 100,000 people, as the site's water allows", kYear * 3 / 2, 4,
     on({3, 4}),
     bill({{M::Steel, 3'000}, {M::Cement, 5'000}, {M::Aggregate, 30'000}, {M::Copper, 300}, {M::Polymers, 1'000}}), 0},
    {"air_plant", "an air plant", "air plant",
     "ventilation, filters and carbon dioxide scrubbing for 100,000 people below the rim", kYear, 4, on({2, 3, 4}),
     bill({{M::Steel, 2'000}, {M::Cement, 2'000}, {M::Aggregate, 10'000}, {M::Copper, 500}, {M::Aluminium, 1'000},
           {M::Polymers, 500}}),
     0},
    {"roof", "a roof stage", "roof stage",
     "ribs and glass over a quarter of the pit's mouth: shelter and homes for 25,000 beneath, less sky and less heat let out",
     5 * kYear, kRoofStages, on({0, 2, 3, 9}),
     bill({{M::Steel, 400'000}, {M::Cement, 300'000}, {M::Aggregate, 2'000'000}, {M::Aluminium, 20'000}, {M::Glass, 50'000},
           {M::Polymers, 5'000}}),
     0},
    {"tunnel", "the first tunnel", "first tunnel",
     "a 10 km bore from the pit's floor to the next district, and the first maglev link along it", 3 * kYear, 1,
     on({0, 1, 3, 4, 6}),
     bill({{M::Steel, 30'000}, {M::Cement, 40'000}, {M::Aggregate, 250'000}, {M::Copper, 3'000}, {M::Aluminium, 5'000},
           {M::Polymers, 1'000}, {M::RareEarths, 20}}),
     2'160'000},
}};

} // namespace

const MaterialInfo& material_info(Material m) { return kMaterialList[index(m)]; }
const WorkInfo& work_info(Work w) { return kWorkList[static_cast<usize>(w)]; }

Work work_by_id(std::string_view id) {
    for (usize i = 0; i < kWorks; ++i)
        if (kWorkList[i].id == id) return static_cast<Work>(i);
    return Work::Count;
}

i64 bill_tonnes(const Tonnes& bill) {
    i64 t = 0;
    for (i64 n : bill) t += n;
    return t;
}

i64 bill_tonnes(Work w) { return bill_tonnes(work_info(w).bill); }

WorkAtSite work_at(Work w, const SiteInfo& site) {
    const WorkInfo& info = work_info(w);
    WorkAtSite out{info.bill, info.build_time, info.spoil_t};
    if (w == Work::SeaLoop) {
        // a tunnel as long as the way to the coast: a year of boring for every 10 km, and a year besides
        for (i64& t : out.bill) t = mul_div(t, site.coast_km, 30);
        out.spoil_t = mul_div(info.spoil_t, site.coast_km, 30);
        out.build_time = kYear + mul_div(kYear, site.coast_km, 10);
    } else if (w == Work::Waterworks) {
        for (i64& t : out.bill) t *= 1 + static_cast<i64>(site.water);
    }
    return out;
}

i64 dig_crew(i64 pace) { return pace > 0 ? pace / kTonnesPerWorkerYear : 0; }

i64 dig_power_w(i64 pace) {
    if (pace <= 0) return 0;
    return mul_div(pace, kDigWhPerTonne * 3600, kYear) + dig_crew(pace) * kWattsPerPerson;
}

i64 dig_heat_w(i64 pace) { return dig_power_w(pace) + dig_crew(pace) * kHeatPerPerson; }

namespace {

template <class F>
i64 largest_pace(i64 w, F f) {
    if (w <= 0) return 0;
    i64 lo = 0, hi = 1'000'000'000'000'000; // a million billion tonnes a year: beyond any grid
    while (lo < hi) {
        const i64 mid = lo + (hi - lo + 1) / 2;
        if (f(mid) <= w) lo = mid;
        else hi = mid - 1;
    }
    return lo;
}

} // namespace

i64 pace_for_power(i64 w) { return largest_pace(w, dig_power_w); }
i64 pace_for_heat(i64 w) { return largest_pace(w, dig_heat_w); }

i64 pit_cooling_w(i32 radius_m) {
    if (radius_m <= 0) return 0;
    const i64 r = radius_m;
    return r * r * 355 / 113 * kPitCoolingWPerM2; // pi as 355/113
}

i64 rock_warming_mk(i64 heat_gj) { return heat_gj > 0 ? mul_div(heat_gj, 1000, kRockGJPerK) : 0; }

i64 rock_warming_mk_per_year(i64 excess_w) {
    if (excess_w <= 0) return 0;
    const i64 gj_per_year = mul_div(excess_w, kYear, 1'000'000'000);
    return rock_warming_mk(gj_per_year);
}

} // namespace ucbid::civic
