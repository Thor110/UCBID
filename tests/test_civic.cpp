// The first proposal (roadmap step 7): the draft and its facts as text, the teams' assessments, the
// committees' decisions, standing, and the proposal's life in the world, through ticks and jumps alike.
#include "test.hpp"

#include "civic/proposal.hpp"
#include "core/text.hpp"
#include "record/replay.hpp"
#include "sim/world.hpp"

#include <algorithm>

using namespace ucbid;
using namespace ucbid::civic;

namespace {

// The First Centre's pit at 500 m, as gen::pit_facts works it out from the Earth anchor (scenario.cpp).
constexpr const char* kFirstPit =
    "radius=5000 depth=500 slope=45 pace=5000000000 tonnes=91272654587 volume=35368166172 loose=55771403952 "
    "useful=82519177435 placed=8753477152 strength=200 soil=30 buildable=7015 knowledge=0 "
    "stages=17888636730,37415034711,56144838733,74090421202,91272654587,107708152930,123409562122,"
    "138397484893,152688531539,166295621435";

std::pair<PitDraft, PitFacts> first_pit() {
    PitDraft d;
    PitFacts f;
    CHECK(pit_from_text(kFirstPit, d, f));
    return {d, f};
}

Proposal assessed(const PitDraft& d, const PitFacts& f, u32 id = 1, i32 from_depth = 0) {
    Proposal p;
    p.id = id;
    p.draft = d;
    p.facts = f;
    p.work = d;
    p.from_depth_m = from_depth;
    p.assessments = assess(p, Seed{0x5EED});
    return p;
}

const Assessment& of(const Proposal& p, u8 team) {
    for (const Assessment& a : p.assessments)
        if (a.team == team) return a;
    return p.assessments.front();
}

constexpr u8 kDeepBore = 0, kShallowFirst = 1, kEveryTonne = 2, kLegacyFirst = 3;

} // namespace

TEST("civic", "a draft and its facts survive the decision log's text") {
    const auto [d, f] = first_pit();
    CHECK_EQ(d.depth_m, 500);
    CHECK_EQ(d.pace_tpy, i64{5'000'000'000});
    CHECK_EQ(f.tonnes, i64{91'272'654'587});
    CHECK_EQ(f.tonnes_by_100m.size(), usize{10});
    CHECK_EQ(pit_to_text(d, f), std::string(kFirstPit));
    PitDraft d2;
    PitFacts f2;
    CHECK(pit_from_text(pit_to_text(d, f), d2, f2));
    CHECK(d2 == d);
    CHECK(f2 == f);
    // a key missing, or a number that is not one, is refused
    CHECK(!pit_from_text("radius=5000 depth=500", d2, f2));
    std::string bad = kFirstPit;
    bad.replace(bad.find("depth=500"), 9, "depth=5x0");
    CHECK(!pit_from_text(bad, d2, f2));
}

TEST("civic", "the tonnes to a depth come from the facts' table") {
    const auto [d, f] = first_pit();
    CHECK_EQ(tonnes_to_depth(f, 0), i64{0});
    CHECK_EQ(tonnes_to_depth(f, 100), f.tonnes_by_100m[0]);
    CHECK_EQ(tonnes_to_depth(f, 500), f.tonnes);
    CHECK_EQ(tonnes_to_depth(f, 250), f.tonnes_by_100m[1] + (f.tonnes_by_100m[2] - f.tonnes_by_100m[1]) / 2);
    CHECK(tonnes_to_depth(f, 300) < tonnes_to_depth(f, 310));
}

TEST("civic", "digging time and tonnes: whole seconds up, whole tonnes down") {
    const i64 pace = 3'000'000'000;
    CHECK_EQ(dig_time(pace, pace), kYear);
    CHECK_EQ(dig_time(0, pace), GameSeconds{0});
    CHECK_EQ(dug_in(kYear, pace), pace);
    CHECK_EQ(dug_in(kYear * 7 + 12345, pace), pace * 7 + 12345 * pace / kYear);
    for (i64 t : {i64{1}, i64{999}, i64{91'272'654'587}, i64{166'295'621'435}}) {
        const GameSeconds s = dig_time(t, pace);
        CHECK(dug_in(s, pace) >= t);
        CHECK(dug_in(s - 1, pace) < t);
    }
}

TEST("civic", "standing: the same seed, the same start, between 40 and 60") {
    const std::vector<i32> a = starting_standing(Seed{1}), b = starting_standing(Seed{1});
    CHECK(a == b);
    CHECK_EQ(a.size(), pit_teams().size());
    for (i32 s : a) CHECK(s >= 40 && s <= 60);
    bool differs = false;
    for (u64 k = 2; k < 12; ++k) differs = differs || starting_standing(Seed{k}) != a;
    CHECK(differs);
}

TEST("civic", "the teams assess the First Centre's pit by their doctrines") {
    const auto [d, f] = first_pit();
    const Proposal p = assessed(d, f);
    CHECK_EQ(p.assessments.size(), usize{4});
    const std::vector<Assessment> again = assess(p, Seed{0x5EED});
    CHECK_EQ(again.size(), usize{4});
    CHECK_EQ(again[1].tonnes, p.assessments[1].tonnes); // the same seed reads the same
    // 45° walls in 200 MPa granite are safe: nobody rejects them
    for (const Assessment& a : p.assessments) {
        CHECK(a.recommendation != Recommendation::Reject);
        CHECK(a.risk < 30);
        CHECK(!a.reasons.empty());
        // measured rock: within 4% (and each team's lean)
        CHECK(a.tonnes > f.tonnes * 93 / 100 && a.tonnes < f.tonnes * 108 / 100);
        CHECK(a.tonnes_lo < a.tonnes && a.tonnes < a.tonnes_hi);
    }
    CHECK(of(p, kDeepBore).recommendation == Recommendation::Approve);
    CHECK(of(p, kShallowFirst).recommendation == Recommendation::Amend);
    CHECK_EQ(of(p, kShallowFirst).counter->depth_m, 300);
    CHECK(of(p, kEveryTonne).recommendation == Recommendation::Amend); // 5 billion t a year is more than the city uses
    CHECK_EQ(of(p, kEveryTonne).counter->pace_tpy, i64{3'000'000'000});
    CHECK(of(p, kLegacyFirst).recommendation == Recommendation::Approve);

    // steep walls: both excavation teams reject them
    PitDraft steep = d;
    steep.overall_deg = 65;
    const Proposal q = assessed(steep, f);
    CHECK(of(q, kDeepBore).recommendation == Recommendation::Reject);
    CHECK(of(q, kShallowFirst).recommendation == Recommendation::Reject);

    // a shallow pit: Deep Bore wants 500 m
    PitDraft shallow = d;
    shallow.depth_m = 200;
    const Proposal r = assessed(shallow, f);
    CHECK(of(r, kDeepBore).recommendation == Recommendation::Amend);
    CHECK_EQ(of(r, kDeepBore).counter->depth_m, 500);
    CHECK(of(r, kShallowFirst).recommendation == Recommendation::Approve);

    // a deepening from 500 m: Shallow First's next stage is 300 m more, not a first stage of 300
    PitDraft deeper = d;
    deeper.depth_m = 1000;
    const Proposal s = assessed(deeper, f, 2, 500);
    CHECK(of(s, kShallowFirst).recommendation == Recommendation::Amend);
    CHECK_EQ(of(s, kShallowFirst).counter->depth_m, 800);
}

TEST("civic", "the committees decide by standing; a tie goes to the more cautious") {
    const auto [d, f] = first_pit();
    // Deep Bore stands higher; the materials committee is tied
    Proposal p = assessed(d, f);
    decide(p, {60, 40, 50, 50});
    CHECK_EQ(p.verdicts.size(), usize{2});
    CHECK(p.verdicts[0].recommendation == Recommendation::Approve);
    CHECK_EQ(p.verdicts[0].team, kDeepBore);
    CHECK(p.verdicts[1].recommendation == Recommendation::Amend);
    CHECK_EQ(p.verdicts[1].team, kEveryTonne);
    CHECK(p.outcome == Recommendation::Amend); // approved with conditions
    CHECK(p.stage == Stage::Scheduled);
    CHECK_EQ(p.work.depth_m, 500);
    CHECK_EQ(p.work.pace_tpy, i64{3'000'000'000});
    CHECK_EQ(p.conditions.size(), usize{1});
    CHECK_EQ(p.target_tonnes, f.tonnes);
    CHECK_EQ(p.starts, p.decided + kMobilisation);

    // Shallow First stands higher: a first stage to 300 m
    Proposal q = assessed(d, f);
    decide(q, {40, 60, 40, 60});
    CHECK(q.outcome == Recommendation::Amend);
    CHECK_EQ(q.work.depth_m, 300);
    CHECK_EQ(q.work.pace_tpy, i64{5'000'000'000}); // Legacy Stock First carried the materials committee
    CHECK_EQ(q.target_tonnes, tonnes_to_depth(f, 300));

    // steep walls: rejected outright
    PitDraft steep = d;
    steep.overall_deg = 65;
    Proposal r = assessed(steep, f);
    decide(r, {50, 50, 50, 50});
    CHECK(r.outcome == Recommendation::Reject);
    CHECK(r.stage == Stage::Rejected);
}

TEST("civic", "standing: the closest estimate gains, the other loses, within 10 and 90") {
    const auto [d, f] = first_pit();
    Proposal p = assessed(d, f);
    std::vector<i32> standing = {50, 50, 89, 11};
    const std::vector<u8> gained = settle_standing(p, standing);
    CHECK_EQ(gained.size(), usize{2});
    auto err = [&](u8 t) { return std::abs(of(p, t).tonnes - f.tonnes); };
    const u8 exc = err(kDeepBore) <= err(kShallowFirst) ? kDeepBore : kShallowFirst;
    const u8 mat = err(kEveryTonne) <= err(kLegacyFirst) ? kEveryTonne : kLegacyFirst;
    CHECK_EQ(gained[0], exc);
    CHECK_EQ(gained[1], mat);
    CHECK_EQ(standing[exc], 53);
    CHECK_EQ(standing[exc == kDeepBore ? kShallowFirst : kDeepBore], 47);
    for (i32 s : standing) CHECK(s >= 10 && s <= 90);
}

TEST("sim", "a proposal's life: assessed, decided, begun and dug at the exact seconds") {
    const auto [d, f] = first_pit();
    sim::World w = sim::World::create(Seed{0x5EED}, 8);
    std::vector<sim::Event> ev;
    const u32 id = w.propose(d, f);
    CHECK_EQ(id, u32{1});
    CHECK_EQ(w.propose(d, f), u32{0}); // one open proposal at a time
    const Proposal* p = w.proposal(id);
    CHECK(p->stage == Stage::Assessment);
    CHECK_EQ(p->assessed, assessment_time(f));
    CHECK_EQ(p->decided, p->assessed + kDeliberation);
    w.step(p->assessed - 1, ev);
    CHECK(w.proposal(id)->stage == Stage::Assessment);
    w.step(1, ev);
    CHECK(w.proposal(id)->stage == Stage::Deliberation);
    CHECK_EQ(w.proposal(id)->assessments.size(), usize{4});
    w.step(kDeliberation, ev);
    p = w.proposal(id);
    CHECK(p->stage == Stage::Scheduled || p->stage == Stage::Deferred || p->stage == Stage::Rejected);
    CHECK(p->stage == Stage::Scheduled); // sound walls: approved, with or without conditions
    const GameSeconds starts = p->starts;
    w.step(starts - w.time(), ev);
    CHECK(w.proposal(id)->stage == Stage::Construction);
    CHECK_EQ(w.pit_tonnes(), i64{0});
    w.step(kYear, ev);
    CHECK_EQ(w.pit_tonnes(), w.proposal(id)->work.pace_tpy); // a year at the pace
    // to the end in one step: done at the second the last tonne is out
    const i64 target = w.proposal(id)->target_tonnes;
    const i64 pace = w.proposal(id)->work.pace_tpy;
    const GameSeconds due = w.proposal(id)->next_time(); // the card's "wait for the last tonne"
    CHECK_EQ(due, starts + dig_time(target, pace));
    w.step(kYear * 100, ev);
    p = w.proposal(id);
    CHECK(p->stage == Stage::InService);
    CHECK_EQ(p->finished, due);
    CHECK_EQ(w.pit_tonnes(), target);
    const GameSeconds need = p->finished - starts;
    CHECK(need * pace / kYear >= target - 1 && (need - 1) * pace / kYear < target);
    CHECK_EQ(w.pit_floor_m(), p->work.depth_m);
    bool told = false;
    for (const sim::Event& e : ev) told = told || (e.time == p->finished && e.text.find("dug to") != std::string::npos);
    CHECK(told);
    // standing has moved: one team in each committee gained 3
    i32 moved = 0;
    const std::vector<i32> start = starting_standing(Seed{0x5EED});
    for (usize t = 0; t < start.size(); ++t) moved += std::abs(w.standing()[t] - start[t]);
    CHECK_EQ(moved, 12);
    // a deepening must go deeper than the floor
    CHECK_EQ(w.propose(d, f), u32{0});
}

TEST("sim", "a proposal runs the same through small steps and one jump") {
    const auto [d, f] = first_pit();
    sim::World a = sim::World::create(Seed{3}, 4), b = sim::World::create(Seed{3}, 4);
    std::vector<sim::Event> ea, eb;
    a.propose(d, f);
    b.propose(d, f);
    for (int i = 0; i < 40 * 12; ++i) a.step(kYear / 12, ea);
    b.step(kYear * 40, eb);
    const Proposal& pa = *a.proposal(1);
    const Proposal& pb = *b.proposal(1);
    CHECK(pa.stage == pb.stage);
    CHECK_EQ(pa.finished, pb.finished);
    CHECK_EQ(pa.starts, pb.starts);
    CHECK_EQ(a.pit_tonnes(), b.pit_tonnes());
    CHECK(a.standing() == b.standing());
    // part way through the digging, too
    sim::World c = sim::World::create(Seed{3}, 4), e = sim::World::create(Seed{3}, 4);
    c.propose(d, f);
    e.propose(d, f);
    for (int i = 0; i < 365 * 3; ++i) c.step(kDay, ea);
    e.step(kDay * 365 * 3, eb);
    CHECK(c.proposal(1)->stage == Stage::Construction);
    CHECK_EQ(c.pit_tonnes(), e.pit_tonnes());
    CHECK(c.pit_tonnes() > 0);
}

TEST("sim", "a withdrawn proposal stops where it is") {
    const auto [d, f] = first_pit();
    sim::World w = sim::World::create(Seed{3}, 4);
    std::vector<sim::Event> ev;
    const u32 id = w.propose(d, f);
    CHECK(!w.withdraw(id + 1));
    CHECK(w.withdraw(id));
    CHECK(!w.withdraw(id)); // once
    CHECK(w.proposal(id)->stage == Stage::Withdrawn);
    CHECK(w.open_proposal() == nullptr);
    w.step(kYear * 10, ev);
    CHECK(w.proposal(id)->stage == Stage::Withdrawn);
    CHECK_EQ(w.pit_tonnes(), i64{0});
    CHECK_EQ(w.propose(d, f), u32{2}); // and another can be put
}

TEST("record", "proposals and withdrawals are logged, and replay to the same world") {
    const auto [d, f] = first_pit();
    record::Session s(Seed{9}, 8);
    const u32 one = s.propose(d, f);
    s.tick(10);
    CHECK(s.withdraw(one));
    CHECK(!s.withdraw(one)); // not logged twice
    const u32 two = s.propose(d, f);
    CHECK_EQ(two, u32{2});
    CHECK(s.until_next_stage() > 0);
    s.start_jump(s.until_next_stage());
    while (!s.continue_jump(10, sim::JumpStopsOn::Nothing)) {}
    CHECK(s.world().proposal(two)->stage == Stage::Deliberation);
    s.start_jump(kYear * 30);
    while (!s.continue_jump(10, sim::JumpStopsOn::Nothing)) {}
    const std::string text = s.save().to_text();
    CHECK(text.find("propose 1 radius=5000") != std::string::npos);
    CHECK(text.find("withdraw 1") != std::string::npos);
    record::DecisionLog log;
    CHECK(record::DecisionLog::parse(text, log));
    std::string error;
    const auto again = record::Session::replay(log, &error);
    CHECK(again.has_value());
    if (again) {
        CHECK_EQ(hex_u64(again->world().state_hash()), hex_u64(s.world().state_hash()));
        CHECK_EQ(again->world().pit_tonnes(), s.world().pit_tonnes());
    }
    // a proposal the world would number otherwise is refused
    std::string bad = text;
    bad.replace(bad.find("propose 1 "), 10, "propose 7 ");
    CHECK(record::DecisionLog::parse(bad, log));
    CHECK(!record::Session::replay(log, &error).has_value());
}
