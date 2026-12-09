// civic: the materials, the works and the site's arithmetic (see works.hpp).
#include "civic/works.hpp"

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

// committees by starting_committees() index: 0 Excavation, 3 Energy & Heat, 6 Materials
constexpr std::array<bool, 12> on(bool excavation, bool energy, bool materials) {
    std::array<bool, 12> c{};
    c[0] = excavation;
    c[3] = energy;
    c[6] = materials;
    return c;
}

const std::array<WorkInfo, kWorks> kWorkList{{
    {"pit", "the First Centre's pit", "pit", "the pit itself: its depth, its walls, its pace", 0, 1, on(true, true, true), {}, 0},
    {"grid_tie", "a tie into the legacy grid", "grid tie",
     "3 GW more from the old plants: a line and a substation from the legacy grid, fed by its fuel", 2 * kYear, 4,
     on(false, true, true),
     bill({{M::Steel, 30'000}, {M::Cement, 20'000}, {M::Aggregate, 150'000}, {M::RoadBase, 50'000}, {M::Copper, 2'000},
           {M::Aluminium, 10'000}, {M::Glass, 500}, {M::Polymers, 1'000}}),
     0},
    {"sea_loop", "a heat loop to the sea", "sea loop",
     "2 GW of heat to the deep water: a 30 km tunnel to the coast, pipes and exchangers beyond the shallows", 4 * kYear, 3,
     on(true, true, true),
     bill({{M::Steel, 60'000}, {M::Cement, 150'000}, {M::Aggregate, 900'000}, {M::Copper, 5'000}, {M::Polymers, 3'000}}),
     4'860'000},
    {"recycling", "a recycling centre", "recycling centre",
     "the street recycling centre of the OLAP Initiative: the camp's metals, glass and polymers back into stock", kYear, 1,
     on(false, false, true),
     bill({{M::Steel, 5'000}, {M::Cement, 8'000}, {M::Aggregate, 50'000}, {M::Copper, 200}, {M::Aluminium, 300},
           {M::Glass, 200}, {M::Polymers, 500}, {M::RareEarths, 2}}),
     0},
    {"compost_printer", "a compost printer", "compost printer",
     "the jars of what is otherwise thrown away, mixed with the pit's topsoil into compost for the farms to come",
     kYear / 2, 4, on(false, false, true),
     bill({{M::Steel, 200}, {M::Cement, 300}, {M::Aggregate, 2'000}, {M::Copper, 10}, {M::Polymers, 50}}), 0},
}};

} // namespace

const MaterialInfo& material_info(Material m) { return kMaterialList[index(m)]; }
const WorkInfo& work_info(Work w) { return kWorkList[static_cast<usize>(w)]; }

Work work_by_id(std::string_view id) {
    for (usize i = 0; i < kWorks; ++i)
        if (kWorkList[i].id == id) return static_cast<Work>(i);
    return Work::Count;
}

i64 bill_tonnes(Work w) {
    i64 t = 0;
    for (i64 n : work_info(w).bill) t += n;
    return t;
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
