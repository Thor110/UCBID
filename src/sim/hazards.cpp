#include "sim/hazards.hpp"

#include "core/time.hpp"

#include <algorithm>

namespace ucbid::sim {

const char* climate_name(Climate c) {
    switch (c) {
    case Climate::Tropical: return "tropical";
    case Climate::Arid: return "arid";
    case Climate::Temperate: return "temperate";
    case Climate::Continental: return "continental";
    case Climate::Polar: return "polar";
    case Climate::Count: break;
    }
    return "?";
}

const char* seismic_name(Seismic s) {
    switch (s) {
    case Seismic::Low: return "low";
    case Seismic::Moderate: return "moderate";
    case Seismic::High: return "high";
    case Seismic::VeryHigh: return "very high";
    case Seismic::Count: break;
    }
    return "?";
}

namespace {

// A draw from weights (they need not sum to anything).
template <usize N>
usize pick(Rng& rng, const std::array<i64, N>& weights) {
    i64 total = 0;
    for (i64 w : weights) total += w;
    i64 r = rng.between(0, total - 1);
    for (usize i = 0; i < N; ++i) {
        if (r < weights[i]) return i;
        r -= weights[i];
    }
    return N - 1;
}

i64 clamp_i(i64 v, i64 lo, i64 hi) { return std::max(lo, std::min(hi, v)); }

} // namespace

RegionProfile region_profile(Seed world, i32 region) {
    Rng rng(world.child("profile").child(static_cast<u64>(region)));
    RegionProfile p;
    // the Köppen groups by the people who live in them (Kottek et al. 2006 with the 2020 population
    // grid): about two in five tropical, one in seven arid, three in ten temperate, one in six
    // continental, hardly any polar
    p.climate = static_cast<Climate>(pick(rng, std::array<i64, kClimates>{38, 14, 30, 17, 1}));
    // the shaking (GEM's map): two in five live where it is low, a quarter moderate, a fifth high,
    // the rest very high
    p.seismic = static_cast<Seismic>(pick(rng, std::array<i64, 4>{40, 25, 22, 13}));
    // the coast: a fifth of regions are (nearly) landlocked; the rest have a fifth to four fifths of
    // their people near it. Two in five in all.
    p.coast_pct = rng.between(0, 99) < 20 ? static_cast<i32>(rng.between(1, 12)) : static_cast<i32>(rng.between(20, 80));
    // the low-elevation coastal zone: a share of those near the coast, one in nine of everyone in all
    p.low_pct = static_cast<i32>(p.coast_pct * rng.between(8, 45) / 100);
    p.river_pct = static_cast<i32>(rng.between(5, 38)); // one in four on a hundred-year floodplain
    // development: a century on from 2020's spread (0.38 to 0.96, a mean by people of about 0.73),
    // the poorest caught up a little: the mean of two draws, between 0.420 and 0.960
    p.development = static_cast<i32>((rng.between(420, 960) + rng.between(420, 960)) / 2);
    if (p.climate == Climate::Polar) p.development = std::max(p.development, 800); // few, and well kept
    // towns: in step with development, give or take (in 2020, 57% of all; 75% or so by 2126)
    p.urban_pct = static_cast<i32>(clamp_i(45 + (p.development - 420) * 50 / 540 + rng.between(-10, 10), 15, 97));
    return p;
}

const char* hazard_name(Hazard h) {
    switch (h) {
    case Hazard::Earthquake: return "earthquakes";
    case Hazard::Tsunami: return "tsunamis";
    case Hazard::Flood: return "floods";
    case Hazard::Storm: return "storms";
    case Hazard::Heat: return "heat waves";
    case Hazard::Drought: return "droughts and famine";
    case Hazard::Volcano: return "volcanoes";
    case Hazard::Wildfire: return "wildfires";
    case Hazard::Landslide: return "landslides";
    case Hazard::Pandemic: return "pandemics";
    case Hazard::Impact: return "impacts from space";
    case Hazard::Eruption: return "great eruptions";
    case Hazard::Sky: return "the sky: bursts and supernovae";
    case Hazard::Count: break;
    }
    return "?";
}

const char* hazard_single(Hazard h) {
    switch (h) {
    case Hazard::Earthquake: return "an earthquake";
    case Hazard::Tsunami: return "a tsunami";
    case Hazard::Flood: return "a flood";
    case Hazard::Storm: return "a storm";
    case Hazard::Heat: return "a heat wave";
    case Hazard::Drought: return "a drought";
    case Hazard::Volcano: return "an eruption";
    case Hazard::Wildfire: return "a wildfire";
    case Hazard::Landslide: return "a landslide";
    case Hazard::Pandemic: return "a pandemic";
    case Hazard::Impact: return "an impact";
    case Hazard::Eruption: return "a great eruption";
    case Hazard::Sky: return "a burst from the sky";
    case Hazard::Count: break;
    }
    return "?";
}

const std::array<LocalHazard, kLocalHazards>& local_hazards() {
    // Events killing at least 10, 100, 1,000, 10,000, 100,000 and 1,000,000, per century per ten million
    // exposed, in thousandths, at a development index of 0.500. Fitted to the twentieth century's record
    // (EM-DAT; the USGS's deadly earthquakes; NOAA's tsunami and volcano databases) over the people
    // exposed at the time: the earthquakes' at least 1,000 dead about once a year worldwide, at least
    // 100,000 about once a decade; floods' and storms' great killers (1931, 1970) once or twice a
    // century; famine's, from drought, worse before the green revolution, and steep with development.
    static const std::array<LocalHazard, kLocalHazards> table = {{
        {Hazard::Earthquake, {3'000, 1'000, 370, 100, 27, 3}, 2, 10, "seconds"},
        {Hazard::Tsunami, {100, 50, 25, 12, 5, 0}, 1, 50, "minutes to hours"},
        {Hazard::Flood, {6'000, 2'000, 300, 40, 8, 1}, 2, 60, "hours to days"},
        {Hazard::Storm, {4'000, 1'200, 250, 50, 12, 1}, 3, 90, "days"},
        {Hazard::Heat, {8'000, 3'000, 600, 100, 10, 0}, 1, 50, "days"},
        {Hazard::Drought, {1'000, 500, 200, 80, 20, 4}, 4, 70, "months"},
        {Hazard::Volcano, {500, 200, 60, 15, 2, 0}, 2, 80, "weeks"},
        {Hazard::Wildfire, {1'500, 200, 10, 0, 0, 0}, 1, 50, "hours"},
        {Hazard::Landslide, {3'000, 600, 50, 5, 0, 0}, 2, 20, "minutes"},
    }};
    return table;
}

namespace {

i64 seismic_permille(Seismic s) {
    switch (s) {
    case Seismic::Low: return 10;
    case Seismic::Moderate: return 120;
    case Seismic::High: return 500;
    case Seismic::VeryHigh: return 1000;
    case Seismic::Count: break;
    }
    return 0;
}

// What a climate brings of a hazard, in hundredths: tropical, arid, temperate, continental, polar.
i64 by_climate(Climate c, std::array<i64, kClimates> t) { return t[static_cast<usize>(c)]; }

// How ready a region is to act on a warning, in thousandths: none at 0.300, all of it at 0.950.
i64 readiness_permille(i32 development) { return clamp_i((development - 300) * 1000 / 650, 0, 1000); }

} // namespace

i64 exposed_permille(const RegionProfile& p, Hazard h) {
    const i64 seis = seismic_permille(p.seismic);
    i64 e = 0;
    switch (h) {
    case Hazard::Earthquake: e = seis * (500 + p.urban_pct * 10) / 1000; break; // towns crowd under roofs
    case Hazard::Tsunami: e = seis * std::min<i64>(p.coast_pct, p.low_pct * 3) * 10 / 1000; break;
    case Hazard::Flood: e = (p.river_pct + p.low_pct) * 10; break;
    case Hazard::Storm: e = p.coast_pct * 10 * by_climate(p.climate, {100, 20, 35, 15, 3}) / 100; break;
    case Hazard::Heat: e = by_climate(p.climate, {80, 100, 45, 35, 0}) * 10 * (700 + p.urban_pct * 5) / 1000; break;
    case Hazard::Drought: e = by_climate(p.climate, {55, 100, 20, 35, 0}) * 10 * (1500 - p.urban_pct * 10) / 1000; break;
    case Hazard::Volcano: e = seis * 400 / 1000; break;
    case Hazard::Wildfire: e = by_climate(p.climate, {20, 30, 40, 45, 5}) * 10; break;
    case Hazard::Landslide: e = seis * 500 / 1000 + by_climate(p.climate, {300, 50, 100, 80, 20}); break;
    default: return 0;
    }
    return clamp_i(e, 0, 1000);
}

i64 vulnerability_ppm(const RegionProfile& p, Hazard h) {
    const auto i = static_cast<usize>(h);
    if (i >= kLocalHazards) return 1'000'000;
    const LocalHazard& lh = local_hazards()[i];
    // (1 − HDI) / 0.5, to the hazard's power: 1 at 0.500, a fortieth or less of it at 0.950
    const i64 base = (1000 - p.development) * 1000 / 500; // thousandths
    i64 v = 1'000'000;
    for (i32 k = 0; k < lh.development_power; ++k) v = v * base / 1000;
    const i64 saved = lh.warning_pct * readiness_permille(p.development) / 100; // thousandths
    return v * (1000 - saved) / 1000;
}

namespace {

// A tier's events a year, for so many exposed: mean = (cum_k − cum_k+1) / 1000 per century per 10 M.
Fixed tier_rate(const LocalHazard& lh, usize k, i64 exposed) {
    const i64 next = k + 1 < kTiers.size() ? lh.per_century[k + 1] : 0;
    const i64 n = lh.per_century[k] - next;
    if (n <= 0 || exposed <= 0) return Fixed::zero();
    return Fixed::ratio(mul_div(n, exposed, 1'000'000), 1000 * 100 * 10); // / 1000 / 100 years / (10 M / 1 M)
}

i64 tier_hi(usize k) { return k + 1 < kTiers.size() ? kTiers[k + 1] : kTiers[k] * 5; }

constexpr std::array<i64, 16> kSixteenths = {65536, 68438, 71468, 74632, 77936, 81386, 84990, 88752,
                                              92682, 96785, 101070, 105545, 110218, 115098, 120194, 125515};

// lo × 2^(j/16)
i64 step_value(i64 lo, i64 j) { return mul_div(lo, kSixteenths[static_cast<usize>(j % 16)], 65536) << (j / 16); }

i64 steps_between(i64 lo, i64 hi) {
    i64 s = 0;
    while (s < 16 * 40 && step_value(lo, s + 1) <= hi) ++s;
    return s;
}

} // namespace

i64 log_uniform(Rng& rng, i64 lo, i64 hi) {
    if (lo <= 0 || hi <= lo) return std::max<i64>(lo, 0);
    return step_value(lo, rng.between(0, steps_between(lo, hi)));
}

i64 log_uniform_mean(i64 lo, i64 hi) {
    if (lo <= 0 || hi <= lo) return std::max<i64>(lo, 0);
    const i64 s = steps_between(lo, hi);
    i64 sum = 0;
    for (i64 j = 0; j <= s; ++j) sum += step_value(lo, j);
    return sum / (s + 1);
}

i64 expected_deaths_per_year(const RegionProfile& p, Hazard h, i64 population) {
    const auto i = static_cast<usize>(h);
    if (i >= kLocalHazards) return 0;
    const LocalHazard& lh = local_hazards()[i];
    const i64 exposed = mul_div(population, exposed_permille(p, h), 1000);
    i64 sum = 0;
    for (usize k = 0; k < kTiers.size(); ++k) {
        const Fixed rate = tier_rate(lh, k, exposed);
        sum += rate.scale(log_uniform_mean(kTiers[k], tier_hi(k)));
    }
    return mul_div(sum, vulnerability_ppm(p, h), 1'000'000);
}

i64 chance_of_1000_ppm(const RegionProfile& p, Hazard h, i64 population) {
    const auto i = static_cast<usize>(h);
    if (i >= kLocalHazards) return 0;
    const LocalHazard& lh = local_hazards()[i];
    const i64 exposed = mul_div(population, exposed_permille(p, h), 1000);
    const i64 v = vulnerability_ppm(p, h);
    if (v <= 0) return 0;
    // the events whose deaths, after the vulnerability, still reach 1,000: those that would have killed
    // 1,000 / v at the reference, counted from the tiers, in a straight line in the logarithm's stead
    const i64 need = mul_div(1000, 1'000'000, v);
    Fixed rate = Fixed::zero();
    for (usize k = 0; k < kTiers.size(); ++k) {
        const i64 lo = kTiers[k], hi = tier_hi(k);
        if (hi <= need) continue;
        Fixed r = tier_rate(lh, k, exposed);
        if (lo < need) { // the part of the tier above `need`, by its steps
            const i64 s = steps_between(lo, hi), from = steps_between(lo, need);
            r = r * Fixed::ratio(s - from, s + 1);
        }
        rate += r;
    }
    return 1'000'000 - mul_div(exp_neg(rate).raw(), 1'000'000, Fixed::kOne);
}

const std::vector<GlobalClass>& global_classes() {
    // hazard, size, lead (days), world ppm, region ppm, deflect %, hit %, what, per billion years
    // Impacts (Harris & Chodas 2021; the NEO surveys' counts): 50 m, a Tunguska, every thousand years;
    // 140 m every 20,000; 300 m every 70,000; a kilometre every 500,000; ten kilometres every hundred
    // million. By 2126 the asteroids of 140 m and more are all but catalogued, decades ahead; a long-period
    // comet is seen a year or two out, too late to move. Great eruptions (Rougier et al. 2018; Newhall
    // et al. 2018): a VEI 7 (Tambora) about every 700 years, a VEI 8 (Toba) every 30,000 or so. Pandemics
    // (Marani et al. 2021): one that kills a ten-thousandth of the world about every 30 years, a COVID
    // (a thousandth) every 60, an 1918 (a hundredth) every 200, a Black Death (a tenth) every 5,000. The
    // sky (Melott & Thomas 2011; Fields et al. 2020): a gamma-ray burst near enough to strip the ozone
    // every 500 million years, a supernova within 10 parsecs about once a billion.
    static const std::vector<GlobalClass> table = {
        {Hazard::Impact, 50, 0, 30, 0, 0, 300, 20'000, 0, 3, "a 50 m asteroid", 1'000'000},
        {Hazard::Impact, 140, 3650, 36500, 10, 1000, 1000, 100'000, 85, 15, "a 140 m asteroid", 50'000},
        {Hazard::Impact, 300, 3650, 36500, 100, 5000, 10'000, 300'000, 80, 20, "a 300 m asteroid", 15'000},
        {Hazard::Impact, 1000, 3650, 36500, 10'000, 250'000, 100'000, 900'000, 70, 100, "a kilometre-wide asteroid", 1'600},
        {Hazard::Impact, 1000, 180, 730, 10'000, 250'000, 100'000, 900'000, 0, 100, "a kilometre-wide comet", 400},
        {Hazard::Impact, 10000, 3650, 36500, 500'000, 990'000, 990'000, 1'000'000, 30, 100, "a ten-kilometre asteroid", 10},
        {Hazard::Eruption, 7, 30, 730, 10, 3000, 1000, 50'000, 0, 100, "a VEI 7 eruption", 1'430'000},
        {Hazard::Eruption, 8, 180, 3650, 5000, 100'000, 50'000, 500'000, 0, 100, "a VEI 8 super-eruption", 33'000},
        {Hazard::Pandemic, 1, 60, 540, 100, 1000, 0, 0, 0, 0, "an epidemic", 16'000'000},
        {Hazard::Pandemic, 2, 60, 540, 1000, 10'000, 0, 0, 0, 0, "a pandemic", 12'000'000},
        {Hazard::Pandemic, 3, 60, 540, 10'000, 100'000, 0, 0, 0, 0, "a great pandemic", 4'800'000},
        {Hazard::Pandemic, 4, 90, 720, 100'000, 400'000, 0, 0, 0, 0, "a plague", 200'000},
        {Hazard::Sky, 1, 0, 0, 50'000, 500'000, 0, 0, 0, 0, "a gamma-ray burst", 2},
        {Hazard::Sky, 2, 0, 0, 10'000, 200'000, 0, 0, 0, 0, "a nearby supernova", 1},
    };
    return table;
}

std::string threat_text(const Threat& t) {
    if (t.cls >= global_classes().size()) return "?";
    const GlobalClass& c = global_classes()[t.cls];
    std::string s = c.what;
    const i64 days = (t.strikes - t.detected) / kDay;
    if (days >= 730) s += ", found " + group_thousands(days / 365) + " years out";
    else if (days >= 60) s += ", found " + group_thousands(days / 30) + " months out";
    else if (days >= 1) s += ", found " + group_thousands(days) + " days out";
    if (t.turned_away) s += t.hazard == Hazard::Impact ? ": deflected, it will pass" : ": it will pass";
    return s;
}

SeaScenario sea_scenario(Seed world) {
    Rng rng(world.child("sea"));
    SeaScenario s;
    s.start_mm = rng.between(400, 1400);           // by 2126, over 2000's level (AR6: 0.3–1.0 m by 2100, and rising)
    s.committed_mm = log_uniform(rng, 2000, 25'000); // the ice sheets' long answer to the warming
    s.timescale_years = rng.between(600, 2500);
    s.committed_mm = std::max(s.committed_mm, s.start_mm);
    return s;
}

i64 sea_rise_mm(const SeaScenario& s, GameSeconds since_start) {
    if (since_start <= 0) return s.start_mm;
    const Fixed x = Fixed::ratio(since_start / kYear, s.timescale_years);
    const Fixed left = exp_neg(x);
    return s.committed_mm - left.scale(s.committed_mm - s.start_mm);
}

i64 sea_lost_permille(const RegionProfile& p, i64 rise_mm) {
    const i64 r = clamp_i(rise_mm, 0, 10'000);
    // defences hold a share of the coast while the rise is under two metres, the more developed the more
    const i64 held = readiness_permille(p.development) * std::max<i64>(0, 2000 - r) / 2000; // thousandths
    return p.low_pct * 10 * r / 10'000 * (1000 - held) / 1000;
}

i64 poisson(Rng& rng, Fixed mean) {
    if (mean <= Fixed::zero()) return 0;
    if (mean <= Fixed::from_int(12)) { // Knuth's: multiply uniforms until under e^(−mean)
        const Fixed limit = exp_neg(mean);
        Fixed prod = Fixed::one();
        i64 k = 0;
        for (;;) {
            prod = prod * rng.unit();
            if (prod <= limit) return k;
            ++k;
            if (k > 64) return k;
        }
    }
    // a normal approximation: twelve uniforms less six, times the root of the mean
    Fixed z = Fixed::zero();
    for (i32 i = 0; i < 12; ++i) z += rng.unit();
    z -= Fixed::from_int(6);
    const i64 m = mean.floor();
    const i64 sd_milli = isqrt(m * 1'000'000); // √mean in thousandths
    const i64 dev = z.scale(sd_milli) / 1000;
    return std::max<i64>(0, m + dev);
}

std::vector<Struck> strike_local(const RegionProfile& p, i64 people, Fixed years, Rng& rng) {
    std::vector<Struck> out;
    if (people <= 0 || years <= Fixed::zero()) return out;
    for (usize i = 0; i < kLocalHazards; ++i) {
        const LocalHazard& lh = local_hazards()[i];
        const i64 exposed = mul_div(people, exposed_permille(p, lh.hazard), 1000);
        const i64 v = vulnerability_ppm(p, lh.hazard);
        // without the warnings: the development alone
        const i64 base = (1000 - p.development) * 1000 / 500;
        i64 v_no_warning = 1'000'000;
        for (i32 k = 0; k < lh.development_power; ++k) v_no_warning = v_no_warning * base / 1000;
        Struck s;
        s.hazard = lh.hazard;
        for (usize k = 0; k < kTiers.size(); ++k) {
            const Fixed rate = tier_rate(lh, k, exposed);
            if (rate <= Fixed::zero()) continue;
            const i64 n = poisson(rng, rate * years);
            if (n <= 0) continue;
            s.events += n;
            const i64 lo = kTiers[k], hi = tier_hi(k);
            const i64 drawn = std::min<i64>(n, 32);
            for (i64 e = 0; e < drawn; ++e) {
                const i64 ref = log_uniform(rng, lo, hi);
                const i64 d = std::min(mul_div(ref, v, 1'000'000), people / 4);
                s.deaths += d;
                if (d > s.largest) {
                    s.largest = d;
                    s.saved = std::max<i64>(0, std::min(mul_div(ref, v_no_warning, 1'000'000), people / 4) - d);
                }
            }
            if (n > drawn) s.deaths += mul_div((n - drawn) * log_uniform_mean(lo, hi), v, 1'000'000);
        }
        if (s.events > 0) {
            s.deaths = std::min(s.deaths, people / 2);
            out.push_back(s);
        }
    }
    return out;
}

} // namespace ucbid::sim
