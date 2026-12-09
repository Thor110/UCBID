// sim: food for the people below ground (DESIGN.md §11.2, §11.4; the night's N4).
//
// A person needs about 2,100 kcal a day eaten, and 2,500 grown (a fifth is lost between the field and
// the plate): 121 watts, round the clock, of food energy, with 60 to 75 g of protein in it. Where it
// comes from decides what it costs:
//
//   Sunlit benches. The pit's terraces, open to the sky: each level is a ring of benches 100 m wide
//   round the pit's wall (a 5 km pit: about 310 ha a level). Intensive, mixed cropping with legumes and
//   a little livestock feeds 15 to 20 people a hectare where the sun is high and the season long, far
//   fewer at high latitude (it follows cos² of the latitude: about 5 a hectare at 60°N); the pit's
//   walls shade a fifth of it. The soil is the printers' compost.
//
//   Deep farms: crops under LEDs, in halls. Light to food is the bottleneck: the best LEDs turn 60% of
//   their power into light, and a crop turns at most a few per cent of that light into what we eat;
//   NASA's and later work on wheat in vertical farms (Asseng et al. 2020) puts electricity to food at
//   1 to 2%. At 1.5%: 8.1 kW a person, every hour of every day. With the protein from bacteria grown on
//   hydrogen (Solar Foods' Solein, Leger et al. 2021: electricity to food at about 15%) for a fifth of
//   the diet: 6.6 kW a person. Established: it is done today, if dearly.
//
//   Electrosynthetic food (research: speculative today): protein from those bacteria, and fats and
//   sugars made from CO₂ and hydrogen without a plant (David et al. 2024's fats; electro-agriculture's
//   acetate), at about a fifth of the power: 700 W a person, once researched.
//
// So the First Centre's food is a power question: what the sun gives on its benches is free; the rest
// is power the grid (or the geothermal plants) must find, before the dig gets any.
#pragma once

#include "core/types.hpp"

namespace ucbid::sim {

constexpr i64 kFoodW = 121;              // 2,500 kcal a day, in watts
constexpr i64 kKcalPerDay = 2500;
constexpr i64 kProteinGPerDay = 75;
constexpr i64 kBenchWidthM = 100;        // a terrace level's benches, measured across
constexpr i64 kSunPeoplePerHaAtEquator = 20;
constexpr i64 kPitShadePct = 20;
constexpr i64 kLedCropsW = 8067;         // a person fed by crops under LEDs (1.5%)
constexpr i64 kMicrobialW = 807;         // and by microbial protein (15%), for the whole diet's worth
constexpr i64 kDeepFarmsW = 6615;        // the deep farms' mix: four fifths crops, a fifth microbial protein
constexpr i64 kBetterLedsW = 4033;       // the mix once brighter LEDs and better crops are researched (2.5%)
constexpr i64 kElectrosyntheticW = 700;  // electrosynthetic food, once researched

// A terrace level's benches, in hectares, round a pit of this radius.
i64 bench_hectares(i32 pit_radius_m);
// People a hectare of sunlit bench feeds, at a latitude (micro-degrees), in tenths.
i64 sun_people_per_ha_tenths(i32 lat_udeg);
// People the sunlit benches feed: so many levels, in a pit of this radius, at a latitude.
i64 sun_fed(i32 levels, i32 pit_radius_m, i32 lat_udeg);
// The power the rest of the people's food takes, in watts a person, by what has been researched.
i64 deep_food_w(bool better_leds, bool electrosynthetic);
// What feeding `people` takes in power, the sun's first: `sun` of them fed by the benches, the rest at
// `deep_w` a person.
i64 food_w(i64 people, i64 sun, i64 deep_w);
// How many people a power feeds, as well as housing them (`base_w` a person besides their food).
i64 people_for_power(i64 power_w, i64 base_w, i64 sun, i64 deep_w);

} // namespace ucbid::sim
