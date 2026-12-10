// gen: a planet's star, orbit and clock, from physics (DESIGN.md §10.2 "Random planets"; roadmap 15; the
// night's N15).
//
// A planet is a handful of numbers: its star's mass and age, its orbit, its radius, how much of it is
// sea, how bright its clouds and ground are, how strong its greenhouse is, and how active its crust.
// From them, by the textbook relations, everything the game's long clock needs:
//
//   - the star: L = M⁴ on the main sequence (M in suns, 0.43 to 2; 0.23 M^2.3 below), R = M^0.8, its
//     surface temperature from the two, and its main-sequence life, 10 billion years times M^−2.5;
//   - its brightening (Gough 1981), the Sun's curve stretched to the star's own life: L(t) = L_ref /
//     (1.4 − 0.4 t / T), with T = 4.57 billion years times M^−2.5 the age at which it shines at L_ref;
//   - the planet: its year (Kepler: P² = a³ / M), the sunlight it gets, its equilibrium temperature
//     (278.6 K · S^¼ · (1 − A)^¼) and its surface temperature with its greenhouse (Earth's 33 kelvin,
//     scaled); its mass from its radius for a rocky world (M ∝ R^3.7, Zeng et al. 2016), its gravity
//     and escape velocity;
//   - the stages of the end (§5.1): Earth's, set by the sunlight at which each comes (sim/horizon.hpp),
//     moved for the planet by the runaway greenhouse's threshold, which is lower round cooler stars and
//     higher on heavier planets (Kopparapu et al. 2013, 2014), and by how much of the light it keeps.
//
// Earth's numbers give back Earth: its stages fall in the very years of sim::end_stages(). A random
// planet is drawn where people could live on it now, a little short of the first stage, round a star of
// 0.75 to 1.25 suns between a third and three fifths of the way through its life. All of it is whole
// numbers and Fixed: a planet is part of a world's seed.
#pragma once

#include "core/fixed.hpp"
#include "core/seed.hpp"

#include <array>
#include <string>

namespace ucbid::gen {

struct PlanetParams {
    i64 star_milli = 1000;          // the star's mass, thousandths of the Sun's
    i64 star_age_myr = 4570;        // its age, millions of years
    i64 orbit_micro_au = 1'000'000; // the orbit's radius, millionths of an astronomical unit
    i64 radius_km = 6371;
    i32 water_permille = 710;       // of the surface under the sea
    i32 albedo_permille = 300;      // the light sent back
    i32 greenhouse_permille = 1000; // of Earth's greenhouse warming
    i32 tectonics_permille = 1000;  // of Earth's activity: the crust, its volcanoes and earthquakes
    bool operator==(const PlanetParams&) const = default;
};

PlanetParams earth_params();
// A planet people could live on now, from the seed.
PlanetParams random_params(Seed seed);
// A name for it, of two or three syllables, from the seed.
std::string planet_name(Seed seed);

constexpr usize kStages = 4; // as sim::end_stages()

struct PlanetClock {
    // the star
    i64 luminosity_ppm = 0;       // now, millionths of the Sun's
    i64 star_radius_milli = 0;    // thousandths of the Sun's
    i64 star_kelvin = 0;          // its surface
    i64 main_sequence_myr = 0;    // its life on the main sequence
    i64 left_myr = 0;             // of it, from now
    // the planet
    i64 year_days_milli = 0;      // thousandths of a day
    i64 sunlight_ppm = 0;         // millionths of what Earth gets now
    i64 equilibrium_dk = 0;       // tenths of a kelvin
    i64 surface_dk = 0;
    i64 mass_milli = 0;           // thousandths of Earth's
    i64 gravity_milli = 0;        // thousandths of Earth's
    i64 escape_mps = 0;           // metres a second
    i64 land_km2 = 0;
    // the stages of the end, in years from now (0: already past; capped at the star's main sequence)
    std::array<i64, kStages> stage_years{};
    // how much the planet's thresholds are raised (or lowered) from Earth's, thousandths
    i64 threshold_milli = 1000;
};

PlanetClock planet_clock(const PlanetParams& p);

// The star's brightness so many years from now, in millionths of its brightness now: the Sun's curve
// stretched to its life, (3.5 T − a) / (3.5 T − a − Δ), which for the Sun is sim::sun_brightness_ppm.
i64 brightness_after_ppm(const PlanetParams& p, i64 years);

// A planet's numbers and name as one line of the decision log, and back:
// "name=Zuthnath star=986 age=3666 orbit=916793 radius=6176 water=550 albedo=300 greenhouse=1000
// tectonics=1000 surface=0x..." (the seed its surface was made from, gen/terrain.hpp).
std::string planet_to_text(const PlanetParams& p, const std::string& name, Seed surface);
bool planet_from_text(std::string_view text, PlanetParams& p, std::string& name, Seed& surface);

// The star's class by its surface temperature ("G2", "K4"): a rough guide.
std::string star_class(i64 kelvin);

} // namespace ucbid::gen
