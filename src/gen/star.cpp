#include "gen/star.hpp"

#include "core/random.hpp"
#include "core/text.hpp"

#include <algorithm>

namespace ucbid::gen {

namespace {

Fixed fx(i64 n, i64 d) { return Fixed::ratio(n, d); }
Fixed sq(Fixed x) { return x * x; }

// The years after the start at which Earth's stages come (sim::end_stages(); tests hold them equal), and
// the Sun's brightness then, which is the sunlight each stage comes at.
constexpr std::array<i64, kStages> kEarthStageYears{500'000'000, 1'080'000'000, 1'100'000'000, 1'200'000'000};
constexpr i64 kSunAge = 4'570'000'000;
constexpr i64 kSunKelvin = 5772;

Fixed stage_sunlight(usize i) { // 5 t☉ / (5 t☉ − 2 Δt), as sim::sun_brightness_ppm
    return fx(5 * kSunAge, 5 * kSunAge - 2 * kEarthStageYears[i]);
}

struct Star {
    Fixed mass, l_ref, stretch, l_now, radius;
    i64 t_years = 0, life_myr = 0, age_years = 0, kelvin = 0;
};

Star star_of(const PlanetParams& p) {
    Star s;
    s.mass = fx(std::clamp<i64>(p.star_milli, 100, 2000), 1000);
    s.l_ref = s.mass < fx(43, 100) ? fx(23, 100) * pow_fixed(s.mass, fx(23, 10)) : sq(sq(s.mass));
    s.stretch = pow_fixed(s.mass, -fx(5, 2)); // M^−2.5: the star's life against the Sun's
    s.t_years = s.stretch.scale(kSunAge);
    s.life_myr = s.stretch.scale(10'000);
    s.age_years = p.star_age_myr * 1'000'000;
    const Fixed x = fx(s.age_years, s.t_years);
    s.l_now = s.l_ref / (fx(14, 10) - fx(4, 10) * x);
    s.radius = pow_fixed(s.mass, fx(8, 10));
    s.kelvin = pow_fixed(s.l_now / sq(s.radius), fx(1, 4)).scale(kSunKelvin);
    return s;
}

// How much of the light it keeps against Earth, with its greenhouse: (1 − A) / 0.7 · (h / 1.129)⁴.
Fixed climate_of(const PlanetParams& p) {
    const i64 h_milli = 1000 + 129 * i64{p.greenhouse_permille} / 1000;
    return fx(1000 - p.albedo_permille, 700) * sq(sq(fx(h_milli, 1129)));
}

Fixed planet_mass(const PlanetParams& p) { return pow_fixed(fx(p.radius_km, 6371), fx(37, 10)); }

// The runaway greenhouse's threshold against Earth's (Kopparapu et al. 2013, 2014): lower round cooler
// stars, higher on heavier planets.
Fixed threshold_of(const Star& s, Fixed mass) {
    const i64 d = s.kelvin - kSunKelvin;
    // S = 1.107 + 1.332e−4 d + 1.58e−8 d², in millionths
    const i64 s_ppm = 1'107'000 + 1332 * d / 10 + 158 * d * d / 10'000;
    const Fixed by_star = fx(std::max<i64>(s_ppm, 500'000), 1'107'000);
    const Fixed by_mass = Fixed::one() + fx(456, 10'000) * ln_fixed(mass);
    return by_star * by_mass;
}

} // namespace

PlanetParams earth_params() { return {}; }

PlanetParams random_params(Seed seed) {
    Rng rng(seed.child("planet"));
    auto between = [&](i64 lo, i64 hi) { return lo + static_cast<i64>(rng.below(static_cast<u64>(hi - lo + 1))); };
    PlanetParams p;
    p.star_milli = between(750, 1250);
    const i64 life_myr = pow_fixed(fx(p.star_milli, 1000), -fx(5, 2)).scale(10'000);
    p.star_age_myr = life_myr * between(300, 600) / 1000;
    p.radius_km = between(5100, 8900);
    p.water_permille = static_cast<i32>(between(500, 900));
    p.albedo_permille = static_cast<i32>(between(250, 350));
    p.greenhouse_permille = static_cast<i32>(between(800, 1200));
    p.tectonics_permille = static_cast<i32>(between(500, 1500));
    // the orbit: where it gets a little less than the first stage's light (Earth: 0.956 of it)
    const Star s = star_of(p);
    const Fixed want = stage_sunlight(0) * threshold_of(s, planet_mass(p)) * fx(between(920, 985), 1000);
    const Fixed a2 = s.l_now * climate_of(p) / want; // a² in AU²
    p.orbit_micro_au = isqrt(a2.raw()) * 1'000'000 >> 16;
    return p;
}

std::string planet_name(Seed seed) {
    static constexpr std::array<const char*, 16> kOnset{"T", "K", "S", "V", "M", "R", "L", "N", "Th", "D", "Br", "Kh", "Z", "P", "Ar", "El"};
    static constexpr std::array<const char*, 8> kVowel{"a", "e", "i", "o", "u", "ae", "ia", "y"};
    static constexpr std::array<const char*, 8> kCoda{"", "n", "r", "s", "th", "l", "m", "x"};
    Rng rng(seed.child("planet-name"));
    const u64 syllables = 2 + rng.below(2);
    std::string name;
    for (u64 k = 0; k < syllables; ++k) {
        std::string onset = kOnset[rng.below(kOnset.size())];
        if (k > 0) onset[0] = static_cast<char>(onset[0] - 'A' + 'a');
        name += onset;
        name += kVowel[rng.below(kVowel.size())];
        if (k + 1 == syllables || rng.below(3) == 0) name += kCoda[rng.below(kCoda.size())];
    }
    return name;
}

PlanetClock planet_clock(const PlanetParams& p) {
    PlanetClock c;
    const Star s = star_of(p);
    c.luminosity_ppm = s.l_now.scale(1'000'000);
    c.star_radius_milli = s.radius.scale(1000);
    c.star_kelvin = s.kelvin;
    c.main_sequence_myr = s.life_myr;
    c.left_myr = std::max<i64>(0, s.life_myr - p.star_age_myr);

    const Fixed a = fx(std::max<i64>(p.orbit_micro_au, 1000), 1'000'000);
    c.year_days_milli = pow_fixed(a * sq(a) / s.mass, fx(1, 2)).scale(365'250);
    const Fixed sun = s.l_now / sq(a);
    c.sunlight_ppm = sun.scale(1'000'000);
    const Fixed teq = pow_fixed(sun * fx(1000 - p.albedo_permille, 1000), fx(1, 4));
    c.equilibrium_dk = teq.scale(2786);
    c.surface_dk = c.equilibrium_dk * (1000 + 129 * i64{p.greenhouse_permille} / 1000) / 1000;
    const Fixed mass = planet_mass(p), r = fx(p.radius_km, 6371);
    c.mass_milli = mass.scale(1000);
    c.gravity_milli = (mass / sq(r)).scale(1000);
    c.escape_mps = pow_fixed(mass / r, fx(1, 2)).scale(11'186);
    c.land_km2 = p.radius_km * p.radius_km * 12'566 / 1000 * (1000 - p.water_permille) / 1000;

    // the stages: the light each comes at, moved by the planet's threshold and climate, and the time the
    // star takes to brighten to it: t = T (3.5 − 2.5 L_ref / L)
    const Fixed k = threshold_of(s, mass), climate = climate_of(p);
    c.threshold_milli = k.scale(1000);
    const i64 left_years = c.left_myr * 1'000'000;
    for (usize i = 0; i < kStages; ++i) {
        const Fixed l_needed = stage_sunlight(i) * k * sq(a) / climate;
        if (l_needed <= s.l_now) {
            c.stage_years[i] = 0;
            continue;
        }
        const Fixed f = fx(7, 2) - fx(5, 2) * (s.l_ref / l_needed);
        const i64 t = f.scale(s.t_years);
        c.stage_years[i] = std::clamp<i64>(t - s.age_years, 0, left_years);
    }
    return c;
}

i64 brightness_after_ppm(const PlanetParams& p, i64 years) {
    const Star s = star_of(p);
    const i64 room = 7 * s.t_years / 2 - s.age_years; // 3.5 T − a
    const i64 left = std::max<i64>(room / 100, room - std::max<i64>(0, years)); // never past its end
    return mul_div(1'000'000, room, left);
}

std::string planet_to_text(const PlanetParams& p, const std::string& name, Seed surface) {
    return "name=" + name + " star=" + std::to_string(p.star_milli) + " age=" + std::to_string(p.star_age_myr) +
           " orbit=" + std::to_string(p.orbit_micro_au) + " radius=" + std::to_string(p.radius_km) +
           " water=" + std::to_string(p.water_permille) + " albedo=" + std::to_string(p.albedo_permille) +
           " greenhouse=" + std::to_string(p.greenhouse_permille) + " tectonics=" + std::to_string(p.tectonics_permille) +
           " surface=" + hex_u64(surface.value);
}

bool planet_from_text(std::string_view text, PlanetParams& p, std::string& name, Seed& surface) {
    p = PlanetParams{};
    int seen = 0;
    for (const std::string_view word : split_words(text)) {
        const usize eq = word.find('=');
        if (eq == std::string_view::npos) return false;
        const std::string_view key = word.substr(0, eq), value = word.substr(eq + 1);
        if (key == "name") {
            name = std::string(value);
            seen |= 1;
            continue;
        }
        if (key == "surface") {
            const auto v = parse_hex_u64(value);
            if (!v) return false;
            surface = Seed{*v};
            seen |= 2;
            continue;
        }
        const auto n = parse_i64(value);
        if (!n || *n <= 0) return false;
        if (key == "star") p.star_milli = *n;
        else if (key == "age") p.star_age_myr = *n;
        else if (key == "orbit") p.orbit_micro_au = *n;
        else if (key == "radius") p.radius_km = *n;
        else if (key == "water") p.water_permille = static_cast<i32>(*n);
        else if (key == "albedo") p.albedo_permille = static_cast<i32>(*n);
        else if (key == "greenhouse") p.greenhouse_permille = static_cast<i32>(*n);
        else if (key == "tectonics") p.tectonics_permille = static_cast<i32>(*n);
        else return false;
    }
    return seen == 3 && p.star_milli >= 100 && p.star_milli <= 2000 && p.water_permille < 1000 && p.albedo_permille < 1000;
}

std::string star_class(i64 kelvin) {
    struct Band { i64 hot; char letter; };
    // each class from its coolest up to the next one's; within a class, 0 is the hottest and 9 the coolest
    static constexpr std::array<Band, 5> kBands{{{7'500, 'A'}, {6'000, 'F'}, {5'200, 'G'}, {3'700, 'K'}, {2'400, 'M'}}};
    i64 top = 10'000;
    for (const Band& b : kBands) {
        if (kelvin >= b.hot) {
            const i64 sub = std::clamp<i64>((top - kelvin) * 10 / (top - b.hot), 0, 9);
            return std::string(1, b.letter) + std::to_string(sub);
        }
        top = b.hot;
    }
    return "M9";
}

} // namespace ucbid::gen
