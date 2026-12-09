// olap: the orbit ledger's physics (DESIGN.md §15.2, §15.5, §15.6; roadmap 16; the night's N16).
//
// The numbers the Research and Resilience committees reckon with before the far end-game is begun, from
// the same simple models as Potentia's simulation, in whole numbers:
//
//   - the orbit that keeps today's sunlight as the Sun brightens: a = √L AU, and the energy to widen the
//     orbit to it, (G M☉ M / 2a₀)(1 − a₀/a);
//   - a steered asteroid's pass by the Earth (Korycansky, Laughlin & Adams 2001): its path turned by
//     sin(δ/2) = 1 / (1 + r v² / G M), the Earth given (m / M) of its change of velocity, and the share of
//     that along the Earth's path giving it energy; so the passes needed, and how often;
//   - the risks of each pass: the Earth's Roche limit for the body, rubble or solid, and the tides it
//     raises against the Moon's; and how far Jupiter moves inwards, paying for it all;
//   - Departure: the speed to leave the solar system from 1 AU straight out, or to stretch the orbit's
//     far end to Jupiter and be thrown out by it; the Earth's Hill sphere at the Jupiter pass, and so
//     whether the Moon is kept;
//   - why the perihelion tug fails: the most it gains an orbit, (G M☉ M / 2a) f (R/a)² e, and the years
//     that would take;
//   - the flywheels (§15.2): the spin the Earth holds, and the mass that mass streams in the rings need
//     to change it.
//
// Units: masses in petatonnes (10¹⁵ kg), energies in zettajoules (10²¹ J), distances in km, speeds in
// mm/s and the Earth's kicks in µm/s, orbits in millionths of an AU.
#pragma once

#include "core/types.hpp"

namespace ucbid::olap {

constexpr i64 kEarthMoonPt = 6'046'000'000; // the Earth and the Moon, petatonnes
constexpr i64 kEarthPt = 5'972'000'000;
constexpr i64 kMoonPt = 73'420'000;
constexpr i64 kJupiterPt = 1'898'000'000'000;
constexpr i64 kEarthSpeedMms = 29'780'000;   // its mean speed round the Sun
constexpr i64 kMoonDistanceKm = 384'400;
constexpr i64 kJupiterRadiusKm = 71'492;
constexpr i64 kJupiterOrbitMicroAu = 5'204'400;

// The orbit that gets the sunlight of today from a Sun so bright (millionths of today's), in µAU.
i64 constant_sunlight_orbit(i64 brightness_ppm);
// The Earth's (and the Moon's) binding to the Sun at 1 AU, ZJ: G M☉ M / 2a₀.
i64 binding_zj();
// The energy to widen the orbit from 1 AU to `orbit_micro_au`, ZJ.
i64 widening_zj(i64 orbit_micro_au);

struct Asteroid {
    i64 mass_pt = 10'000;          // 10¹⁹ kg, some 200 km across
    i64 pass_km = 10'000;          // from the Earth's centre at closest
    i64 speed_mms = 5'000'000;     // at infinity, against the Earth
    i32 along_pct = 50;            // of each kick along the Earth's path
    i32 density = 2000;            // kg/m³: rock rubble
};

struct Pass {
    i64 turn_ppm = 0;       // sin(δ/2), millionths
    i64 kick_ums = 0;       // the Earth's change of velocity, µm/s
    i64 useful_ums = 0;     // of it along the Earth's path
    i64 energy_zj = 0;      // given to the Earth's orbit
    i64 tide_milli = 0;     // against the Moon's, thousandths
    i64 roche_solid_km = 0, roche_rubble_km = 0;
    bool inside_roche = false; // closer than the rubble's limit: it may break up
};
Pass pass_by(const Asteroid& a);

// The Widened Orbit: how many passes to keep today's sunlight to the horizon, and how often.
struct WidenedPlan {
    i64 target_micro_au = 0;
    i64 energy_zj = 0;
    i64 passes = 0;
    i64 years_between = 0;     // one pass every so many years, to finish by the horizon
    i64 jupiter_inward_micro_au = 0;
    Pass pass;
};
WidenedPlan widened_plan(i64 horizon_years, i64 brightness_at_horizon_ppm, const Asteroid& a);

// Departure (§15.6).
struct DeparturePlan {
    i64 straight_mms = 0;      // the speed to add at 1 AU to leave straight out
    i64 to_jupiter_mms = 0;    // to stretch the orbit's far end to `far_micro_au`
    i64 passes = 0;            // by the second way, with this asteroid
    i64 years = 0;             // at one pass every `years_between`
    i64 hill_km = 0;           // the Earth's hold at the Jupiter pass
    bool moon_kept = false;
    i64 jupiter_inward_micro_au = 0; // paying for the whole of it, unbinding the Earth
};
DeparturePlan departure_plan(const Asteroid& a, i64 far_micro_au, i64 jupiter_pass_radii, i64 years_between);

// The perihelion tug: the most energy an orbit, ZJ (f in thousandths of the Earth's mass moved across its
// radius each orbit), and the years to give `energy_zj` at that.
i64 tug_zj_per_orbit(i64 f_milli);
i64 tug_years(i64 energy_zj, i64 f_milli);

// The flywheels: the Earth's spin, in 10²⁷ kg m²/s, and the mass (petatonnes) of mass streams running at
// `speed_mms` round the Earth's radius to change its spin by `ppm` millionths.
i64 earth_spin();
i64 stream_mass_pt(i64 ppm, i64 speed_mms);

} // namespace ucbid::olap
