// The first proposal (roadmap step 7): the draft and its facts as text, the teams' assessments, the
// committees' decisions, standing, and the proposal's life in the world, through ticks and jumps alike.
#include "test.hpp"

#include "civic/proposal.hpp"
#include "core/fixed.hpp"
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
    "uses=3737883078,61274340056,0,17506954301,8753477150,2 "
    "stages=17888636730,37415034711,56144838733,74090421202,91272654587,107708152930,123409562122,"
    "138397484893,152688531539,166295621435";

std::pair<PitDraft, PitFacts> first_pit() {
    PitDraft d;
    PitFacts f;
    CHECK(pit_from_text(kFirstPit, d, f));
    return {d, f};
}

// The site at the start, as the world shows it: the legacy grid's 2 GW, the camp's 3 MW and its cooling.
SiteFigures start_site() {
    SiteFigures s;
    s.supply_w = kGridStartW;
    s.demand_w = kCampCrew * kWattsPerPerson;
    s.rejection_w = kCampCoolingW;
    s.heat_w = s.demand_w + kCampCrew * kHeatPerPerson;
    s.uranium_t = 1'000'000;
    return s;
}

Proposal assessed(const PitDraft& d, const PitFacts& f, u32 id = 1, i32 from_depth = 0, SiteFigures site = start_site()) {
    Proposal p;
    p.id = id;
    p.site = site;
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

constexpr u8 kDeepBore = 0, kShallowFirst = 1, kEveryTonne = 2, kLegacyFirst = 3, kOldFleet = 4, kDeepSink = 5;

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
    CHECK_EQ(a.size(), teams().size());
    for (i32 s : a) CHECK(s >= 40 && s <= 60);
    bool differs = false;
    for (u64 k = 2; k < 12; ++k) differs = differs || starting_standing(Seed{k}) != a;
    CHECK(differs);
}

TEST("civic", "the teams assess the First Centre's pit by their doctrines") {
    const auto [d, f] = first_pit();
    const Proposal p = assessed(d, f);
    CHECK_EQ(p.assessments.size(), usize{6}); // three committees, two teams each
    const std::vector<Assessment> again = assess(p, Seed{0x5EED});
    CHECK_EQ(again.size(), usize{6});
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
    // the grid can carry 5 billion t a year (1.8 GW), and the open pit sheds its heat (2 GW)
    CHECK(of(p, kOldFleet).recommendation == Recommendation::Approve);
    CHECK(of(p, kDeepSink).recommendation == Recommendation::Approve);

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

TEST("civic", "Energy & Heat read the site: the grid's power and where the heat can go") {
    const auto [d, f] = first_pit();
    // 10 billion t a year takes 3.5 GW: more than the grid's 2; Old Fleet holds it to what the grid carries
    PitDraft fast = d;
    fast.pace_tpy = 10'000'000'000;
    const Proposal p = assessed(fast, f);
    const Assessment& fleet = of(p, kOldFleet);
    CHECK(fleet.recommendation == Recommendation::Amend);
    CHECK(fleet.counter.has_value());
    if (fleet.counter) {
        CHECK(dig_power_w(fleet.counter->pace_tpy) <= kGridStartW - kCampCrew * kWattsPerPerson);
        CHECK(dig_power_w(fleet.counter->pace_tpy + 100'000'000) > kGridStartW - kCampCrew * kWattsPerPerson);
        CHECK_EQ(fleet.counter->pace_tpy % 100'000'000, i64{0});
    }
    // and its 3.5 GW of heat would warm the rock by more than 2 degrees a year: Deep Sink defers it
    CHECK(of(p, kDeepSink).recommendation == Recommendation::Defer);
    // with two sea loops in service, the heat can leave: Deep Sink approves
    SiteFigures cool = start_site();
    cool.rejection_w += 2 * kSeaLoopW;
    CHECK(of(assessed(fast, f, 1, 0, cool), kDeepSink).recommendation == Recommendation::Approve);
    // a little too much heat: Deep Sink holds the pace to what can leave
    PitDraft brisk = d;
    brisk.pace_tpy = 6'000'000'000;
    const Proposal brisk_p = assessed(brisk, f);
    const Assessment& sink = of(brisk_p, kDeepSink);
    CHECK(sink.recommendation == Recommendation::Amend);
    if (sink.counter) CHECK(sink.counter->pace_tpy < brisk.pace_tpy && sink.counter->pace_tpy >= 5'000'000'000);
    // no power to spare at all: Old Fleet defers
    SiteFigures dark = start_site();
    dark.demand_w = dark.supply_w;
    CHECK(of(assessed(d, f, 1, 0, dark), kOldFleet).recommendation == Recommendation::Defer);
}

TEST("civic", "the other works: committees, bills, and the teams' readings") {
    CHECK(work_by_id("sea_loop") == Work::SeaLoop);
    CHECK(work_by_id("nothing") == Work::Count);
    CHECK(committees_for(Work::Pit) == std::vector<u8>({kExcavation, kEnergy, kMaterials}));
    CHECK(committees_for(Work::GridTie) == std::vector<u8>({kEnergy, kMaterials}));
    CHECK(committees_for(Work::Recycling) == std::vector<u8>({kMaterials}));
    CHECK_EQ(bill_tonnes(Work::SeaLoop), i64{1'118'000});
    CHECK_EQ(bill_tonnes(Work::Pit), i64{0});
    for (Work w : {Work::GridTie, Work::SeaLoop, Work::Recycling, Work::CompostPrinter}) {
        Proposal p;
        p.id = 3;
        p.kind = w;
        p.site = start_site();
        p.assessments = assess(p, Seed{1});
        CHECK_EQ(p.assessments.size(), committees_for(w).size() * 2);
        for (const Assessment& a : p.assessments) {
            CHECK(!a.reasons.empty());
            CHECK(!a.counter.has_value());
            CHECK(a.tonnes > bill_tonnes(w) * 80 / 100 && a.tonnes < bill_tonnes(w) * 120 / 100);
            CHECK_EQ(a.years10, static_cast<i32>(work_info(w).build_time * 10 / kYear));
        }
        CHECK(assessment_time(p) >= 14 * kDay);
        decide(p, starting_standing(Seed{1}));
        CHECK_EQ(p.verdicts.size(), committees_for(w).size());
        CHECK_EQ(p.target_tonnes, i64{0});
    }
    // Deep Sink defers a grid tie while the site already makes three quarters of the heat that can leave
    Proposal tie;
    tie.kind = Work::GridTie;
    tie.site = start_site();
    tie.site.heat_w = tie.site.rejection_w;
    tie.assessments = assess(tie, Seed{1});
    CHECK(of(tie, kDeepSink).recommendation == Recommendation::Defer);
    tie.site = start_site();
    tie.assessments = assess(tie, Seed{1});
    CHECK(of(tie, kDeepSink).recommendation == Recommendation::Approve);
}

TEST("civic", "the site's arithmetic: digging's power, crew and heat; the rock's warming") {
    CHECK_EQ(dig_crew(5'000'000'000), i64{20'000});
    const i64 w = dig_power_w(5'000'000'000); // 3 kWh a tonne: 1.71 GW, and the crew's 60 MW
    CHECK(w > 1'700'000'000 && w < 1'800'000'000);
    CHECK_EQ(dig_heat_w(5'000'000'000), w + 20'000 * kHeatPerPerson);
    for (i64 power : {i64{0}, i64{1'000'000}, i64{1'997'000'000}, i64{10'000'000'000}}) {
        const i64 pace = pace_for_power(power);
        CHECK(dig_power_w(pace) <= power);
        CHECK(dig_power_w(pace + 10) > power); // (a tonne a year more is a third of a watt)
    }
    const i64 area_w = pit_cooling_w(5000); // 25 W a square metre over 78.5 km²
    CHECK(area_w > 1'960'000'000 && area_w < 1'965'000'000);
    CHECK_EQ(rock_warming_mk(kRockGJPerK), i64{1000});
    // a gigawatt into the rock for a year: 31.6 million GJ, 1.43 degrees
    CHECK_EQ(rock_warming_mk_per_year(1'000'000'000), i64{1434});
    CHECK_EQ(material_info(Material::Steel).legacy_g_per_person, i64{4'400'000});
}

TEST("civic", "the committees decide by standing; a tie goes to the more cautious") {
    const auto [d, f] = first_pit();
    // Deep Bore stands higher; the materials committee is tied
    Proposal p = assessed(d, f);
    decide(p, {60, 40, 50, 50, 50, 50});
    CHECK_EQ(p.verdicts.size(), usize{3});
    CHECK(p.verdicts[0].recommendation == Recommendation::Approve);
    CHECK_EQ(p.verdicts[0].team, kDeepBore);
    CHECK(p.verdicts[1].recommendation == Recommendation::Approve); // Energy & Heat: the grid and the pit can take it
    CHECK(p.verdicts[2].recommendation == Recommendation::Amend);
    CHECK_EQ(p.verdicts[2].team, kEveryTonne);
    CHECK(p.outcome == Recommendation::Amend); // approved with conditions
    CHECK(p.stage == Stage::Scheduled);
    CHECK_EQ(p.work.depth_m, 500);
    CHECK_EQ(p.work.pace_tpy, i64{3'000'000'000});
    CHECK_EQ(p.conditions.size(), usize{1});
    CHECK_EQ(p.target_tonnes, f.tonnes);
    CHECK_EQ(p.starts, p.decided + kMobilisation);

    // Shallow First stands higher: a first stage to 300 m
    Proposal q = assessed(d, f);
    decide(q, {40, 60, 40, 60, 50, 50});
    CHECK(q.outcome == Recommendation::Amend);
    CHECK_EQ(q.work.depth_m, 300);
    CHECK_EQ(q.work.pace_tpy, i64{5'000'000'000}); // Legacy Stock First carried the materials committee
    CHECK_EQ(q.target_tonnes, tonnes_to_depth(f, 300));

    // steep walls: rejected outright
    PitDraft steep = d;
    steep.overall_deg = 65;
    Proposal r = assessed(steep, f);
    decide(r, {50, 50, 50, 50, 50, 50});
    CHECK(r.outcome == Recommendation::Reject);
    CHECK(r.stage == Stage::Rejected);
}

TEST("civic", "standing: the closest estimate gains, the other loses, within 10 and 90") {
    const auto [d, f] = first_pit();
    Proposal p = assessed(d, f);
    std::vector<i32> standing = {50, 50, 89, 11, 50, 50};
    const std::vector<u8> gained = settle_standing(p, standing);
    CHECK_EQ(gained.size(), usize{3});
    auto err = [&](u8 t) { return std::abs(of(p, t).tonnes - f.tonnes); };
    const u8 exc = err(kDeepBore) <= err(kShallowFirst) ? kDeepBore : kShallowFirst;
    const u8 mat = err(kEveryTonne) <= err(kLegacyFirst) ? kEveryTonne : kLegacyFirst;
    CHECK_EQ(gained[0], exc);
    CHECK_EQ(gained[2], mat);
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
    CHECK_EQ(p->assessed, assessment_time(*p));
    CHECK_EQ(p->decided, p->assessed + kDeliberation);
    w.step(p->assessed - 1, ev);
    CHECK(w.proposal(id)->stage == Stage::Assessment);
    w.step(1, ev);
    CHECK(w.proposal(id)->stage == Stage::Deliberation);
    CHECK_EQ(w.proposal(id)->assessments.size(), usize{6});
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
    CHECK_EQ(moved, 18);
    // a deepening must go deeper than the floor
    PitDraft same = d;
    same.depth_m = w.pit_floor_m();
    CHECK_EQ(w.propose(same, f), u32{0});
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

// ---------------------------------------------------------------- the stocks and flows (step 8)

namespace {

// The first seed whose starting standing satisfies `want`, so a test can choose which teams carry their
// committees without depending on one seed's draw.
template <class F>
Seed seed_where(F want) {
    for (u64 k = 1; k < 1000; ++k)
        if (want(starting_standing(Seed{k}))) return Seed{k};
    return Seed{0};
}

// Runs the world on in steps of `dt` until `done` or `limit` seconds have passed; the events it made.
template <class F>
std::vector<sim::Event> run(sim::World& w, F done, GameSeconds dt = kDay * 30, GameSeconds limit = kYear * 60) {
    std::vector<sim::Event> ev;
    const GameSeconds end = w.time() + limit;
    while (!done() && w.time() < end) w.step(dt, ev);
    return ev;
}

// Puts a work and waits for it to come into service.
void build(sim::World& w, Work kind) {
    const u32 id = w.propose_work(kind);
    CHECK(id != 0);
    run(w, [&] { return !stage_open(w.proposal(id)->stage); });
    CHECK(w.proposal(id)->stage == Stage::InService);
}

bool any_event(const std::vector<sim::Event>& ev, const std::string& part) {
    for (const sim::Event& e : ev)
        if (e.text.find(part) != std::string::npos) return true;
    return false;
}

} // namespace

TEST("sim", "the old cities' stock: a person's share of each material, region by region") {
    const sim::World w = sim::World::create(Seed{4}, 16);
    const i64 people = w.total_population();
    for (Material m : {Material::Steel, Material::Copper, Material::Uranium}) {
        const i64 per = material_info(m).legacy_g_per_person;
        const i64 total = w.legacy_total(m);
        CHECK(total >= mul_div(people, per * 80, 100'000'000) && total <= mul_div(people, per * 120, 100'000'000));
    }
    CHECK_EQ(w.legacy_total(Material::Compost), i64{0});
    CHECK_EQ(w.legacy().size(), usize{16});
    CHECK(sim::World::create(Seed{4}, 16).state_hash() == w.state_hash());
}

TEST("sim", "the camp alone: the grid, its fuel, its heat, its waste") {
    sim::World w = sim::World::create(Seed{4}, 8);
    const sim::Flows f = w.flows();
    CHECK_EQ(f.supply_w, kGridStartW);
    CHECK_EQ(f.crew, kCampCrew);
    CHECK_EQ(f.demand_w, kCampCrew * kWattsPerPerson);
    CHECK_EQ(f.heat_w, f.demand_w + kCampCrew * kHeatPerPerson);
    CHECK_EQ(f.to_air_w, f.heat_w); // the camp's cooling takes it all
    CHECK_EQ(f.to_rock_w, i64{0});
    const i64 uranium = w.legacy_total(Material::Uranium);
    std::vector<sim::Event> ev;
    w.step(kYear * 10, ev);
    // ten years of 3 MW: 262,974 MWh, and 6 t of uranium (200 t a gigawatt-year)
    CHECK_EQ(w.site().energy_mwh, i64{262'974}); // (floored)
    CHECK_EQ(w.site().fuel_t, i64{6});
    CHECK_EQ(uranium - w.legacy_total(Material::Uranium), i64{6});
    CHECK_EQ(w.legacy_drawn()[index(Material::Uranium)], i64{6});
    // the jars wait, with no printer; the rest is all to be placed, with no recycling centre
    CHECK_EQ(w.site().yard[index(Material::Organics)], i64{1200});
    CHECK_EQ(w.site().yard[index(Material::Waste)], i64{1000});
    CHECK_EQ(w.site().yard[index(Material::Compost)], i64{0});
}

TEST("sim", "a compost printer and a recycling centre close the camp's loops") {
    sim::World w = sim::World::create(Seed{4}, 8);
    build(w, Work::CompostPrinter);
    build(w, Work::Recycling);
    const civic::Tonnes before = w.site().yard;
    const i64 compost = w.site().compost_t, recovered = w.site().recovered_t;
    std::vector<sim::Event> ev;
    w.step(kYear * 10, ev);
    // the jars go to the printer as they come (there is no topsoil yet: compost is the jars alone)
    CHECK_EQ(w.site().yard[index(Material::Organics)], i64{0});
    CHECK_EQ(w.site().compost_t - compost, i64{1200});
    // 95% of the metals, 90% of the glass, 60% of the polymers come back
    CHECK_EQ(w.site().yard[index(Material::Steel)] - before[index(Material::Steel)], i64{237});
    CHECK_EQ(w.site().yard[index(Material::Glass)] - before[index(Material::Glass)], i64{270});
    CHECK_EQ(w.site().yard[index(Material::Polymers)] - before[index(Material::Polymers)], i64{240});
    CHECK(w.site().recovered_t - recovered > 0);
    CHECK_EQ(w.site().shortfall_t, i64{0});
    // their bills came from the old cities' stock: the yard was empty
    CHECK_EQ(w.legacy_drawn()[index(Material::Steel)], work_info(Work::CompostPrinter).bill[index(Material::Steel)] +
                                                            work_info(Work::Recycling).bill[index(Material::Steel)]);
    CHECK(!w.can_propose(Work::Recycling)); // one is all the camp needs
    CHECK(w.can_propose(Work::CompostPrinter));
}

TEST("sim", "the dig: its spoil to the yard by use, the works' aggregate from the yard first") {
    const auto [d, f] = first_pit();
    sim::World w = sim::World::create(Seed{4}, 8);
    PitDraft slow = d;
    slow.pace_tpy = 2'000'000'000;
    const u32 pit = w.propose(slow, f);
    run(w, [&] { return w.pit_tonnes() > 10'000'000'000; });
    const civic::Tonnes& yard = w.site().yard;
    i64 spoil = 0;
    for (Material m : {Material::Topsoil, Material::Aggregate, Material::CementRock, Material::RoadBase, Material::Fill, Material::Waste})
        spoil += yard[index(m)];
    // every tonne dug, and besides it the crew's own waste: some 9,000 people at 95 kg a year for five years
    CHECK(spoil >= w.pit_tonnes() && spoil <= w.pit_tonnes() + 10'000);
    CHECK_EQ(w.legacy_drawn()[index(Material::Steel)], w.pit_tonnes() / 20'000); // the wear, to the tonne
    // two thirds of it aggregate, as the facts say
    CHECK(yard[index(Material::Aggregate)] * 100 / w.pit_tonnes() >= 66 && yard[index(Material::Aggregate)] * 100 / w.pit_tonnes() <= 67);
    CHECK(w.flows().pace == w.proposal(pit)->work.pace_tpy);
    CHECK(w.site().pit_radius_m == 5000);
    // a sea loop's 900,000 t of aggregate comes from the yard, and its tunnel's rock goes back to it
    const i64 drawn = w.legacy_drawn()[index(Material::Aggregate)];
    const i64 yard_before = w.site().yard[index(Material::Aggregate)];
    const i64 dug_before = w.pit_tonnes();
    build(w, Work::SeaLoop);
    CHECK_EQ(w.legacy_drawn()[index(Material::Aggregate)], drawn);
    const i64 from_pit = mul_div(w.pit_tonnes() - dug_before, f.uses_t[1], [&] {
        i64 all = 0;
        for (i64 u : f.uses_t) all += u;
        return all;
    }());
    const i64 change = w.site().yard[index(Material::Aggregate)] - yard_before;
    const i64 expect = from_pit - 900'000 + work_info(Work::SeaLoop).spoil_t;
    CHECK(change >= expect - 10 && change <= expect + 10);
}

TEST("sim", "a pace the grid cannot carry is held to one it can, until a tie brings more") {
    // Deep Sink carries Energy & Heat (it approves once a sea loop takes the heat), Legacy Stock First
    // carries Materials (8 billion t a year is within its 10): the committees approve a pace the grid
    // cannot carry
    // (by more than the 3 a side a finished work can move them)
    const Seed seed = seed_where([](const std::vector<i32>& s) { return s[5] > s[4] + 6 && s[3] > s[2] + 6; });
    CHECK(seed.value != 0);
    const auto [d, f] = first_pit();
    sim::World w = sim::World::create(seed, 8);
    build(w, Work::SeaLoop);
    PitDraft fast = d;
    fast.pace_tpy = 8'000'000'000;
    const u32 id = w.propose(fast, f);
    std::vector<sim::Event> ev = run(w, [&] { return w.proposal(id)->stage == Stage::Construction; }, kDay);
    const Proposal& p = *w.proposal(id);
    CHECK(p.stage == Stage::Construction);
    CHECK_EQ(p.work.pace_tpy, i64{8'000'000'000});
    const i64 held = p.pace_now;
    CHECK(held < p.work.pace_tpy);
    CHECK(dig_power_w(held) <= kGridStartW - kCampCrew * kWattsPerPerson);
    CHECK(dig_power_w(held + 1'000'000) > kGridStartW - kCampCrew * kWattsPerPerson);
    CHECK(any_event(ev, "held to"));
    // the heat the grid's power makes: some of it to the sea
    w.step(kYear, ev);
    CHECK(w.flows().to_sea_w == 0 || w.site().ocean_heat_gj > 0);
    // a tie: when it is in service, the pace is back to what was approved, from that very second
    const u32 tie = w.propose_work(Work::GridTie);
    ev = run(w, [&] { return w.proposal(tie)->stage == Stage::InService; }, kDay * 10);
    CHECK(w.proposal(tie)->stage == Stage::InService);
    CHECK_EQ(w.proposal(id)->pace_now, i64{8'000'000'000});
    CHECK_EQ(w.proposal(id)->pace_from, w.proposal(tie)->finished);
    CHECK(any_event(ev, "back to its approved"));
    // and it finishes at the second the arithmetic says, from that change of pace
    const GameSeconds due = w.proposal(id)->next_time();
    CHECK_EQ(due, w.proposal(id)->pace_from + dig_time(w.proposal(id)->target_tonnes - w.proposal(id)->pace_tonnes, i64{8'000'000'000}));
    w.step(kYear * 30, ev);
    CHECK(w.proposal(id)->stage == Stage::InService);
    CHECK_EQ(w.proposal(id)->finished, due);
}

TEST("sim", "heat that cannot leave warms the rock; a sea loop takes it to the deep ocean") {
    // Old Fleet carries Energy & Heat (the grid can carry it), Legacy Stock First carries Materials:
    // 9 billion t a year approved, more heat than the open pit can shed
    const Seed seed = seed_where([](const std::vector<i32>& s) { return s[4] > s[5] + 6 && s[3] > s[2] + 6; });
    CHECK(seed.value != 0);
    const auto [d, f] = first_pit();
    sim::World w = sim::World::create(seed, 8);
    build(w, Work::GridTie);
    PitDraft fast = d;
    fast.pace_tpy = 9'000'000'000;
    const u32 id = w.propose(fast, f);
    run(w, [&] { return w.proposal(id)->stage == Stage::Construction; }, kDay);
    CHECK(w.proposal(id)->stage == Stage::Construction);
    CHECK_EQ(w.proposal(id)->pace_now, i64{9'000'000'000});
    const sim::Flows fl = w.flows();
    CHECK(fl.to_rock_w > 1'000'000'000);
    CHECK_EQ(fl.to_air_w, fl.air_w);
    std::vector<sim::Event> ev;
    w.step(kYear, ev);
    const i64 mk = rock_warming_mk(w.site().rock_heat_gj);
    CHECK(mk > 1000 && mk < rock_warming_mk_per_year(fl.to_rock_w) + 1);
    CHECK(any_event(ev, "has warmed 1 degrees"));
    // the same heat, stepped a day at a time, stores about the same (the spreading is worked per step)
    // ...and a sea loop takes it to the deep water
    build(w, Work::SeaLoop);
    const sim::Flows after = w.flows();
    CHECK(after.to_sea_w > 0);
    const i64 ocean = w.site().ocean_heat_gj;
    w.step(kYear, ev);
    CHECK(w.site().ocean_heat_gj - ocean == mul_div(after.to_sea_w, kYear, 1'000'000'000));
    CHECK(w.site().heat_sea_gj == w.site().ocean_heat_gj);
}

TEST("sim", "works: one of a kind open at a time, as many as the site can take, all logged and replayed") {
    record::Session s(Seed{4}, 8);
    CHECK(s.propose_work(Work::Pit) == 0);
    const u32 a = s.propose_work(Work::SeaLoop);
    CHECK(a != 0);
    CHECK_EQ(s.propose_work(Work::SeaLoop), u32{0}); // one open of a kind
    const u32 b = s.propose_work(Work::GridTie);
    CHECK(b != 0);
    const auto [d, f] = first_pit();
    CHECK(s.propose(d, f) != 0); // the pit is a kind of its own
    CHECK(s.withdraw(b));
    s.start_jump(kYear * 10);
    while (!s.continue_jump(20, sim::JumpStopsOn::Nothing)) {}
    CHECK(s.world().proposal(a)->stage == Stage::InService);
    const std::string text = s.save().to_text();
    CHECK(text.find("propose 1 kind=sea_loop") != std::string::npos);
    CHECK(text.find("propose 2 kind=grid_tie") != std::string::npos);
    std::string error;
    const auto again = record::Session::replay(s.save(), &error);
    CHECK(again.has_value());
    if (again) CHECK_EQ(hex_u64(again->world().state_hash()), hex_u64(s.world().state_hash()));
    // a work the world does not know is refused
    std::string bad = text;
    bad.replace(bad.find("kind=grid_tie"), 13, "kind=moon_base");
    record::DecisionLog log;
    CHECK(record::DecisionLog::parse(bad, log));
    CHECK(!record::Session::replay(log, &error).has_value());
}
