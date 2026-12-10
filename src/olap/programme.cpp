#include "olap/programme.hpp"

#include "core/fixed.hpp"

#include <algorithm>

namespace ucbid::olap {

namespace {
constexpr i64 kM = 1'000'000;
constexpr i64 kV0Ums = kEarthSpeedMms * 1000; // the Earth's speed, µm/s

// x (millionths) for q (millionths): x = √(1 + q) − 1.
i64 x_for_q(i64 q_ppm) { return isqrt((kM + q_ppm) * kM) - kM; }
i64 kick_for_q(i64 q_ppm) { return q_ppm <= 0 ? 0 : mul_div(x_for_q(q_ppm), kV0Ums, kM); }
} // namespace

const char* aim_id(Aim a) { return a == Aim::Depart ? "depart" : "widen"; }
const char* aim_name(Aim a) { return a == Aim::Depart ? "Departure" : "the Widened Orbit"; }
bool aim_from_id(std::string_view id, Aim& out) {
    if (id == "widen") return out = Aim::Widen, true;
    if (id == "depart") return out = Aim::Depart, true;
    return false;
}

OrbitNow orbit_after(i64 kick_ums, Aim aim) {
    OrbitNow o;
    if (kick_ums <= 0) return o;
    // x = Δv / v₀ in billionths, then q = 2x + x² in millionths
    const i64 x_ppb = mul_div(kick_ums, 1'000'000'000, kV0Ums);
    o.q_ppm = (2 * x_ppb + mul_div(x_ppb, x_ppb, 1'000'000'000)) / 1000;
    if (o.q_ppm >= kM) {
        o.unbound = true;
        o.a_micro_au = o.far_micro_au = 0;
        o.flux_ppm = 0;
        return o;
    }
    const i64 rest = kM - o.q_ppm; // 1 − q
    o.a_micro_au = mul_div(kM, kM, rest);
    if (aim == Aim::Widen) {
        o.near_micro_au = o.far_micro_au = o.a_micro_au;
        o.flux_ppm = mul_div(rest, rest, kM);
    } else {
        o.near_micro_au = kM;
        o.far_micro_au = 2 * o.a_micro_au - kM;
        // (1 − q)² / √((1 − q)(1 + q))
        o.flux_ppm = mul_div(rest, rest, std::max<i64>(1, isqrt(rest * (kM + o.q_ppm))));
    }
    return o;
}

i64 kick_for_orbit(i64 a_micro_au) {
    if (a_micro_au <= kM) return 0;
    return kick_for_q(kM - mul_div(kM, kM, a_micro_au));
}

i64 kick_for_far_end(i64 far_micro_au) {
    if (far_micro_au <= kM) return 0;
    // a = (1 + Q) / 2, so q = (Q − 1) / (Q + 1)
    return kick_for_q(mul_div(far_micro_au - kM, kM, far_micro_au + kM));
}

i64 kick_for_sunlight(i64 brightness_ppm) { return kick_for_orbit(constant_sunlight_orbit(brightness_ppm)); }

i64 passes_due(GameSeconds since, GameSeconds from, GameSeconds to) {
    if (since < 0 || to <= since || to <= from) return 0;
    const GameSeconds cycle = kPassEveryYears * kYear;
    const i64 before = from <= since ? 0 : (from - since) / cycle;
    return (to - since) / cycle - before;
}

i64 impact_ppb(const Pass& p, bool defence) {
    i64 ppb = kImpactPpb * (p.inside_roche ? 3 : 1);
    return defence ? ppb / 2 : ppb;
}

i64 gained_zj(const OrbitNow& o) { return mul_div(binding_zj(), std::min<i64>(o.q_ppm, 4 * kM), kM); }

i64 jupiter_inward_micro_au(const OrbitNow& o) {
    // unbinding the Earth moves Jupiter so far (departure_plan's); a part of it, in proportion
    static const i64 whole = departure_plan(Asteroid{}, kJupiterFarMicroAu, kJupiterPassRadii, kPassEveryYears).jupiter_inward_micro_au;
    return mul_div(whole, gained_zj(o), std::max<i64>(1, binding_zj()));
}

} // namespace ucbid::olap
