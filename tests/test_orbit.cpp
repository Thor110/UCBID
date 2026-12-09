// The orbit ledger's physics (the night's N16), against the figures in DESIGN.md §15.
#include "test.hpp"

#include "olap/orbit.hpp"
#include "sim/horizon.hpp"

#include <cstdlib>

using namespace ucbid;
using namespace ucbid::olap;

namespace {
bool near(i64 got, i64 want, i64 permille) { return std::abs(got - want) * 1000 <= std::abs(want) * permille; }
} // namespace

TEST("orbit", "the target orbits and their energies: 1.023 AU and 5.9e31 J by 500 million years, 1.047 AU by a billion") {
    CHECK(near(binding_zj(), 2'682'000'000'000, 5)); // 2.68e33 J
    const i64 a500 = constant_sunlight_orbit(sim::sun_brightness_ppm(kYear * 500'000'000));
    const i64 a1000 = constant_sunlight_orbit(sim::sun_brightness_ppm(kYear * 1'000'000'000));
    CHECK(near(a500, 1'023'000, 1));
    CHECK(near(a1000, 1'047'000, 1));
    CHECK(near(widening_zj(a500), 59'000'000'000, 20));  // 5.9e31 J
    CHECK(near(widening_zj(a1000), 120'000'000'000, 30)); // 1.2e32 J
    CHECK_EQ(widening_zj(1'000'000), i64{0});
}

TEST("orbit", "a steered asteroid's pass: about 1 cm/s and 9e26 J; the Roche limit, the tides, and the passes needed") {
    const Asteroid a; // 10¹⁹ kg at 10,000 km, 5 km/s, half along the path
    const Pass p = pass_by(a);
    CHECK(near(p.kick_ums, 10'000, 50));  // about 1 cm/s
    CHECK(near(p.energy_zj, 900'000, 50)); // 9e26 J
    CHECK(near(p.roche_solid_km, 11'000, 50));
    CHECK(near(p.roche_rubble_km, 22'000, 50));
    CHECK(p.inside_roche);
    CHECK(near(p.tide_milli, 8'000, 50)); // about eight times the Moon's
    const WidenedPlan w500 = widened_plan(500'000'000, sim::sun_brightness_ppm(kYear * 500'000'000), a);
    CHECK(near(w500.passes, 65'000, 30));
    CHECK(near(w500.years_between, 7'700, 30));
    const WidenedPlan w1000 = widened_plan(1'000'000'000, sim::sun_brightness_ppm(kYear * 1'000'000'000), a);
    CHECK(near(w1000.passes, 131'000, 30));
    CHECK(w1000.jupiter_inward_micro_au > 1000 && w1000.jupiter_inward_micro_au < 5000); // a few thousandths of an AU
    // passing at 22,000 km: safer, smaller kicks, more passes (about 95,000)
    Asteroid far = a;
    far.pass_km = 22'000;
    const WidenedPlan wf = widened_plan(500'000'000, sim::sun_brightness_ppm(kYear * 500'000'000), far);
    CHECK(!wf.pass.inside_roche || wf.pass.roche_rubble_km > 22'000);
    CHECK(near(wf.passes, 95'000, 60));
}

TEST("orbit", "Departure: 12.3 km/s straight out or 9.2 km/s to Jupiter; the passes; the Moon lost; Jupiter to 5.12 AU") {
    const Asteroid a;
    const DeparturePlan d = departure_plan(a, 6'000'000, 10, 7'700);
    CHECK(near(d.straight_mms, 12'300'000, 10));
    CHECK(near(d.to_jupiter_mms, 9'200'000, 10));
    CHECK(d.passes > 900'000 && d.passes < 1'900'000);
    CHECK(near(d.hill_km, 73'000, 20));
    CHECK(!d.moon_kept);
    CHECK(near(kJupiterOrbitMicroAu - d.jupiter_inward_micro_au, 5'120'000, 5));
    // a Ceres-sized body at 50,000 km: about 25,000 to 49,000 passes
    Asteroid ceres = a;
    ceres.mass_pt = 940'000;
    ceres.pass_km = 50'000;
    const DeparturePlan dc = departure_plan(ceres, 6'000'000, 10, 7'700);
    CHECK(dc.passes > 20'000 && dc.passes < 55'000);
}

TEST("orbit", "the perihelion tug is too slow, and the flywheels' mass streams need an eighth of Ceres") {
    const i64 target = widening_zj(constant_sunlight_orbit(sim::sun_brightness_ppm(kYear * 500'000'000)));
    const i64 years = tug_years(target, 1000); // the whole Earth moved across its radius every orbit
    CHECK(near(years, 740'000'000, 50));
    CHECK(years > 500'000'000); // slower than the Sun brightens
    CHECK(near(stream_mass_pt(1000, 7'900'000), 120'000, 50)); // 1.2e20 kg for 0.1% of the spin
}
