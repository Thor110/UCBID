#include "olap/orbit.hpp"

#include "core/fixed.hpp"

#include <algorithm>

namespace ucbid::olap {

namespace {
constexpr i64 kEarthRadiusKm = 6371;
constexpr i64 kGmEarth = 398'600;          // km³/s²
constexpr i64 kGmSunMillion = 1'327'124;   // G M☉ = 1.327124 × 10²⁰ m³/s², in millionths of 10²⁰
constexpr i64 kAuKmThousand = 149'598;     // 1 AU, thousands of km
constexpr i64 kEarthDensity = 5514;

// The cube root of a whole number, rounded down.
i64 icbrt(i64 v) {
    i64 lo = 0, hi = 2'097'152; // 2^21: its cube is past i64's range
    while (lo < hi) {
        const i64 mid = (lo + hi + 1) / 2;
        if (mid * mid * mid <= v) lo = mid; else hi = mid - 1;
    }
    return lo;
}

// Jupiter's binding to the Sun, ZJ: G M☉ M_J / 2 a_J.
i64 jupiter_binding_zj() {
    return mul_div(mul_div(kJupiterPt * 1000, kGmSunMillion, 2 * kAuKmThousand * 10), 1'000'000, kJupiterOrbitMicroAu);
}
} // namespace

i64 constant_sunlight_orbit(i64 brightness_ppm) { return isqrt(std::max<i64>(brightness_ppm, 0) * 1'000'000); }

i64 binding_zj() {
    // G M☉ M / 2a₀ = 1.327124e20 · M(1e15 kg) · 1e15 / (2 · 1.49598e11) J, in 1e21 J
    return mul_div(kEarthMoonPt * 1000, kGmSunMillion, 2 * kAuKmThousand * 10);
}

i64 widening_zj(i64 orbit_micro_au) {
    if (orbit_micro_au <= 1'000'000) return 0;
    return mul_div(binding_zj(), orbit_micro_au - 1'000'000, orbit_micro_au);
}

Pass pass_by(const Asteroid& a) {
    Pass p;
    // x = r v² / G M, millionths (r in km, v in mm/s: v² / 10¹² in km²/s²)
    const i64 x_ppm = mul_div(a.pass_km * a.speed_mms, a.speed_mms, kGmEarth * 1'000'000);
    p.turn_ppm = mul_div(1'000'000, 1'000'000, 1'000'000 + x_ppm);
    // the asteroid's change of velocity, 2 v sin(δ/2), in mm/s; the Earth's, (m/M) of it, in µm/s
    const i64 dv_mms = 2 * mul_div(a.speed_mms, p.turn_ppm, 1'000'000);
    p.kick_ums = mul_div(dv_mms * 1000, a.mass_pt, kEarthMoonPt);
    p.useful_ums = p.kick_ums * a.along_pct / 100;
    // ΔE = M v Δv: petatonnes × m/s × µm/s is 10⁹ J, so 10⁻¹² ZJ
    p.energy_zj = mul_div(kEarthMoonPt * (kEarthSpeedMms / 1000), p.useful_ums, 1'000'000'000'000);
    // the tide against the Moon's: (m / m_Moon) (d_Moon / d)³
    const i64 ratio_milli = kMoonDistanceKm * 1000 / std::max<i64>(a.pass_km, 1); // d_Moon / d, thousandths
    p.tide_milli = mul_div(mul_div(ratio_milli * ratio_milli, ratio_milli, 1'000'000), a.mass_pt, kMoonPt);
    // the Roche limit: 1.26 (solid) or 2.44 (rubble) R (ρ_Earth / ρ)^⅓
    const i64 cbrt_milli = icbrt(kEarthDensity * 1'000'000'000 / std::max(a.density, 100)); // ×1000
    p.roche_solid_km = kEarthRadiusKm * 126 * cbrt_milli / 100'000;
    p.roche_rubble_km = kEarthRadiusKm * 244 * cbrt_milli / 100'000;
    p.inside_roche = a.pass_km < p.roche_rubble_km;
    return p;
}

WidenedPlan widened_plan(i64 horizon_years, i64 brightness_at_horizon_ppm, const Asteroid& a) {
    WidenedPlan w;
    w.target_micro_au = constant_sunlight_orbit(brightness_at_horizon_ppm);
    w.energy_zj = widening_zj(w.target_micro_au);
    w.pass = pass_by(a);
    w.passes = w.pass.energy_zj > 0 ? (w.energy_zj + w.pass.energy_zj - 1) / w.pass.energy_zj : 0;
    w.years_between = w.passes > 0 ? horizon_years / w.passes : 0;
    // Jupiter pays: its binding G M☉ M_J / 2 a_J, and it moves inwards by a_J ΔE / E_J
    w.jupiter_inward_micro_au = mul_div(kJupiterOrbitMicroAu, w.energy_zj, jupiter_binding_zj());
    return w;
}

DeparturePlan departure_plan(const Asteroid& a, i64 far_micro_au, i64 jupiter_pass_radii, i64 years_between) {
    DeparturePlan d;
    const i64 vc = kEarthSpeedMms;
    // escape: √2 v_c; the far end at Q AU: v_c √(2Q / (1 + Q)) at the near end
    d.straight_mms = isqrt(2 * (vc / 10) * (vc / 10)) * 10 - vc;
    const i64 q = far_micro_au;
    d.to_jupiter_mms = isqrt(mul_div(2 * q, (vc / 10) * (vc / 10), 1'000'000 + q)) * 10 - vc;
    const Pass p = pass_by(a);
    d.passes = p.useful_ums > 0 ? (d.to_jupiter_mms * 1000 + p.useful_ums - 1) / p.useful_ums : 0;
    d.years = d.passes * years_between;
    // the Hill sphere: d (M / 3 M_J)^⅓ at the Jupiter pass
    const i64 pass_km = jupiter_pass_radii * kJupiterRadiusKm;
    const i64 cbrt_milli = icbrt(mul_div(kEarthPt, 1'000'000'000, 3 * kJupiterPt)); // ×1000
    d.hill_km = pass_km * cbrt_milli / 1000;
    d.moon_kept = d.hill_km / 2 > kMoonDistanceKm; // prograde moons stay within about half of it
    d.jupiter_inward_micro_au = mul_div(kJupiterOrbitMicroAu, binding_zj(), jupiter_binding_zj());
    return d;
}

i64 tug_zj_per_orbit(i64 f_milli) {
    // (G M☉ M / 2a) f (R/a)² e: (R/a)² = (6371 / 1.49598e8)² = 1.8137e−9; e = 0.0167
    return mul_div(mul_div(binding_zj(), f_milli, 1000), 18'137 * 167, 100'000'000'000'000'000);
}

i64 tug_years(i64 energy_zj, i64 f_milli) {
    const i64 per = tug_zj_per_orbit(f_milli);
    return per > 0 ? energy_zj / per : 0;
}

i64 earth_spin() { return 5'858'000; } // I ω = 8.034e37 kg m² × 7.2921e−5 /s, in 10²⁷

i64 stream_mass_pt(i64 ppm, i64 speed_mms) {
    // ΔL = L ppm; m = ΔL / (v R): 10²⁷ kg m²/s / (m/s × m) = kg, in 10¹⁵ kg
    const i64 dl = mul_div(earth_spin(), ppm, 1'000'000); // 10²⁷
    return mul_div(dl * 1000, 1'000'000'000, mul_div(speed_mms, kEarthRadiusKm * 1000, 1000));
}

} // namespace ucbid::olap
