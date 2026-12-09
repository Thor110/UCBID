// The rock mass and the support of caverns and tunnels (the night's N8 and N9).
#include "test.hpp"

#include "core/fixed.hpp"
#include "gen/cavern.hpp"

#include <cmath>

using namespace ucbid;
using namespace ucbid::gen;

namespace {

Column column_of(std::initializer_list<std::pair<Rock, i32>> layers) {
    Column c;
    i32 top = 0;
    for (const auto& [rock, bottom] : layers) {
        c.layers.push_back({top, bottom, rock, Provenance::Generated});
        top = bottom;
    }
    return c;
}

} // namespace

TEST("core", "fixed: ln, exp and powers, exact everywhere and near the true values") {
    for (double x : {0.001, 0.5, 1.0, 2.0, 28.0, 1000.0}) {
        const Fixed f = Fixed::ratio(static_cast<i64>(x * 1000), 1000);
        CHECK(std::abs(ln_fixed(f).to_double() - std::log(x)) < 1e-6);
        CHECK(std::abs(pow_fixed(f, Fixed::ratio(2, 5)).to_double() / std::pow(x, 0.4) - 1) < 1e-5);
    }
    CHECK(std::abs(exp_fixed(Fixed::from_int(5)).to_double() / std::exp(5.0) - 1) < 1e-6);
    CHECK(exp_fixed(Fixed::zero()) == Fixed::one());
}

TEST("rockmass", "the weight above: the vertical stress grows by the rock's density, and the sea's") {
    const Column granite = column_of({{Rock::Granite, 40'000}});
    CHECK_EQ(vertical_stress_kpa(granite, 0), 0);
    CHECK_EQ(vertical_stress_kpa(granite, 1000), 2650 * 981 / 100); // 26 MPa a kilometre
    Column sea = granite;
    sea.water_m = 1000;
    CHECK_EQ(vertical_stress_kpa(sea, 0), 1025 * 981 / 100);
}

TEST("rockmass", "sound granite: fair at the weathered top, good below, highly stressed and bursting deep down") {
    const Column c = column_of({{Rock::Soil, 3}, {Rock::Granite, 40'000}});
    CHECK(!rock_mass_at(c, Seed{1}, 1).rock_mass); // the soil is dug, not rated
    CHECK(rock_mass_at(c, Seed{1}, 1).behaviour == Behaviour::Ground);
    const RockMass top = rock_mass_at(c, Seed{1}, 10), mid = rock_mass_at(c, Seed{1}, 300), deep = rock_mass_at(c, Seed{1}, 3000);
    CHECK(top.rmr < mid.rmr);
    CHECK(mid.rmr_class <= 2 && mid.behaviour == Behaviour::Sound);
    CHECK(mid.q_milli > 4'000);
    CHECK_EQ(mid.gsi, mid.rmr + 5 + (15 - mid.water) - 5); // dry and unadjusted, less 5
    // the horizontal stress near the surface is several times the vertical, and nearer it deep down
    CHECK(mid.sh_kpa > 2 * mid.sv_kpa);
    CHECK(deep.sh_kpa < 2 * deep.sv_kpa);
    CHECK(deep.behaviour == Behaviour::Rockburst);
    CHECK(deep.q_milli < mid.q_milli / 10);
    // the same in every run, and other seeds draw other joints
    CHECK_EQ(rock_mass_at(c, Seed{1}, 300).rmr, mid.rmr);
    bool differs = false;
    for (u64 s = 2; s < 20; ++s) differs = differs || rock_mass_at(c, Seed{s}, 300).rqd_pct != mid.rqd_pct;
    CHECK(differs);
}

TEST("rockmass", "weak rock squeezes deep down, and rock salt creeps") {
    const Column mud = column_of({{Rock::Mudstone, 5'000}});
    bool squeezed = false;
    for (u64 s = 1; s < 10; ++s) squeezed = squeezed || rock_mass_at(mud, Seed{s}, 1500).behaviour == Behaviour::Squeezing;
    CHECK(squeezed);
    CHECK(rock_mass_at(mud, Seed{1}, 1500).closure_ppm > rock_mass_at(mud, Seed{1}, 200).closure_ppm);
    const Column salt = column_of({{Rock::Evaporite, 5'000}});
    CHECK(rock_mass_at(salt, Seed{1}, 800).behaviour == Behaviour::Creep);
    const Column ice = column_of({{Rock::Ice, 2'000}, {Rock::Granite, 40'000}});
    CHECK(rock_mass_at(ice, Seed{1}, 500).behaviour == Behaviour::Creep);
}

TEST("rockmass", "support: none for a small span in good rock; more as the span grows and the rock worsens") {
    const Column c = column_of({{Rock::Granite, 40'000}});
    const RockMass good = rock_mass_at(c, Seed{3}, 300);
    const Support drive = design_support(good, Opening::MineDrive, 40, 40);
    CHECK(drive.unsupported);
    CHECK_EQ(drive.steel_kg, i64{0});
    const Support hall = design_support(good, Opening::Hall, 300, 200);
    CHECK(!hall.unsupported && hall.feasible);
    CHECK(hall.bolt_spacing_cm >= 150);
    CHECK_EQ(hall.bolt_roof_dm, 20 + 15 * 300 / 80); // 2 + 0.15 B / ESR
    CHECK(hall.most_dm >= 400);                      // a Gjøvik in good rock
    // an arched section 30 m wide and 20 high: 30 × 5 + π 30² / 8 = 503 m² a metre
    CHECK_EQ(hall.dug_m3_milli / 1000, i64{503});
    CHECK_EQ(design_support(good, Opening::Hall, 300, 200).category, hall.category);
    // a public hall needs more than a store the same size (a lower ESR)
    CHECK(design_support(good, Opening::Store, 300, 200).unsupported_dm > hall.unsupported_dm);
    const RockMass weak = rock_mass_at(column_of({{Rock::Tuff, 2000}}), Seed{3}, 20);
    const Support poor = design_support(weak, Opening::Hall, 300, 200);
    CHECK(poor.shotcrete_mm > hall.shotcrete_mm);
    CHECK(poor.most_dm < hall.most_dm);
    CHECK(poor.pressure_kpa > hall.pressure_kpa);
    // squeezing ground is lined
    RockMass squeeze = weak;
    squeeze.behaviour = Behaviour::Squeezing;
    CHECK(design_support(squeeze, Opening::MainLine, 100, 80).lining);
}
