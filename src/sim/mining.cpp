#include "sim/mining.hpp"

#include "civic/sites.hpp"
#include "core/random.hpp"
#include "sim/hazards.hpp"

#include <algorithm>

namespace ucbid::sim {

using civic::Material;
using civic::Work;

namespace {

struct Model {
    Material metal;
    const char* kind;
    i64 median_ore_t;
    i64 median_grade_ppm;
    i32 most;     // deposits of the kind round a site, at most
    bool tropical; // laterites form only within 30° of the equator
};

constexpr Model kModels[] = {
    {Material::Steel, "banded iron", 230'000'000, 500'000, 3, false},
    {Material::Cement, "limestone", 500'000'000, 600'000, 2, false}, // 1.6 t of it to a tonne of cement
    {Material::Copper, "porphyry copper", 250'000'000, 4'400, 3, false},
    {Material::Aluminium, "laterite bauxite", 60'000'000, 240'000, 2, true},
    {Material::RareEarths, "carbonatite rare earths", 40'000'000, 15'000, 1, false},
    {Material::Uranium, "sandstone uranium", 5'000'000, 1'500, 2, false},
};

// A log-normal spread about a median: a tenth of it to ten times it, the logarithm evenly spread
// between two draws (their mean leaning to the middle).
i64 around(Rng& rng, i64 median) {
    const i64 lo = std::max<i64>(median / 10, 1);
    const i64 a = log_uniform(rng, lo, median * 10), b = log_uniform(rng, lo, median * 10);
    return isqrt(a) * isqrt(b); // the geometric mean
}

} // namespace

std::vector<Deposit> deposits_for(Seed world, u8 site) {
    return deposits_for(world, site, site < civic::sites().size() ? civic::site_info(site).lat_udeg : 0);
}

std::vector<Deposit> deposits_for(Seed world, u8 site, i32 lat_udeg) {
    std::vector<Deposit> out;
    Rng rng(world.child("deposits").child(static_cast<u64>(site)));
    const i32 lat = std::abs(lat_udeg);
    for (const Model& m : kModels) {
        if (m.tropical && lat > 30'000'000) continue;
        const i64 n = rng.between(0, m.most);
        for (i64 k = 0; k < n; ++k) {
            Deposit d;
            d.metal = m.metal;
            d.kind = m.kind;
            d.ore_t = around(rng, m.median_ore_t);
            d.grade_ppm = std::min<i64>(around(rng, m.median_grade_ppm), 700'000);
            d.distance_km = static_cast<i32>(rng.between(2, 60));
            d.depth_m = static_cast<i32>(rng.between(0, 1500));
            out.push_back(d);
        }
    }
    std::stable_sort(out.begin(), out.end(), [](const Deposit& a, const Deposit& b) {
        if (a.metal != b.metal) return a.metal < b.metal;
        return contained_t(a) > contained_t(b);
    });
    return out;
}

i64 contained_t(const Deposit& d) { return mul_div(d.ore_t, d.grade_ppm, 1'000'000); }

i64 crustal_ppm(Material metal) {
    switch (metal) {
    case Material::Steel: return 50'000;      // iron, 5%
    case Material::Cement: return 40'000;     // binders activated from the common rock itself
    case Material::Aluminium: return 80'000;  // 8%
    case Material::Copper: return 60;
    case Material::RareEarths: return 150;
    case Material::Uranium: return 3;
    default: return 0;
    }
}

i64 processing_kwh_per_t(Material metal) {
    switch (metal) {
    case Material::Steel: return 3'500;
    case Material::Cement: return 1'000;
    case Material::Copper: return 3'000;
    case Material::Aluminium: return 15'000;
    case Material::RareEarths: return 25'000;
    case Material::Uranium: return 1'000;
    default: return 0;
    }
}

i64 mine_metal_tpy(i64 grade_ppm) { return mul_div(kMineOreTpy, grade_ppm * kMineRecoveryPct, 100'000'000); }

i64 mine_power_w(i64 grade_ppm, Material metal) {
    const i64 kwh = kMineOreTpy * kMineKwhPerOreTonne + mine_metal_tpy(grade_ppm) * processing_kwh_per_t(metal);
    return mul_div(kwh, 3'600'000, kYear); // kWh a year to watts
}

i32 service_life_years(Work w) {
    switch (w) {
    case Work::GridTie: return 50;
    case Work::SeaLoop: return 50;
    case Work::Recycling: return 30;
    case Work::CompostPrinter: return 20;
    case Work::Terraces: return 100;
    case Work::Waterworks: return 50;
    case Work::AirPlant: return 25;
    case Work::Roof: return 75;
    case Work::Tunnel: return 100;
    case Work::RingLine: return 100;
    case Work::Geothermal: return 30;
    case Work::Fission: return 60;
    case Work::Fusion: return 40;
    case Work::Mine: return 30;
    case Work::ReliefCity: return 40;
    case Work::TrainingCentre: return 50;
    case Work::Accelerator: return 60;
    case Work::FlywheelHall: return 200;
    default: return 0; // the pit, surveys, placings: nothing to renew
    }
}

i64 upkeep_new_permille(bool recycling_centre, bool researched_recovery) {
    return researched_recovery ? 10 : recycling_centre ? 100 : 500;
}

i64 upkeep_tpy(Work w, Material m, i64 new_permille) {
    const i32 life = service_life_years(w);
    if (life <= 0) return 0;
    const i64 bill = civic::work_info(w).bill[civic::index(m)];
    return bill * kRenewalPct / 100 * new_permille / 1000 / life;
}

} // namespace ucbid::sim
