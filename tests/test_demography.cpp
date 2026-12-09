// How the regions' people grow and shrink (the night's N3).
#include "test.hpp"

#include "sim/demography.hpp"
#include "sim/world.hpp"

#include <cmath>

using namespace ucbid;
using namespace ucbid::sim;

TEST("demography", "the transition: fertility falls and lives lengthen with development") {
    CHECK(tfr_for(450) > 5000);
    CHECK(tfr_for(700) >= 2300 && tfr_for(700) <= 2700);
    CHECK(tfr_for(880) < kReplacementTfr);
    for (i32 d = 400; d < 880; d += 20) CHECK(tfr_for(d + 20) <= tfr_for(d));
    for (i32 d = 400; d < 960; d += 20) CHECK(life_expectancy_for(d + 20) >= life_expectancy_for(d));
    CHECK(life_expectancy_for(450) < 600);
    CHECK(life_expectancy_for(950) > 850);
    // development rises towards its ceiling, and never past it
    CHECK_EQ(development_after(500, 0), 500);
    CHECK(development_after(500, kYear * 100) > 700);
    CHECK(development_after(500, kYear * 10'000) <= kDevelopmentCeiling);
    CHECK(development_after(500, kYear * 10'000) >= kDevelopmentCeiling - 1);
    // fertility comes back towards replacement over the centuries, from either side
    CHECK(std::abs(tfr_at(450, kYear * 5000) - kReplacementTfr) <= 5);
    CHECK(std::abs(tfr_at(900, kYear * 5000) - kReplacementTfr) <= 5);
    CHECK(tfr_at(450, 0) == tfr_for(450));
}

TEST("demography", "logarithms, and the rate fertility gives") {
    for (const double x : {0.25, 0.5, 1.0, 2.1, 3.0, 10.0, 1000.0}) {
        const Fixed f = Fixed::ratio(static_cast<i64>(x * 1000), 1000);
        CHECK(std::abs(ln_fixed(f).to_double() - std::log(x)) < 1e-6);
    }
    CHECK(natural_rate(kReplacementTfr) == Fixed::zero());
    // a TFR of 4.2 doubles a population in a generation: ln 2 / 29 a year, 2.4%
    CHECK(std::abs(natural_rate(4200).to_double() - std::log(2.0) / 29) < 1e-6);
    CHECK(natural_rate(1600) < Fixed::zero());
}

TEST("demography", "people grow towards where they settle, the same whatever the steps") {
    const Fixed room = Fixed::ratio(2, 100);
    // at replacement: towards all of the room
    CHECK_EQ(settles_at(100'000'000, room, kReplacementTfr), i64{100'000'000});
    // below it: lower, never under three tenths
    CHECK(settles_at(100'000'000, room, 1600) < 100'000'000);
    CHECK(std::abs(settles_at(100'000'000, room, 300) - 30'000'000) <= 1);
    // one step of a century, or a hundred of a year, alike within a thousandth
    i64 a = 20'000'000, b = 20'000'000;
    a = people_after(a, 100'000'000, room, 2500, Fixed::from_int(100));
    for (int y = 0; y < 100; ++y) b = people_after(b, 100'000'000, room, 2500, Fixed::one());
    CHECK(std::abs(a - b) * 1000 <= a);
    CHECK(a > 20'000'000 && a <= 100'000'000);
    // past what it can carry, it shrinks back
    CHECK(people_after(150'000'000, 100'000'000, room, kReplacementTfr, Fixed::from_int(50)) < 150'000'000);
    // and a million years later it is where it settles
    CHECK(std::abs(people_after(5, 100'000'000, room, kReplacementTfr, Fixed::from_int(1'000'000)) - 100'000'000) <= 1);
}

TEST("demography", "in the world: development rises, fertility falls towards replacement, the people settle") {
    World w = World::create(Seed{5}, 8);
    std::vector<Event> ev;
    i64 start = w.total_population(), peak = start;
    i32 first_dev = 0;
    for (const Region& g : w.regions()) first_dev += g.profile.development;
    for (int y = 0; y < 300; ++y) {
        w.step(kYear, ev);
        peak = std::max(peak, w.total_population());
    }
    i32 dev = 0;
    for (const Region& g : w.regions()) {
        dev += g.profile.development;
        CHECK(g.tfr_milli >= 1500 && g.tfr_milli <= 2600);
        CHECK(g.life_tenths >= 780);
    }
    CHECK(dev > first_dev);
    CHECK(peak > start); // it grew first, as the less developed did
    for (int k = 0; k < 20; ++k) w.step(kYear * 500, ev);
    for (const Region& g : w.regions()) {
        CHECK(std::abs(g.tfr_milli - kReplacementTfr) <= 5);
        CHECK(g.population * 100 >= g.capacity * 90); // nearly full again, less the disasters'
    }
}

#include "sim/food.hpp"

TEST("demography", "food: the sun's benches by latitude, the deep farms' power") {
    // a 5 km pit's level of benches: about 310 hectares
    CHECK(bench_hectares(5000) >= 300 && bench_hectares(5000) <= 320);
    // 20 a hectare at the equator, about 5 at 60°, none at the pole
    CHECK_EQ(sun_people_per_ha_tenths(0), i64{200});
    CHECK(sun_people_per_ha_tenths(60'000'000) >= 49 && sun_people_per_ha_tenths(60'000'000) <= 51);
    CHECK(sun_people_per_ha_tenths(90'000'000) <= 1);
    CHECK(sun_fed(2, 5000, 0) > 3 * sun_fed(2, 5000, 60000000));
    // 2,500 kcal a day is 121 W; at 1.5%, crops under LEDs take 8 kW a person
    CHECK_EQ(kKcalPerDay * 4184 / 86400, kFoodW);
    CHECK(std::abs(kLedCropsW - kFoodW * 1000 / 15) <= 1);
    CHECK_EQ(kDeepFarmsW, (kLedCropsW * 4 + kMicrobialW) / 5);
    CHECK_EQ(kBetterLedsW, (kFoodW * 1000 / 25 * 4 + kMicrobialW) / 5); // at 2.5%
    CHECK(deep_food_w(true, false) == kBetterLedsW && deep_food_w(false, false) == kDeepFarmsW);
    // the sun's first
    CHECK_EQ(food_w(1000, 1000, kDeepFarmsW), i64{0});
    CHECK_EQ(food_w(1000, 400, kDeepFarmsW), 600 * kDeepFarmsW);
    CHECK(food_w(1000, 400, deep_food_w(false, true)) < food_w(1000, 400, kDeepFarmsW) / 9);
    // and the power: what it feeds and houses
    const i64 base = 500;
    CHECK_EQ(people_for_power(base * 100, base, 200, kDeepFarmsW), i64{100});
    const i64 n = people_for_power(1'000'000'000, base, 200, kDeepFarmsW);
    CHECK(200 * base + (n - 200) * (base + kDeepFarmsW) <= 1'000'000'000);
    CHECK(200 * base + (n + 1 - 200) * (base + kDeepFarmsW) > 1'000'000'000);
}
