// sim: the regions' profiles and the hazards they face (DESIGN.md §11, §5; the night's N1 and N2).
//
// Every region has a profile, drawn from the seed so that the world as a whole matches the real one's
// statistics: how many of its people live within reach of the coast (about two in five), how many in
// the low-elevation coastal zone, less than ten metres above the sea (about one in nine: McGranahan et
// al. 2007, MacManus et al. 2021), how many on a floodplain a hundred-year flood reaches (about one in
// four: Rentschler et al. 2022), its climate (the Köppen groups, by people), how often the ground
// shakes there, how developed it is (a human development index, 0.400 to 0.960) and how many of its
// people live in towns.
//
// The hazards replace the stand-in's one disaster in 200,000 years. Each is one of three kinds:
//
//   Local hazards (earthquakes, tsunamis, floods, storms, heat waves, droughts and famine, volcanoes,
//   wildfires, landslides) strike a region's people where they live. Their rates are given as how many
//   events kill at least 10, 100, 1,000 ... 1,000,000 people, per century, for every ten million people
//   exposed, at a reference vulnerability (a development index of 0.500); the real record's (EM-DAT,
//   the USGS and NOAA catalogues) heavy tails, a few events in a century doing most of the killing.
//   How many are exposed follows the profile; how many die of those who would have, the region's
//   development (better buildings, hospitals, food stores) and its warnings (forecasts that empty the
//   coast before a storm, but give an earthquake seconds at most).
//
//   Global hazards (pandemics, impacts from space, the great eruptions, the sky's own: a gamma-ray
//   burst or a supernova near enough to strip the ozone) are drawn for the world as a whole, from
//   their real frequencies by size, and come through a warning stage where the real world would have
//   one: an asteroid found decades before it would strike (and, more often than not, pushed aside);
//   a comet found a year or two out; a volcano's unrest months or years before it erupts; a pandemic
//   from its first cases to its peak. What is detected is a threat, kept in the world until it strikes
//   or is turned away, so the player sees it coming.
//
//   The sea rises: not an event but a slow loss of the low coast, from the century's warming and the
//   ice sheets' long response, at a pace the seed chooses within the projections (IPCC AR6, Ch. 9). The
//   people it pushes off the coast move inland (what the region can carry falls); few die of it.
//
// Every figure is a whole number, and every draw comes from the step's seed, region by region: the
// same steps give the same disasters on any number of threads.
#pragma once

#include "core/fixed.hpp"
#include "core/random.hpp"
#include "core/seed.hpp"
#include "core/time.hpp"
#include "core/types.hpp"

#include <array>
#include <string>
#include <vector>

namespace ucbid::sim {

// The Köppen groups: tropical, arid, temperate, continental, polar.
enum class Climate : u8 { Tropical, Arid, Temperate, Continental, Polar, Count };
constexpr usize kClimates = static_cast<usize>(Climate::Count);
const char* climate_name(Climate c); // "tropical"

// How often the ground shakes hard: low, moderate, high, very high (the GEM hazard map's classes).
enum class Seismic : u8 { Low, Moderate, High, VeryHigh, Count };
const char* seismic_name(Seismic s); // "very high"

struct RegionProfile {
    Climate climate = Climate::Temperate;
    Seismic seismic = Seismic::Moderate;
    i32 coast_pct = 40;   // of its people, within 100 km of the coast
    i32 low_pct = 10;     // of its people, less than ten metres above the sea, on the coast
    i32 river_pct = 20;   // of its people, on a floodplain a hundred-year flood reaches
    i32 development = 700; // its human development index, in thousandths
    i32 urban_pct = 60;   // of its people, in towns and cities
    bool operator==(const RegionProfile&) const = default;
};

// A region's profile, from the seed (its own stream: drawing it changes no other figure).
RegionProfile region_profile(Seed world, i32 region);

// The hazards.
enum class Hazard : u8 {
    Earthquake, Tsunami, Flood, Storm, Heat, Drought, Volcano, Wildfire, Landslide, // local
    Pandemic, Impact, Eruption, Sky,                                                   // global
    Count
};
constexpr usize kHazards = static_cast<usize>(Hazard::Count);
constexpr usize kLocalHazards = 9;
const char* hazard_name(Hazard h);   // "earthquakes"
const char* hazard_single(Hazard h); // "an earthquake"

// The thresholds the local rates are counted at: events that kill at least this many.
constexpr std::array<i64, 6> kTiers = {10, 100, 1'000, 10'000, 100'000, 1'000'000};

struct LocalHazard {
    Hazard hazard;
    std::array<i64, 6> per_century; // events killing at least kTiers[k], per century, per 10 million exposed,
                                    // in thousandths of an event
    i32 development_power;          // how steeply development cuts the deaths: vulnerability ∝ (1 − HDI)^power
    i32 warning_pct;                // of the deaths a full warning system saves
    const char* warning;            // how much warning there is, "days"
};
const std::array<LocalHazard, kLocalHazards>& local_hazards();

// Of a region's people, how many are exposed to a local hazard, in thousandths.
i64 exposed_permille(const RegionProfile& p, Hazard h);
// Of those who would die at the reference vulnerability, how many do, in millionths: the region's
// development, then its warnings.
i64 vulnerability_ppm(const RegionProfile& p, Hazard h);
// The expected deaths a year from a local hazard, for a region of so many people: for the risk register.
i64 expected_deaths_per_year(const RegionProfile& p, Hazard h, i64 population);
// How likely, in millionths, that a region has at least one event killing 1,000 or more in a year.
i64 chance_of_1000_ppm(const RegionProfile& p, Hazard h, i64 population);

// A global threat, detected and coming (impacts, great eruptions, pandemics).
struct Threat {
    Hazard hazard = Hazard::Impact;
    u8 cls = 0;                // its class in global_classes()
    i32 region = -1;           // where it strikes hardest, or -1 for the world
    i32 size = 0;              // an impactor's diameter in metres; an eruption's VEI; a pandemic's class
    GameSeconds detected = 0;
    GameSeconds strikes = 0;
    i64 world_ppm = 0;         // of the world's people it would kill, in millionths
    i64 region_ppm = 0;        // and of its own region's, besides
    bool turned_away = false;  // deflected: it will pass
    bool operator==(const Threat&) const = default;
};
std::string threat_text(const Threat& t); // "a 400 m asteroid, found 37 years out"

// The global hazards' rates, per million years, of their classes: for the risk register and the draw.
struct GlobalClass {
    Hazard hazard;
    i32 size;                  // as in Threat
    i64 lead_lo_days, lead_hi_days; // the warning: from detection to strike
    i64 world_lo_ppm, world_hi_ppm; // what it kills of the world, unwarned
    i64 region_lo_ppm, region_hi_ppm; // and of the region it strikes, besides
    i32 deflect_pct;           // how often a found impactor is turned away
    i32 hit_pct;               // how often it strikes where people live, besides the world's share
    const char* what;          // "a 400 m asteroid"
    i64 per_gyr;               // how many a billion years (per_myr is this over a thousand)
};
const std::vector<GlobalClass>& global_classes();

// The sea (IPCC AR6): how far it has risen, in millimetres, so many seconds after the start, for a
// world whose seed chose its long rise.
struct SeaScenario {
    i64 committed_mm = 6'000;  // where it would settle, millennia on
    i64 timescale_years = 2'000; // e-folding
    i64 start_mm = 600;        // already risen by 2126, over 2000's level
    bool operator==(const SeaScenario&) const = default;
};
SeaScenario sea_scenario(Seed world);
i64 sea_rise_mm(const SeaScenario& s, GameSeconds since_start);
// Of a region's low coast, how much is lost to a rise of so many millimetres, in thousandths of what
// the region carries: all of the zone below ten metres is gone by ten metres, less what defences
// hold (the more developed, the more is held, while the rise is under two metres).
i64 sea_lost_permille(const RegionProfile& p, i64 rise_mm);

// The draws.
// (exp_neg and isqrt are core's now: core/fixed.hpp.)
// A Poisson count with the mean given (a normal approximation past 12; never negative).
i64 poisson(Rng& rng, Fixed mean);
// A draw spread evenly in the logarithm between lo and hi (positive).
i64 log_uniform(Rng& rng, i64 lo, i64 hi);

// The mean of log_uniform(lo, hi), worked out from the same steps it draws from.
i64 log_uniform_mean(i64 lo, i64 hi);

// What a local hazard did to a region over a span of time.
struct Struck {
    Hazard hazard = Hazard::Earthquake;
    i64 deaths = 0;       // in the events that fell in the span
    i64 largest = 0;      // the worst single event's
    i64 saved = 0;        // what the warnings saved, in the worst event
    i64 events = 0;       // that killed ten or more
};
// The local hazards over `years`, for a region of `people`: the events, drawn tier by tier, each its
// own size (past 32 in a tier, the rest at the tier's mean). Only hazards that struck are returned.
std::vector<Struck> strike_local(const RegionProfile& p, i64 people, Fixed years, Rng& rng);

} // namespace ucbid::sim
