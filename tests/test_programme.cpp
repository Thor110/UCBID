// The asteroid programme as it is played (roadmap 16): the orbit from the kicks, against DESIGN.md §15.
#include "test.hpp"

#include "olap/grid.hpp"
#include "olap/programme.hpp"
#include "sim/horizon.hpp"

#include <cstdlib>

using namespace ucbid;
using namespace ucbid::olap;

namespace {
bool near(i64 got, i64 want, i64 permille) { return std::abs(got - want) * 1000 <= std::abs(want) * permille; }
} // namespace

TEST("programme", "no kicks, no change: 1 AU and today's sunlight") {
    const OrbitNow o = orbit_after(0, Aim::Widen);
    CHECK_EQ(o.a_micro_au, i64{1'000'000});
    CHECK_EQ(o.flux_ppm, i64{1'000'000});
    CHECK(!o.unbound);
    CHECK_EQ(kick_for_orbit(1'000'000), i64{0});
}

TEST("programme", "widening: about 335 m/s to 1.023 AU, the sunlight down by its square, 65,000 passes") {
    const i64 kick = kick_for_orbit(1'023'000);
    CHECK(near(kick, 335'000'000, 20)); // µm/s
    const OrbitNow o = orbit_after(kick, Aim::Widen);
    CHECK(near(o.a_micro_au, 1'023'000, 1));
    CHECK_EQ(o.near_micro_au, o.far_micro_au);
    CHECK(near(o.flux_ppm, 955'500, 2)); // 1 / 1.023²
    // the target for the Sun at 500 million years, and the passes it takes at the ledger's pass
    const i64 sun = sim::sun_brightness_ppm(kYear * 500'000'000);
    const i64 want = kick_for_sunlight(sun);
    const OrbitNow kept = orbit_after(want, Aim::Widen);
    CHECK(near(kept.flux_ppm * sun / 1'000'000, 1'000'000, 2)); // today's sunlight, kept
    const Pass p = pass_by(Asteroid{});
    CHECK(near(want / p.useful_ums, 65'000, 40));
    CHECK(near(gained_zj(kept), 59'000'000'000, 30)); // 5.9e31 J
}

TEST("programme", "stretching: 9.2 km/s puts the far end at Jupiter's 6 AU, with an eighth of the sunlight; 2 AU gives half") {
    const i64 kick = kick_for_far_end(6'000'000);
    CHECK(near(kick, 9'200'000'000, 20));
    const OrbitNow o = orbit_after(kick, Aim::Depart);
    CHECK_EQ(o.near_micro_au, i64{1'000'000});
    CHECK(near(o.far_micro_au, 6'000'000, 2));
    CHECK(near(o.flux_ppm, 117'000, 30)); // about an eighth
    const OrbitNow two = orbit_after(kick_for_far_end(2'000'000), Aim::Depart);
    CHECK(near(two.flux_ppm, 471'000, 20)); // about half
    // 12.3 km/s leaves straight out
    CHECK(!orbit_after(12'200'000'000, Aim::Depart).unbound);
    CHECK(orbit_after(12'400'000'000, Aim::Depart).unbound);
    // Jupiter pays: about 0.08 AU inwards to unbind the Earth
    OrbitNow gone;
    gone.q_ppm = 1'000'000;
    CHECK(near(jupiter_inward_micro_au(gone), 85'000, 150));
}

TEST("programme", "the passes: one an asteroid every cycle, counted the same however the time is cut") {
    const GameSeconds cycle = kPassEveryYears * kYear;
    CHECK_EQ(passes_due(0, 0, cycle - 1), i64{0});
    CHECK_EQ(passes_due(0, 0, cycle), i64{1});
    CHECK_EQ(passes_due(-1, 0, cycle * 10), i64{0}); // not in service
    i64 cut = 0;
    for (GameSeconds t = 0; t < cycle * 100; t += cycle / 3 + 17) cut += passes_due(5, t, std::min(t + cycle / 3 + 17, cycle * 100));
    CHECK_EQ(cut, passes_due(5, 0, cycle * 100));
    const Pass p = pass_by(Asteroid{});
    CHECK_EQ(impact_ppb(p, false), i64{300}); // inside the Roche limit
    CHECK_EQ(impact_ppb(p, true), i64{150});
    Asteroid far;
    far.pass_km = 25'000;
    CHECK_EQ(impact_ppb(pass_by(far), false), i64{100});
    Aim aim = Aim::Widen;
    CHECK(aim_from_id(aim_id(Aim::Depart), aim));
    CHECK(aim == Aim::Depart);
    CHECK(!aim_from_id("leave", aim));
}

#include "record/replay.hpp"
#include "record/scenario.hpp"

namespace {
void run(record::Session& s, GameSeconds amount) {
    s.start_jump(amount);
    while (!s.continue_jump(97, sim::JumpStopsOn::Nothing)) {}
}
// Puts a work and runs until it is in service (or a long while has passed).
bool build(record::Session& s, civic::Work w, GameSeconds each = kYear * 50, int tries = 40) {
    const i32 had = s.world().works_count(w);
    if (!s.propose_work(w)) return false;
    for (int i = 0; i < tries && s.world().works_count(w) == had; ++i) run(s, each);
    return s.world().works_count(w) > had;
}
} // namespace

TEST("programme", "a game's programme: the research, an accelerator, an asteroid, and the orbit widened pass by pass") {
    record::Session s = record::standard_scenario();
    const sim::World& w = s.world();
    CHECK(!s.world().can_propose(civic::Work::Asteroid)); // not before an accelerator
    // no line to a sea station while the oceans are liquid (§15.1); lines to land stations as before
    {
        const civic::SiteTable& t = w.site_table();
        bool sea_refused = false, land_open = false;
        for (u8 st = 0; st < olap::stations().size(); ++st) {
            if (!w.station_reached(st)) continue;
            for (usize a = 0; a < olap::arcs().size(); ++a) {
                const olap::Arc& arc = olap::arcs()[a];
                if (arc.from != st && arc.to != st) continue;
                const u8 to = arc.from == st ? arc.to : arc.from;
                const bool sea = civic::station_site(t, to) >= t.sites.size();
                const bool open = w.can_propose_line(static_cast<u8>(a), st);
                if (sea && !open) sea_refused = true;
                if (sea) CHECK(!open);
                if (!sea && open) land_open = true;
            }
        }
        CHECK(sea_refused);
        CHECK(land_open);
    }
    for (const char* id : {"mass_drivers", "planetary_defence"}) // (the researchers may have done them already)
        if (s.research(civic::topic_by_id(id))) run(s, kYear * 40);
    CHECK(w.researched(civic::Effect::MassDrivers));
    CHECK(w.researched(civic::Effect::PlanetaryDefence));
    CHECK(build(s, civic::Work::Fission));
    CHECK(build(s, civic::Work::Accelerator));
    CHECK(s.world().can_propose(civic::Work::Asteroid));
    CHECK(s.set_aim(olap::Aim::Widen));
    CHECK(build(s, civic::Work::Asteroid, kYear * 500));
    CHECK_EQ(w.asteroids(), 1);
    CHECK_EQ(w.passes(), i64{0});
    // a hundred thousand years: the passes made as the Sun brightens, and no more
    run(s, kYear * 300'000);
    CHECK(w.passes() > 0);
    // one asteroid's pass every 7,700 years is about what widening needs (§15.5): all of them are made
    const i64 most = olap::passes_due(0, 0, kYear * 300'000);
    CHECK(w.passes() <= most);
    CHECK(w.passes() >= most - 1);
    CHECK(w.orbit().a_micro_au > 1'000'000);
    const i64 sunlight = w.sunlight_ppm();
    CHECK(std::abs(sunlight - 1'000'000) < 200); // today's, kept
    CHECK(w.sun_ppm() > 1'000'010);              // though the Sun has brightened
    CHECK(!s.set_aim(olap::Aim::Depart));        // the shape was settled at the first pass
    CHECK(w.ending() == sim::Ending::None);
    // and the log replays it, digest for digest
    std::string error;
    const auto again = record::Session::replay(s.save(), &error);
    CHECK(again.has_value());
    if (again) CHECK_EQ(again->world().state_hash(), w.state_hash());
}

TEST("programme", "the aim is logged, and stretching refuses nothing before the first pass") {
    record::Session s(Seed{7}, 8);
    CHECK(s.set_aim(olap::Aim::Depart));
    CHECK(s.world().aim() == olap::Aim::Depart);
    CHECK(s.set_aim(olap::Aim::Widen));
    const std::string text = s.save().to_text();
    CHECK(text.find(" aim depart") != std::string::npos);
    CHECK(text.find(" aim widen") != std::string::npos);
    record::DecisionLog log;
    std::string error;
    CHECK(record::DecisionLog::parse(text, log, &error));
    const auto again = record::Session::replay(log, &error);
    CHECK(again.has_value());
    if (again) CHECK(again->world().aim() == olap::Aim::Widen);
}

TEST("programme", "to the horizon: three asteroids widen the orbit, the plants never fail, and the game ends in the Widened Orbit") {
    record::Session s = record::standard_scenario(); // a billion-year horizon
    const sim::World& w = s.world();
    for (const char* id : {"mass_drivers", "planetary_defence"})
        if (s.research(civic::topic_by_id(id))) run(s, kYear * 40);
    CHECK(build(s, civic::Work::Fission));
    CHECK(build(s, civic::Work::Accelerator));
    for (int i = 0; i < 3; ++i) CHECK(build(s, civic::Work::Asteroid, kYear * 500));
    CHECK_EQ(w.asteroids(), 3);
    run(s, w.horizon() - w.time()); // one jump, in steps of a million years
    CHECK(w.ending() == sim::Ending::WidenedOrbit);
    CHECK_EQ(static_cast<int>(w.stages_passed()), 0);
    CHECK(w.passes() < 3 * olap::passes_due(0, 0, w.horizon())); // three were more than enough: some waited
    CHECK(w.orbit().a_micro_au > 1'040'000);                      // about 1.047 AU by a billion years
    CHECK(w.orbit().a_micro_au < 1'060'000);
    CHECK_EQ(w.lost()[static_cast<usize>(sim::Loss::Stayed)], i64{0}); // no one left to the star
}
