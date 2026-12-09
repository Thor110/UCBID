#include "sim/demography.hpp"

#include "sim/hazards.hpp"

#include <algorithm>

namespace ucbid::sim {

namespace {

// A straight line between points, (x, y), in order of x.
template <usize N>
i64 between_points(const std::array<std::array<i64, 2>, N>& pts, i64 x) {
    if (x <= pts[0][0]) return pts[0][1];
    for (usize i = 1; i < N; ++i)
        if (x <= pts[i][0]) return pts[i - 1][1] + (pts[i][1] - pts[i - 1][1]) * (x - pts[i - 1][0]) / (pts[i][0] - pts[i - 1][0]);
    return pts[N - 1][1];
}

} // namespace

i32 tfr_for(i32 development) {
    // the transition (WPP 2024 against the HDI, by country): high and flat while development is low,
    // falling fastest through the middle, below replacement past about 0.80, rising a little at the top
    static constexpr std::array<std::array<i64, 2>, 7> kCurve = {{
        {400, 6200}, {500, 5000}, {600, 3700}, {700, 2500}, {800, 1900}, {880, 1600}, {960, 1750},
    }};
    return static_cast<i32>(between_points(kCurve, development));
}

i32 life_expectancy_for(i32 development) {
    static constexpr std::array<std::array<i64, 2>, 6> kCurve = {{
        {400, 540}, {500, 600}, {600, 670}, {700, 730}, {800, 780}, {960, 880},
    }};
    return static_cast<i32>(between_points(kCurve, development));
}

i32 development_after(i32 start, GameSeconds since) {
    if (since <= 0 || start >= kDevelopmentCeiling) return start;
    const Fixed left = exp_neg(Fixed::ratio(since / kYear, kDevelopmentYears));
    return kDevelopmentCeiling - static_cast<i32>(left.scale(kDevelopmentCeiling - start));
}

i32 tfr_at(i32 development, GameSeconds since_start) {
    const i32 dev = tfr_for(development);
    const Fixed left = exp_neg(Fixed::ratio(std::max<GameSeconds>(since_start, 0) / kYear, kTransitionYears));
    return kReplacementTfr + static_cast<i32>(left.scale(dev - kReplacementTfr));
}

Fixed natural_rate(i32 tfr_milli) {
    return ln_fixed(Fixed::ratio(std::max(tfr_milli, 1), kReplacementTfr)) / Fixed::from_int(kGenerationYears);
}

i64 settles_at(i64 capacity, Fixed room_rate, i32 tfr_milli) {
    if (room_rate <= Fixed::zero()) return capacity;
    const Fixed a = natural_rate(tfr_milli);
    if (a >= Fixed::zero()) return capacity;
    // dN/dt = N (a + b (1 − N/K)) settles at K (a + b) / b
    const Fixed share = std::max((a + room_rate) / room_rate, Fixed::ratio(3, 10));
    return share.scale(capacity);
}

i64 people_after(i64 people, i64 capacity, Fixed room_rate, i32 tfr_milli, Fixed years) {
    if (people <= 0 || years <= Fixed::zero()) return std::max<i64>(people, 0);
    const Fixed a = natural_rate(tfr_milli);
    // the rate it moves at: its room's and its fertility's together, never quite still
    const Fixed r = std::max(a + room_rate, Fixed::ratio(2, 1000));
    const i64 k = std::max<i64>(settles_at(capacity, room_rate, tfr_milli), 1);
    const Fixed e = exp_neg(r * years);
    const i64 denom = people + e.scale(k - people);
    if (denom <= 0) return k;
    return mul_div(k, people, denom);
}

} // namespace ucbid::sim
