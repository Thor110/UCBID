// A game on a random planet (roadmap 15): its sites, its log, its clock.
#include "test.hpp"

#include "gen/terrain.hpp"
#include "record/replay.hpp"

#include <cstdlib>

using namespace ucbid;

namespace {
const planet::Grid& grid() {
    static const auto g = planet::make_h3_grid();
    return *g;
}
struct Made {
    gen::PlanetParams params;
    civic::SiteTable sites;
};
const Made& made() {
    static const Made m = [] {
        Made out;
        out.params = gen::random_params(Seed{21});
        const planet::EarthMap map(grid(), gen::generate_earth(grid(), Seed{21}, out.params, 3));
        out.sites = gen::planet_sites(map, out.params, Seed{21});
        return out;
    }();
    return m;
}
} // namespace

TEST("worlds", "a generated planet's sites: on land stations, the easiest first, with their figures read back from the log") {
    const civic::SiteTable& t = made().sites;
    CHECK(t.sites.size() >= 3);
    CHECK_EQ(t.sites.size(), t.stations.size());
    CHECK_EQ(t.sites[0].difficulty, std::string("Easy"));
    const usize labelled = std::min<usize>(t.sites.size(), 4);
    CHECK_EQ(civic::sites_by_difficulty(t).size(), labelled);
    for (usize k = 0; k < t.sites.size(); ++k) {
        const civic::SiteInfo& s = t.sites[k];
        CHECK(!s.place.empty());
        CHECK(s.coast_km > 0);
        CHECK(s.grid_w >= 100'000'000);
        civic::SiteInfo back;
        u8 station = 0;
        CHECK(civic::place_from_text(civic::place_to_text(s, t.stations[k]), back, station));
        CHECK(back == s);
        CHECK_EQ(station, t.stations[k]);
    }
    // the Earth's own sites go through the log's form unchanged too
    for (usize k = 0; k < civic::earth_sites().sites.size(); ++k) {
        civic::SiteInfo back;
        u8 station = 0;
        CHECK(civic::place_from_text(civic::place_to_text(civic::earth_sites().sites[k], civic::earth_sites().stations[k]), back, station));
        CHECK(back == civic::earth_sites().sites[k]);
    }
}

TEST("worlds", "the star's brightening: the Sun's for the Earth, the planet's own for a random one") {
    for (i64 y : {0ll, 1'000'000ll, 500'000'000ll, 1'100'000'000ll}) {
        const i64 sun = sim::sun_brightness_ppm(y * kYear), mine = gen::brightness_after_ppm(gen::earth_params(), y);
        CHECK(std::abs(sun - mine) <= 2);
    }
    gen::PlanetParams p;
    std::string name;
    Seed surface;
    CHECK(gen::planet_from_text(gen::planet_to_text(made().params, "Tessaly", Seed{21}), p, name, surface));
    CHECK(p == made().params);
    CHECK_EQ(name, std::string("Tessaly"));
    CHECK_EQ(surface.value, u64{21});
}

TEST("worlds", "a game on a random planet: logged, replayed digest for digest, its stages on the planet's own clock") {
    record::Session s(Seed{21}, 16);
    CHECK(s.set_planet(made().params, gen::planet_name(Seed{21}), Seed{21}, made().sites));
    CHECK(!s.set_planet(made().params, "again", Seed{21}, made().sites)); // once only
    CHECK(s.world().generated_planet());
    // the horizons offered: the planet's own stages, the first the default
    const std::vector<GameSeconds> horizons = s.world().horizon_choices();
    CHECK(!horizons.empty());
    CHECK_EQ(s.world().horizon(), horizons.front());
    for (usize i = 1; i < horizons.size(); ++i) CHECK(horizons[i] > horizons[i - 1]);
    CHECK(horizons.back() <= sim::kLongestHorizon);
    const u8 hard = civic::sites_by_difficulty(s.world().site_table()).back();
    CHECK(s.choose_site(hard));
    CHECK_EQ(s.world().site_info().place, made().sites.sites[hard].place);
    CHECK_EQ(s.world().home_station(), made().sites.stations[hard]);
    s.set_horizon_years(2'000'000'000);
    const gen::PlanetClock clock = gen::planet_clock(made().params);
    for (usize i = 0; i < 4; ++i) {
        const i64 want = std::max<i64>(1, clock.stage_years[i]);
        CHECK_EQ(s.world().stage_years(i), want);
    }
    s.propose_work(civic::Work::Survey);
    s.propose_work(civic::Work::SeaLoop);
    s.start_jump(kYear * 50);
    while (!s.continue_jump(97, sim::JumpStopsOn::Nothing)) {}
    const record::DecisionLog log = s.save();
    std::string text = log.to_text();
    CHECK(text.find("@0 planet name=") != std::string::npos);
    CHECK(text.find("@0 place station=") != std::string::npos);
    record::DecisionLog parsed;
    std::string error;
    CHECK(record::DecisionLog::parse(text, parsed, &error));
    const auto again = record::Session::replay(parsed, &error);
    CHECK(again.has_value());
    if (again) {
        CHECK_EQ(again->world().state_hash(), s.world().state_hash());
        CHECK(again->world().site_table() == s.world().site_table());
    }
    // the same seed on the Earth is another world
    record::Session earth(Seed{21}, 16);
    earth.choose_site(0);
    CHECK(earth.world().state_hash() != s.world().state_hash());
}
