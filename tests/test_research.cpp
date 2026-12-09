// The research tree (the night's N5).
#include "test.hpp"

#include "civic/research.hpp"
#include "record/replay.hpp"
#include "sim/world.hpp"

using namespace ucbid;
using namespace ucbid::civic;

TEST("research", "the tree: every topic grounded, its needs earlier in the tree, its ids unique") {
    CHECK_EQ(topics().size(), kTopics);
    for (u8 i = 0; i < kTopics; ++i) {
        const Topic& t = topics()[i];
        CHECK(t.cost_ry > 0 && t.least_years > 0);
        CHECK(!t.what.empty() && !t.source.empty());
        CHECK_EQ(topic_by_id(t.id), i);
        for (u8 n : t.needs) CHECK(n == kNone || n < i); // the default order works through it
    }
    CHECK(topic_by_id("no_such") == kNone);
    // fusion needs its three steps
    const Topic& fusion = topics()[topic_by_id("fusion_power")];
    CHECK(fusion.grounding == Grounding::Speculative);
    i32 steps = 0;
    for (u8 n : fusion.needs) steps += n != kNone;
    CHECK_EQ(steps, 3);
    // researchers: half one in a thousand, scaled by the committee's trust
    CHECK_EQ(researchers(1'000'000'000, 50), i64{500'000});
    CHECK(researchers(1'000'000'000, 100) > researchers(1'000'000'000, 0));
}

TEST("research", "in the world: worked through in order, each ready no sooner than its least time, effects felt") {
    sim::World w = sim::World::create(Seed{5}, 8);
    std::vector<sim::Event> ev;
    CHECK(w.research_now() == 0); // the first open topic
    CHECK(w.deep_food_w() == sim::kDeepFarmsW);
    for (int y = 0; y < 60; ++y) w.step(kYear, ev);
    for (u8 i = 0; i < kTopics; ++i) {
        const GameSeconds r = w.research_ready_at()[i];
        if (r < 0) continue;
        CHECK(r >= topics()[i].least_years * kYear); // never sooner than its least time
        for (u8 n : topics()[i].needs)
            if (n != kNone) CHECK(w.research_ready_at()[n] >= 0 && w.research_ready_at()[n] <= r);
    }
    CHECK(w.research_ready(topic_by_id("microbial_scale")));
    CHECK(w.research_ready(topic_by_id("better_leds")));
    CHECK(w.deep_food_w() < sim::kDeepFarmsW);
    bool told = false;
    for (const sim::Event& e : ev) told = told || e.text.find("Research: ") == 0;
    CHECK(told);
}

TEST("research", "the player's choice is logged and replays; done topics cannot be chosen") {
    record::Session s(Seed{9}, 8);
    const u8 fusion = topic_by_id("fusion_gain");
    CHECK(s.research(fusion));
    CHECK(s.world().research_now() == fusion);
    s.start_jump(kYear * 30);
    while (!s.continue_jump(1000, sim::JumpStopsOn::Nothing)) {}
    CHECK(s.world().research_done()[fusion] == topics()[fusion].cost_ry * 1000);
    CHECK(!s.research(fusion)); // its work is done
    const record::DecisionLog log = s.save();
    std::string error;
    const auto again = record::Session::replay(log, &error);
    CHECK(again.has_value());
    if (again) CHECK_EQ(again->world().state_hash(), s.world().state_hash());
    // and the log reads back
    record::DecisionLog parsed;
    CHECK(record::DecisionLog::parse(log.to_text(), parsed, &error));
    bool found = false;
    for (const record::Entry& e : parsed.entries) found = found || (e.verb == record::Verb::Research && e.text == "fusion_gain");
    CHECK(found);
}

TEST("power", "a fission plant: its own power, its fuel cut sixty-fold by breeding; fusion once researched") {
    using civic::Work;
    sim::World w = sim::World::create(Seed{5}, 8);
    std::vector<sim::Event> ev;
    CHECK(w.choose_site(civic::kDefaultSite));
    CHECK(!w.can_propose(Work::Fusion)); // not before the research has made one
    CHECK(w.can_propose(Work::Fission));
    CHECK(w.propose_work(Work::Fission) != 0);
    for (int y = 0; y < 30 && w.works_count(Work::Fission) == 0; ++y) w.step(kYear, ev);
    CHECK_EQ(w.works_count(Work::Fission), 1);
    const sim::Flows f = w.flows();
    CHECK_EQ(f.fission_w, civic::kFissionW);
    CHECK_EQ(f.own_w, f.free_w + civic::kFissionW);
    CHECK(f.supply_w >= civic::kFissionW + civic::site_info(civic::kDefaultSite).grid_w);
    // the fuel: the old grid's draw at 200 t a GW-year, the plant's at 200, or 3.3 once it breeds
    const i64 above = std::max<i64>(f.demand_w - f.free_w, 0);
    const i64 own = std::min(above, f.fission_w);
    CHECK_EQ(w.fuel_rate(0, 1'000'000'000), w.researched(civic::Effect::FastReactors) ? i64{330'000'000'000} : i64{20'000'000'000'000});
    CHECK_EQ(f.fuel_tpy, w.fuel_rate(above - own, own) / (i64{100} * 1'000'000'000));
    for (int y = 0; y < 400 && !w.researched(civic::Effect::Fusion); ++y) w.step(kYear, ev);
    CHECK(w.researched(civic::Effect::FastReactors));
    CHECK(w.researched(civic::Effect::Fusion)); // within four centuries, on the default order
    CHECK(w.can_propose(Work::Fusion));
    CHECK(w.propose_work(Work::Fusion) != 0);
    for (int y = 0; y < 40 && w.works_count(Work::Fusion) == 0; ++y) w.step(kYear, ev);
    CHECK_EQ(w.works_count(Work::Fusion), 1);
    CHECK_EQ(w.flows().free_w, civic::kFusionW);
}
