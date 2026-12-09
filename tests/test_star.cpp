// A planet's star, orbit and clock, from physics (the night's N15).
#include "test.hpp"

#include "gen/star.hpp"
#include "sim/horizon.hpp"

#include <cstdlib>
#include <set>

using namespace ucbid;
using namespace ucbid::gen;

TEST("star", "Earth's numbers give back Earth: the Sun, the year, the temperatures, and the stages of the end") {
    const PlanetClock c = planet_clock(earth_params());
    CHECK(std::abs(c.luminosity_ppm - 1'000'000) <= 2);
    CHECK(std::abs(c.star_kelvin - 5772) <= 2);
    CHECK_EQ(star_class(c.star_kelvin), std::string("G2"));
    CHECK(std::abs(c.year_days_milli - 365'250) <= 5);
    CHECK(std::abs(c.equilibrium_dk - 2548) <= 3); // 254.8 K
    CHECK(std::abs(c.surface_dk - 2877) <= 3);     // 287.7 K
    CHECK(std::abs(c.mass_milli - 1000) <= 1);
    CHECK(std::abs(c.gravity_milli - 1000) <= 1);
    CHECK(std::abs(c.escape_mps - 11'186) <= 2);
    CHECK(std::abs(c.land_km2 - 147'000'000) <= 2'000'000);
    CHECK_EQ(c.main_sequence_myr, i64{10'000});
    CHECK(std::abs(c.threshold_milli - 1000) <= 1);
    const auto& stages = sim::end_stages();
    for (usize i = 0; i < kStages; ++i) CHECK(std::abs(c.stage_years[i] - stages[i].years) <= 1000);
}

TEST("star", "the relations go the right way: brighter stars sooner, nearer orbits sooner, heavier worlds later") {
    const PlanetClock earth = planet_clock(earth_params());
    PlanetParams p = earth_params();
    p.orbit_micro_au = 990'000; // nearer the Sun
    CHECK(planet_clock(p).stage_years[0] < earth.stage_years[0]);
    p = earth_params();
    p.albedo_permille = 320; // brighter clouds: more light sent back
    CHECK(planet_clock(p).stage_years[0] > earth.stage_years[0]);
    p = earth_params();
    p.radius_km = 8000; // heavier: the runaway's threshold higher
    const PlanetClock heavy = planet_clock(p);
    CHECK(heavy.threshold_milli > 1000);
    CHECK(heavy.gravity_milli > 1300);
    CHECK(heavy.stage_years[2] > earth.stage_years[2]);
    p = earth_params();
    p.star_milli = 1100; // a heavier star: brighter, hotter, shorter-lived
    const PlanetClock bright = planet_clock(p);
    CHECK(bright.luminosity_ppm > 1'300'000);
    CHECK(bright.main_sequence_myr < 8'000);
    CHECK(bright.star_kelvin > 5772);
    p.orbit_micro_au = 4'000'000; // far out: the stages a long way off, capped at the star's life
    const PlanetClock far = planet_clock(p);
    for (i64 y : far.stage_years) CHECK(y <= far.left_myr * 1'000'000);
    p.orbit_micro_au = 500'000; // too near: already past
    const i64 past = planet_clock(p).stage_years[0];
    CHECK_EQ(past, i64{0});
}

TEST("star", "random planets: steady from the seed, habitable now, the stages in order, and all different") {
    std::set<std::string> names;
    for (u64 w = 1; w <= 200; ++w) {
        const PlanetParams p = random_params(Seed{w});
        CHECK(p == random_params(Seed{w}));
        CHECK(p.star_milli >= 750 && p.star_milli <= 1250);
        const PlanetClock c = planet_clock(p);
        CHECK(c.stage_years[0] > 0);
        for (usize i = 1; i < kStages; ++i) CHECK(c.stage_years[i] >= c.stage_years[i - 1]);
        CHECK(c.surface_dk > 2600 && c.surface_dk < 3100); // between −13 and 37 degrees on average
        CHECK(c.left_myr > 0);
        const std::string n = planet_name(Seed{w});
        CHECK(n.size() >= 3 && n[0] >= 'A' && n[0] <= 'Z');
        names.insert(n);
    }
    CHECK(names.size() >= 180);
}
