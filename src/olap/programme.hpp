// olap: the asteroid programme as it is played (DESIGN.md §15.5, §15.6; roadmap 16).
//
// The orbit ledger (olap/orbit.hpp) reckons what the programme would take; this is the programme once
// it runs. Each steered asteroid in service passes the Earth once a cycle and gives it a kick along its
// path, at the near end of its orbit. The kicks add up, and the orbit follows from their sum, x = Δv / v₀
// of the Earth's speed:
//
//   - the orbit's energy rises by (2x + x²) of the binding (q), so its size is a = 1 / (1 − q) AU;
//   - widening it (the Widened Orbit), the kicks are spread round the orbit and it stays a circle: the
//     sunlight is the star's over a²;
//   - stretching it (Departure), every kick is at the near end, which stays at 1 AU, and the far end
//     goes out to 2a − 1 AU: the sunlight over the year is the star's over a² √(1 − e²), with e = q.
//     It is about half today's once the far end is at 2 AU, an eighth at 6 AU (§15.1). At 6 AU the
//     Earth can meet Jupiter, which throws it out of the solar system; at q = 1 it would leave straight
//     out, by the kicks alone.
//
// Widening, the passes are made only as they are needed to keep today's sunlight a hundred thousand
// years ahead; the asteroids wait out the rest of their cycles at a safe distance. Every pass made is a
// risk: one in ten million that guidance fails and the asteroid strikes, three times that inside the
// Earth's Roche limit, where it may break up; half with the planetary defence's research. One pass in
// ten thousand is a near miss, and the Resilience committee hears of it.
#pragma once

#include "core/time.hpp"
#include "core/types.hpp"
#include "olap/orbit.hpp"

#include <string_view>

namespace ucbid::olap {

enum class Aim : u8 { Widen, Depart };
const char* aim_id(Aim a);   // "widen", "depart": the decision log's
const char* aim_name(Aim a); // "the Widened Orbit", "Departure"
bool aim_from_id(std::string_view id, Aim& out);

constexpr i64 kPassEveryYears = 7'700;   // each asteroid, one pass a cycle (§15.5)
constexpr i64 kLeadYears = 100'000;      // widening: today's sunlight kept this far ahead
constexpr i64 kJupiterFarMicroAu = 6'000'000; // the far end that meets Jupiter (§15.6)
constexpr i64 kJupiterPassRadii = 10;
constexpr i64 kImpactPpb = 100;          // a pass's chance of striking, parts per billion
constexpr i64 kNearMissPpm = 100;        // and of a near miss, parts per million

struct OrbitNow {
    i64 q_ppm = 0;            // the energy added, of the binding, millionths
    i64 a_micro_au = 1'000'000;
    i64 near_micro_au = 1'000'000, far_micro_au = 1'000'000;
    i64 flux_ppm = 1'000'000; // the sunlight over the year, of what 1 AU gets
    bool unbound = false;     // the Earth has left the Sun
};
// The orbit after so many µm/s of kicks along the Earth's path, widening or stretching.
OrbitNow orbit_after(i64 kick_ums, Aim aim);
// The kicks that make a circular orbit of `a_micro_au`; and that stretch the far end to `far_micro_au`.
i64 kick_for_orbit(i64 a_micro_au);
i64 kick_for_far_end(i64 far_micro_au);
// The kicks that keep today's sunlight from a star so bright (millionths of its brightness at the start).
i64 kick_for_sunlight(i64 brightness_ppm);

// The passes one asteroid in service since `since` makes in (from, to].
i64 passes_due(GameSeconds since, GameSeconds from, GameSeconds to);

// A pass's chance of striking the Earth, parts per billion.
i64 impact_ppb(const Pass& p, bool defence);

// The energy the Earth's orbit has gained (ZJ) and how far Jupiter has moved inwards to pay for it.
i64 gained_zj(const OrbitNow& o);
i64 jupiter_inward_micro_au(const OrbitNow& o);

} // namespace ucbid::olap
