#include "sim/dividend.hpp"

#include "civic/trust.hpp"
#include "core/random.hpp"
#include "sim/world.hpp"

#include <algorithm>

namespace ucbid::sim {

static_assert(kMeasures == civic::kMeasureCount && static_cast<usize>(Measure::Learning) == 8,
              "the General Meeting reads the measures in this order");

namespace {

i32 clamp100(i64 v) { return static_cast<i32>(std::clamp<i64>(v, 0, 100)); }

// The old surface cities' figures, each measure between these, from the seed.
struct Range {
    i32 lo, hi;
};
constexpr Range kRegionRange[kMeasures] = {{20, 40}, {50, 85}, {40, 80}, {70, 90}, {50, 90}, {40, 85},
                                           {40, 75}, {40, 70}, {45, 85}, {50, 85}, {10, 30}};

} // namespace

const char* measure_name(Measure m) {
    switch (m) {
    case Measure::Survival: return "Survival security";
    case Measure::Health: return "Health";
    case Measure::Housing: return "Housing space";
    case Measure::Light: return "Light";
    case Measure::Food: return "Food";
    case Measure::AirWater: return "Clean air and water";
    case Measure::Travel: return "Travel time";
    case Measure::FreeTime: return "Free time";
    case Measure::Learning: return "Learning";
    case Measure::Culture: return "Culture";
    case Measure::Wild: return "The surface wild again";
    case Measure::Count: break;
    }
    return "?";
}

i32 Dividend::total(const Weights& w) const {
    i64 sum = 0, weight = 0;
    for (usize m = 0; m < kMeasures; ++m) {
        sum += static_cast<i64>(score[m]) * w[m];
        weight += w[m];
    }
    return weight > 0 ? static_cast<i32>(sum / weight) : 0;
}

Dividend region_dividend(const World& world, usize region) {
    Dividend d;
    if (region >= world.regions().size()) return d;
    const Region& g = world.regions()[region];
    d.people = g.population;
    Rng rng(world.seed().child("dividend").child(static_cast<u64>(region)));
    for (usize m = 0; m < kMeasures; ++m) d.score[m] = static_cast<i32>(rng.between(kRegionRange[m].lo, kRegionRange[m].hi));
    // development (sim/hazards.hpp): its health, schooling and homes, above or below the middle
    const i32 dev = (g.profile.development - 700) / 10;
    d.score[static_cast<usize>(Measure::Health)] = clamp100(d.score[static_cast<usize>(Measure::Health)] + dev);
    d.score[static_cast<usize>(Measure::Learning)] = clamp100(d.score[static_cast<usize>(Measure::Learning)] + dev);
    d.score[static_cast<usize>(Measure::Housing)] = clamp100(d.score[static_cast<usize>(Measure::Housing)] + dev / 2);
    // crowding: past three fifths of what it can carry, the room runs out
    const i64 full = g.capacity > 0 ? g.population * 100 / g.capacity : 100;
    const i64 p = std::max<i64>(0, full - 60);
    auto less = [&](Measure m, i64 by) { d.score[static_cast<usize>(m)] = clamp100(d.score[static_cast<usize>(m)] - by); };
    less(Measure::Housing, p);
    less(Measure::Food, p / 2);
    less(Measure::Health, p / 3);
    less(Measure::Travel, p / 2);
    less(Measure::FreeTime, p / 3);
    return d;
}

Dividend centre_dividend(const World& world) {
    Dividend d;
    const Site& site = world.site();
    const i64 r = site.residents;
    d.people = r;
    if (r <= 0) return d;
    const Flows f = world.flows();
    const Keeps& k = f.keeps;
    // what it keeps for them: 60 at just enough, to 100 with as much again to spare; less when short
    auto kept = [&](i64 have) {
        if (have < r) return clamp100(60 * have / r);
        return clamp100(60 + 40 * std::min(have - r, r) / r);
    };
    auto set = [&](Measure m, i64 v) { d.score[static_cast<usize>(m)] = clamp100(v); };
    set(Measure::Survival, 85 + 3 * f.roofs);               // sheltered in the rock, more so roofed
    set(Measure::Health, k.least() >= r ? 75 : 75 * k.least() / r);
    set(Measure::Housing, kept(k.homes));
    set(Measure::Light, 100 - 15 * f.roofs);                // the terraces face the open centre
    set(Measure::Food, kept(k.food));
    set(Measure::AirWater, kept(std::min(k.air, k.water)));
    set(Measure::Travel, f.tunnels > 0 ? 70 : 45);          // a maglev link to the next district
    set(Measure::FreeTime, 60);
    set(Measure::Learning, 50);
    set(Measure::Culture, 45);
    // the worked ground grown over: the spoil placed, against what still waits in the yard to be
    const i64 waiting = site.yard[civic::index(civic::Material::Waste)] + site.yard[civic::index(civic::Material::Fill)];
    set(Measure::Wild, site.placed_t + waiting > 0 ? mul_div(site.placed_t, 100, site.placed_t + waiting) : 0);
    return d;
}

Dividend planet_dividend(const World& world) {
    Dividend out;
    std::array<i64, kMeasures> sum{};
    auto add = [&](const Dividend& d) {
        out.people += d.people;
        for (usize m = 0; m < kMeasures; ++m) sum[m] += static_cast<i64>(d.score[m]) * d.people;
    };
    for (usize r = 0; r < world.regions().size(); ++r) add(region_dividend(world, r));
    add(centre_dividend(world));
    if (out.people > 0)
        for (usize m = 0; m < kMeasures; ++m) out.score[m] = clamp100(sum[m] / out.people);
    return out;
}

} // namespace ucbid::sim
