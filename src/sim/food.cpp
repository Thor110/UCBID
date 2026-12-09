#include "sim/food.hpp"

#include "core/fixed.hpp"
#include "core/trig.hpp"

#include <algorithm>

namespace ucbid::sim {

i64 bench_hectares(i32 pit_radius_m) {
    // a ring round the wall: 2π r times the bench's width, in hectares (r the mouth's, less the bench)
    const i64 r = std::max<i64>(pit_radius_m - kBenchWidthM, 0);
    return r * kBenchWidthM * 628'318 / 100'000 / 10'000;
}

i64 sun_people_per_ha_tenths(i32 lat_udeg) {
    const SinCos sc = sin_cos(static_cast<i64>(lat_udeg) * 1000);
    const i64 cos2 = q_mul(sc.cos, sc.cos); // Q60
    return mul_div(kSunPeoplePerHaAtEquator * 10, cos2, i64{1} << 60);
}

i64 sun_fed(i32 levels, i32 pit_radius_m, i32 lat_udeg) {
    if (levels <= 0 || pit_radius_m <= 0) return 0;
    const i64 ha = bench_hectares(pit_radius_m) * levels;
    return ha * sun_people_per_ha_tenths(lat_udeg) * (100 - kPitShadePct) / 1000;
}

i64 deep_food_w(bool better_leds, bool electrosynthetic) {
    return electrosynthetic ? kElectrosyntheticW : better_leds ? kBetterLedsW : kDeepFarmsW;
}

i64 food_w(i64 people, i64 sun, i64 deep_w) { return std::max<i64>(people - std::max<i64>(sun, 0), 0) * deep_w; }

i64 people_for_power(i64 power_w, i64 base_w, i64 sun, i64 deep_w) {
    if (power_w <= 0 || base_w <= 0) return 0;
    sun = std::max<i64>(sun, 0);
    if (power_w <= sun * base_w) return power_w / base_w;
    return sun + (power_w - sun * base_w) / (base_w + deep_w);
}

} // namespace ucbid::sim
