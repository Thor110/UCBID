// The regions' profiles and the hazards (the night's N1 and N2).
#include "test.hpp"

#include "record/replay.hpp"
#include "sim/hazards.hpp"
#include "sim/world.hpp"

#include <algorithm>

using namespace ucbid;
using namespace ucbid::sim;

TEST("hazards", "the regions' profiles match the world's statistics") {
    i64 n = 0, coast = 0, low = 0, river = 0, dev = 0, urban = 0;
    std::array<i64, kClimates> climates{};
    std::array<i64, 4> shaking{};
    for (u64 s = 1; s <= 400; ++s)
        for (i32 r = 0; r < 8; ++r) {
            const RegionProfile p = region_profile(Seed{s}, r);
            ++n;
            coast += p.coast_pct;
            low += p.low_pct;
            river += p.river_pct;
            dev += p.development;
            urban += p.urban_pct;
            ++climates[static_cast<usize>(p.climate)];
            ++shaking[static_cast<usize>(p.seismic)];
            CHECK(p.low_pct <= p.coast_pct);
            CHECK(p.development >= 420 && p.development <= 960);
            CHECK(p.urban_pct >= 15 && p.urban_pct <= 97);
        }
    // about two in five near the coast; one in nine in the low-elevation coastal zone; one in four or
    // five on a floodplain; a development index of about 0.69; most in towns
    CHECK(coast / n >= 35 && coast / n <= 46);
    CHECK(low / n >= 8 && low / n <= 14);
    CHECK(river / n >= 18 && river / n <= 25);
    CHECK(dev / n >= 660 && dev / n <= 720);
    CHECK(urban / n >= 60 && urban / n <= 80);
    CHECK(climates[static_cast<usize>(Climate::Tropical)] > climates[static_cast<usize>(Climate::Arid)]);
    CHECK(climates[static_cast<usize>(Climate::Polar)] * 30 < n);
    CHECK(shaking[static_cast<usize>(Seismic::Low)] > shaking[static_cast<usize>(Seismic::VeryHigh)]);
    // the same seed, the same profile; the profile its own stream (the region's other figures unchanged)
    CHECK(region_profile(Seed{7}, 3) == region_profile(Seed{7}, 3));
}

TEST("hazards", "the draws: e to the minus x, square roots, Poisson counts, the logarithm's spread") {
    CHECK(exp_neg(Fixed::zero()) == Fixed::one());
    CHECK(std::abs(exp_neg(Fixed::one()).to_double() - 0.3678794) < 1e-6);
    CHECK(std::abs(exp_neg(Fixed::from_int(10)).to_double() - 4.54e-5) < 1e-6);
    CHECK(exp_neg(Fixed::from_int(50)) == Fixed::zero());
    CHECK_EQ(isqrt(0), i64{0});
    CHECK_EQ(isqrt(99), i64{9});
    CHECK_EQ(isqrt(100), i64{10});
    CHECK_EQ(isqrt(1'000'000'000'000), i64{1'000'000});
    for (const i64 tenths : {5, 30, 500}) {
        Rng rng(Seed{42});
        const Fixed mean = Fixed::ratio(tenths, 10);
        i64 sum = 0;
        const i64 draws = 20'000;
        for (i64 k = 0; k < draws; ++k) sum += poisson(rng, mean);
        CHECK(std::abs(sum * 1000 / draws - tenths * 100) <= tenths * 3 + 5); // within 3% (and a little, for the smallest)
    }
    Rng rng(Seed{1});
    for (i32 k = 0; k < 1000; ++k) {
        const i64 v = log_uniform(rng, 1000, 10'000);
        CHECK(v >= 1000 && v <= 10'000);
    }
    // the mean of a decade's spread is 9/ln 10 of its foot: 3.9 times
    CHECK(log_uniform_mean(1000, 10'000) >= 3850 && log_uniform_mean(1000, 10'000) <= 3950);
}

TEST("hazards", "the local hazards take about one in a hundred thousand a year, less where development is higher") {
    // over many regions, by their people: the twentieth century's record, a few in a hundred thousand
    // a year where people are poor and exposed, fewer elsewhere
    i64 people = 0, deaths = 0;
    for (u64 s = 1; s <= 200; ++s)
        for (i32 r = 0; r < 8; ++r) {
            const RegionProfile p = region_profile(Seed{s}, r);
            const i64 pop = 10'000'000;
            for (const LocalHazard& lh : local_hazards()) deaths += expected_deaths_per_year(p, lh.hazard, pop);
            people += pop;
        }
    const i64 per_10m = deaths * 10'000'000 / people;
    CHECK(per_10m >= 20 && per_10m <= 300); // 2 to 30 in a million a year
    // development cuts every hazard's deaths
    RegionProfile poor, rich;
    poor.development = 450;
    rich.development = 930;
    for (const LocalHazard& lh : local_hazards()) {
        CHECK(vulnerability_ppm(rich, lh.hazard) < vulnerability_ppm(poor, lh.hazard));
        CHECK(expected_deaths_per_year(rich, lh.hazard, 10'000'000) <= expected_deaths_per_year(poor, lh.hazard, 10'000'000));
    }
    // and earthquakes need shaking ground
    RegionProfile still = poor, shaken = poor;
    still.seismic = Seismic::Low;
    shaken.seismic = Seismic::VeryHigh;
    CHECK(expected_deaths_per_year(shaken, Hazard::Earthquake, 10'000'000) > 20 * expected_deaths_per_year(still, Hazard::Earthquake, 10'000'000));
    CHECK(chance_of_1000_ppm(shaken, Hazard::Earthquake, 10'000'000) > chance_of_1000_ppm(still, Hazard::Earthquake, 10'000'000));
    // storms need a warm coast
    RegionProfile inland = poor;
    inland.coast_pct = 1;
    inland.low_pct = 0;
    inland.climate = Climate::Tropical;
    RegionProfile shore = inland;
    shore.coast_pct = 70;
    CHECK(expected_deaths_per_year(shore, Hazard::Storm, 10'000'000) > 10 * expected_deaths_per_year(inland, Hazard::Storm, 10'000'000));
}

TEST("hazards", "the sea rises towards where it settles, and takes the low coasts") {
    for (u64 s = 1; s <= 50; ++s) {
        const SeaScenario sc = sea_scenario(Seed{s});
        CHECK(sc.committed_mm >= sc.start_mm);
        CHECK_EQ(sea_rise_mm(sc, 0), sc.start_mm);
        i64 last = sc.start_mm;
        for (const i64 years : {10, 100, 1000, 10'000, 1'000'000}) {
            const i64 r = sea_rise_mm(sc, kYear * years);
            CHECK(r >= last && r <= sc.committed_mm);
            last = r;
        }
        CHECK(sc.committed_mm - last <= 1);
    }
    RegionProfile p;
    p.low_pct = 12;
    i64 last = -1;
    for (i64 mm = 0; mm <= 12'000; mm += 250) {
        const i64 lost = sea_lost_permille(p, mm);
        CHECK(lost >= last);
        last = lost;
    }
    CHECK_EQ(sea_lost_permille(p, 10'000), i64{120}); // all of the low zone, past ten metres
    RegionProfile defended = p, bare = p;
    defended.development = 950;
    bare.development = 400;
    CHECK(sea_lost_permille(defended, 1000) < sea_lost_permille(bare, 1000));
}

TEST("hazards", "in the world: every loss counted, threats seen before they strike, the First Centre spared") {
    World w = World::create(Seed{11}, 8);
    std::vector<Event> ev;
    bool warned = false, struck = false;
    for (i32 y = 0; y < 400; ++y) {
        w.step(kYear, ev);
        for (const Threat& t : w.threats()) {
            CHECK(t.strikes > w.time()); // what is still kept has not struck
            CHECK(t.detected <= w.time());
            CHECK(t.detected < t.strikes);
        }
    }
    for (const Event& e : ev) {
        if (e.text.find("A new disease is spreading") != std::string::npos || e.text.find("Found:") != std::string::npos) warned = true;
        if (e.text.find("peaks and passes") != std::string::npos || e.text.find(" strikes") != std::string::npos) struck = true;
    }
    CHECK(warned);
    CHECK(struck);
    i64 sum = 0;
    for (i64 n : w.hazard_lost()) sum += n;
    CHECK_EQ(sum, w.lost()[static_cast<usize>(Loss::Disasters)]);
    CHECK(sum > 0);
    CHECK(!w.disasters().empty());
    // the losses are small beside the people: the pandemics most of them (the twentieth century's took
    // about a 4,000th of the world a year), a tenth of the world or so over four centuries
    CHECK(sum < w.total_population() / 2);
    CHECK(w.hazard_lost()[static_cast<usize>(Hazard::Pandemic)] > w.hazard_lost()[static_cast<usize>(Hazard::Earthquake)]);
    // the sea came up
    CHECK(w.sea_rise_mm() > w.sea().start_mm);
}

TEST("hazards", "a long step counts what it cannot show, and the same steps give the same world") {
    World a = World::create(Seed{3}, 6), b = World::create(Seed{3}, 6);
    std::vector<Event> ev;
    a.step(kYear * 1'000'000, ev);
    b.step(kYear * 1'000'000, ev);
    CHECK_EQ(a.state_hash(), b.state_hash());
    // a million years of earthquakes, floods and the rest: tens of billions, if the world keeps its size
    CHECK(a.hazard_lost()[static_cast<usize>(Hazard::Earthquake)] > 0);
    CHECK(a.hazard_lost()[static_cast<usize>(Hazard::Pandemic)] > a.total_population());
    i64 sum = 0;
    for (i64 n : a.hazard_lost()) sum += n;
    CHECK_EQ(sum, a.lost()[static_cast<usize>(Loss::Disasters)]);
    CHECK(a.total_population() > 0);
    // what is still coming at the step's end comes after it
    for (const Threat& t : a.threats()) CHECK(t.strikes > a.time());
}
