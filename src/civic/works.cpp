// civic: the materials, the works and the site's arithmetic (see works.hpp).
#include "civic/works.hpp"

#include "civic/sites.hpp"
#include "core/fixed.hpp"

#include <algorithm>
#include <type_traits>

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
// 4 Water & Atmosphere, 5 Food, 6 Materials, 7 Research, 8 Health & Care, 9 Ecology & Surface,
// 10 Resilience, 11 Culture & Learning
constexpr std::array<bool, 12> on(std::initializer_list<int> committees) {
    std::array<bool, 12> c{};
    for (int i : committees) c[static_cast<usize>(i)] = true;
    return c;
}

const std::array<WorkInfo, kWorks> kWorkList{{
    {"pit", "the First Centre's pit", "pit", "the pit itself: its depth, its walls, its pace", 0, 1, on({0, 3, 4, 6, 9, 10}), {}, 0},
    {"grid_tie", "a tie into the legacy grid", "grid tie",
     "3 GW more from the old plants: a line and a substation from the legacy grid, fed by its fuel", 2 * kYear, 4,
     on({3, 6, 10}),
     bill({{M::Steel, 30'000}, {M::Cement, 20'000}, {M::Aggregate, 150'000}, {M::RoadBase, 50'000}, {M::Copper, 2'000},
           {M::Aluminium, 10'000}, {M::Glass, 500}, {M::Polymers, 1'000}}),
     0},
    {"sea_loop", "a heat loop to the sea", "sea loop",
     "2 GW of heat to the deep water: a tunnel to the coast, pipes and exchangers beyond the shallows", 4 * kYear, 3,
     on({0, 3, 6, 7}),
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
     kYear / 2, 4, on({5, 6}),
     bill({{M::Steel, 200}, {M::Cement, 300}, {M::Aggregate, 2'000}, {M::Copper, 10}, {M::Polymers, 50}}), 0},
    {"survey", "a survey of the site", "survey",
     "boreholes, seismic lines and pumping tests across the site and its aquifer: the ground known, not guessed",
     kYear, 1, on({0, 4, 7}),
     bill({{M::Steel, 500}, {M::Cement, 200}, {M::Copper, 20}, {M::Polymers, 100}}), 0},
    {"placing", "a placing of the spoil", "placing",
     "the fill and the waste laid as a landform on the worked-out ground, 3 billion tonnes a year, and grown over",
     kYear, 1, on({0, 6, 9}),
     bill({{M::Steel, 2'000}, {M::Aggregate, 20'000}, {M::RoadBase, 30'000}, {M::Polymers, 500}}), 0},
    {"terraces", "a terrace level", "terraces",
     "the benches of 100 m of the pit's wall made into terraces: homes, workshops and farms for 25,000, facing the open centre",
     2 * kYear, 50, on({0, 2, 4, 5, 8, 11}),
     bill({{M::Steel, 40'000}, {M::Cement, 60'000}, {M::Aggregate, 400'000}, {M::Copper, 2'000}, {M::Aluminium, 3'000},
           {M::Glass, 8'000}, {M::Polymers, 4'000}, {M::Compost, 10'000}}),
     0},
    {"waterworks", "waterworks", "waterworks",
     "wells, treatment and the grey-water loop for 100,000 people, as the site's water allows", kYear * 3 / 2, 4,
     on({3, 4, 8}),
     bill({{M::Steel, 3'000}, {M::Cement, 5'000}, {M::Aggregate, 30'000}, {M::Copper, 300}, {M::Polymers, 1'000}}), 0},
    {"air_plant", "an air plant", "air plant",
     "ventilation, filters and carbon dioxide scrubbing for 100,000 people below the rim", kYear, 4, on({2, 3, 4, 8}),
     bill({{M::Steel, 2'000}, {M::Cement, 2'000}, {M::Aggregate, 10'000}, {M::Copper, 500}, {M::Aluminium, 1'000},
           {M::Polymers, 500}}),
     0},
    {"roof", "a roof stage", "roof stage",
     "ribs and glass over a quarter of the pit's mouth: shelter and homes for 25,000 beneath, less sky and less heat let out",
     5 * kYear, kRoofStages, on({0, 2, 3, 8, 9}),
     bill({{M::Steel, 400'000}, {M::Cement, 300'000}, {M::Aggregate, 2'000'000}, {M::Aluminium, 20'000}, {M::Glass, 50'000},
           {M::Polymers, 5'000}}),
     0},
    {"tunnel", "the first tunnel", "first tunnel",
     "a 10 km bore from the pit's floor to the next district, and the first maglev link along it", 3 * kYear, 1,
     on({0, 1, 3, 4, 6, 10}),
     bill({{M::Steel, 30'000}, {M::Cement, 40'000}, {M::Aggregate, 250'000}, {M::Copper, 3'000}, {M::Aluminium, 5'000},
           {M::Polymers, 1'000}, {M::RareEarths, 20}}),
     2'160'000},
    // per km: line_work() scales it by the line's length
    {"ring_line", "a section of ring line", "ring line",
     "the maglev along an OLAP ring, from one station to the next: twin bores, the guideway and its stations", 0, 72,
     on({0, 1, 3, 6, 9, 10, 11}),
     bill({{M::Steel, 1'200}, {M::Cement, 4'000}, {M::Aggregate, 24'000}, {M::Copper, 40}, {M::Aluminium, 30},
           {M::Polymers, 20}}),
     0},
    {"geothermal", "a deep geothermal plant", "geothermal plant",
     "wells 5 km down into hot rock, a binary-cycle plant and its own cooling towers: 1 GW of the First Centre's own, "
     "with no fuel",
     6 * kYear, 8, on({0, 3, 4, 7, 10}),
     bill({{M::Steel, 60'000}, {M::Cement, 40'000}, {M::Aggregate, 200'000}, {M::Copper, 4'000}, {M::Aluminium, 3'000},
           {M::Polymers, 2'000}}),
     20'000},
    {"fission", "a fission plant", "fission plant",
     "a pressurised-water reactor of 1.1 GW in a cavern of its own, cooled by the sea or the rock: the First Centre's "
     "own, its fuel the old cities' uranium (or the sea's, once researched)",
     8 * kYear, 8, on({0, 3, 4, 7, 8, 10}),
     bill({{M::Steel, 65'000}, {M::Cement, 90'000}, {M::Aggregate, 600'000}, {M::Copper, 1'500}, {M::Aluminium, 200},
           {M::Polymers, 1'000}}),
     400'000},
    {"fusion", "a fusion plant", "fusion plant",
     "a fusion plant of 1 GW, once the research has made one: its fuel deuterium from water and tritium bred from "
     "lithium in its walls",
     10 * kYear, 8, on({0, 3, 6, 7, 8, 10}),
     bill({{M::Steel, 80'000}, {M::Cement, 100'000}, {M::Aggregate, 500'000}, {M::Copper, 10'000}, {M::Aluminium, 2'000},
           {M::Polymers, 2'000}, {M::RareEarths, 200}}),
     500'000},
    {"mine", "a mine and its mill", "mine",
     "a mine and its mill, 10 million tonnes of ore a year, its metal made beside it and its tailings pasted back "
     "into the workings: it takes up the deposit the First Centre most lacks, and the common rock when they are gone",
     5 * kYear, 8, on({0, 3, 4, 6, 9, 10}),
     bill({{M::Steel, 40'000}, {M::Cement, 30'000}, {M::Aggregate, 150'000}, {M::Copper, 2'000}, {M::Aluminium, 1'000},
           {M::Polymers, 1'000}}),
     2'000'000},
    {"relief_city", "a relief city on high ground", "relief city",
     "a relief city for a million people, on high and safe ground in a region at risk: quick to build, with a relief "
     "centre that trains its community engagement units, who go out to invite the region's people to it and warn "
     "them honestly of what is coming. Temporary by design: its people move on into the underground as it opens",
     3 * kYear, 64, on({2, 4, 5, 8, 10, 11}),
     bill({{M::Steel, 300'000}, {M::Cement, 500'000}, {M::Aggregate, 3'000'000}, {M::Copper, 10'000},
           {M::Aluminium, 20'000}, {M::Glass, 40'000}, {M::Polymers, 30'000}}),
     0},
    {"training_centre", "a training centre", "training centre",
     "a training centre, 2,000 people a year through its courses: crews for the excavations, the plants, the farms "
     "and the care of the people, sent where the standing orders say",
     2 * kYear, 6, on({2, 7, 8, 11}),
     bill({{M::Steel, 20'000}, {M::Cement, 50'000}, {M::Aggregate, 200'000}, {M::Copper, 1'000}, {M::Glass, 5'000},
           {M::Polymers, 2'000}}),
     0},
    // the far end-game (roadmap 16, DESIGN.md §15)
    {"accelerator", "a launch accelerator", "launch accelerator",
     "an Orbital Launch Accelerator at the edge of the First Centre's surface works (§15.4): a maglev track up the "
     "side of a mountain of spoil, throwing cargo to orbit, far enough out that a failure harms nothing",
     30 * kYear, 6, on({1, 3, 6, 7, 10}),
     bill({{M::Steel, 2'000'000}, {M::Cement, 600'000}, {M::Aggregate, 4'000'000}, {M::Copper, 150'000},
           {M::Aluminium, 100'000}, {M::Polymers, 20'000}, {M::RareEarths, 3'000}}),
     6'000'000},
    {"flywheel_hall", "a flywheel hall", "flywheel hall",
     "a cathedral of a cavern at the junction, and a wheel over two kilometres across in it (§15.2): the first of the "
     "steering wheel's, to turn the Earth's face as it goes",
     50 * kYear, 1, on({0, 3, 6, 7, 10}),
     bill({{M::Steel, 6'000'000}, {M::Cement, 2'000'000}, {M::Aggregate, 12'000'000}, {M::Copper, 60'000},
           {M::RareEarths, 800}}),
     80'000'000},
    {"asteroid", "a steered asteroid", "steered asteroid",
     "a body of 10^19 kg, 200 km across, found in the main belt, crewed, and pushed by its own rock thrown from a "
     "mass driver into an orbit that passes the Earth and then Jupiter, again and again (§15.5): centuries of "
     "pushing, then a pass every 7,700 years, each a little of Jupiter's energy given to the Earth",
     800 * kYear, 16, on({3, 6, 7, 8, 10}),
     bill({{M::Steel, 1'500'000}, {M::Aluminium, 300'000}, {M::Copper, 80'000}, {M::Polymers, 60'000},
           {M::RareEarths, 2'000}, {M::Uranium, 2'000}, {M::Lithium, 500}}),
     0},
    {"colony_ship", "a colony ship", "colony ship",
     "a generation ship for 10,000 people, launched from the accelerators and driven by fusion towards another star "
     "(§15.8): thousands of years on the way, and no one here will know whether it arrives",
     60 * kYear, 100, on({2, 5, 8, 10, 11}),
     bill({{M::Steel, 3'000'000}, {M::Aluminium, 600'000}, {M::Copper, 100'000}, {M::Glass, 120'000},
           {M::Polymers, 250'000}, {M::RareEarths, 3'000}, {M::Lithium, 2'000}, {M::Compost, 400'000}}),
     0},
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

std::string line_to_text(const LineFacts& f) {
    return "arc=" + std::to_string(f.arc) + " from=" + std::to_string(f.from) + " to=" + std::to_string(f.to) +
           " length=" + std::to_string(f.length_m) + " land=" + std::to_string(f.land_m) + " sea=" + std::to_string(f.sea_m) +
           " longest_sea=" + std::to_string(f.longest_sea_m) + " deepest=" + std::to_string(f.deepest_m) +
           " highest=" + std::to_string(f.highest_m) + " grade=" + std::to_string(f.grade_pm) +
           " stops=" + std::to_string(f.stops);
}

bool line_from_text(std::string_view text, LineFacts& f) {
    LineFacts out;
    int seen = 0;
    while (!text.empty()) {
        const usize space = text.find(' ');
        const std::string_view item = text.substr(0, space);
        text = space == std::string_view::npos ? std::string_view{} : text.substr(space + 1);
        if (item.empty()) continue;
        const usize eq = item.find('=');
        if (eq == std::string_view::npos) return false;
        const std::string_view key = item.substr(0, eq), value = item.substr(eq + 1);
        if (value.empty() || value.size() > 19) return false;
        i64 v = 0;
        bool negative = false;
        for (usize i = 0; i < value.size(); ++i) {
            if (i == 0 && value[i] == '-') {
                negative = true;
                continue;
            }
            if (value[i] < '0' || value[i] > '9') return false;
            v = v * 10 + (value[i] - '0');
        }
        if (negative) v = -v;
        auto small = [&](auto& field, i64 lo, i64 hi) {
            if (v < lo || v > hi) return false;
            field = static_cast<std::remove_reference_t<decltype(field)>>(v);
            return true;
        };
        bool ok = true;
        if (key == "arc") ok = small(out.arc, 0, 71);
        else if (key == "from") ok = small(out.from, 0, 25);
        else if (key == "to") ok = small(out.to, 0, 25);
        else if (key == "length") ok = small(out.length_m, 1, 10'000'000);
        else if (key == "land") ok = small(out.land_m, 0, 10'000'000);
        else if (key == "sea") ok = small(out.sea_m, 0, 10'000'000);
        else if (key == "longest_sea") ok = small(out.longest_sea_m, 0, 10'000'000);
        else if (key == "deepest") ok = small(out.deepest_m, -20'000, 10'000);
        else if (key == "highest") ok = small(out.highest_m, -20'000, 10'000);
        else if (key == "grade") ok = small(out.grade_pm, 0, 1000);
        else if (key == "stops") ok = small(out.stops, 0, 1000);
        else return false;
        if (!ok) return false;
        ++seen;
    }
    if (seen != 11 || out.from == out.to || out.land_m + out.sea_m != out.length_m || out.longest_sea_m > out.sea_m)
        return false;
    f = out;
    return true;
}

WorkAtSite line_work(const LineFacts& f) {
    const WorkInfo& info = work_info(Work::RingLine);
    WorkAtSite out;
    for (usize m = 0; m < kMaterialCount; ++m) out.bill[m] = mul_div(info.bill[m], f.length_m, 1000);
    out.bill[index(Material::RareEarths)] = f.length_m / 2000; // half a tonne a km, for the linear motors
    out.spoil_t = f.length_m * kLineSpoilTPerM;
    // on land, from shafts every 50 km, two headings each; under the sea, from both shores
    const i64 land = f.land_m > 0 ? mul_div(kYear, std::min(f.land_m, kLineHeadingM / 2), kBoreMPerYear) : 0;
    const i64 sea = mul_div(kYear, f.longest_sea_m, 2 * kBoreMPerYear);
    out.build_time = kLineFitOut + std::max(land, sea);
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
