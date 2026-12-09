// The first proposal (roadmap step 7): the draft and its facts as text, the teams' assessments, the
// committees' decisions, standing, and the proposal's life in the world, through ticks and jumps alike.
#include "test.hpp"

#include "civic/proposal.hpp"
#include "civic/sites.hpp"
#include "core/fixed.hpp"
#include "core/text.hpp"
#include "record/replay.hpp"
#include "sim/tutorial.hpp"
#include "sim/world.hpp"

#include <algorithm>
#include <cstdio>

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
    s.surveyed = true; // (see the survey's own test for the site before it)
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

// Standing for every team: the first ones as given, the rest 50.
std::vector<i32> standing_of(std::initializer_list<i32> first) {
    std::vector<i32> s(first);
    s.resize(teams().size(), 50);
    return s;
}

const Assessment& of(const Proposal& p, u8 team) {
    for (const Assessment& a : p.assessments)
        if (a.team == team) return a;
    return p.assessments.front();
}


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
    CHECK_EQ(p.assessments.size(), usize{12}); // six committees, two teams each (Resilience since step 14)
    const std::vector<Assessment> again = assess(p, Seed{0x5EED});
    CHECK_EQ(again.size(), usize{12});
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
    // the site surveyed, its water mapped: the Water and Ecology teams approve the first pit
    for (u8 t : {kAquiferGuard, kClosedLoop, kRewild, kWorkFirst}) CHECK(of(p, t).recommendation == Recommendation::Approve);
    // before a survey, Aquifer Guard approves it on a condition: no blast until the survey is done
    SiteFigures unsurveyed = start_site();
    unsurveyed.surveyed = false;
    const Proposal u = assessed(d, f, 1, 0, unsurveyed);
    CHECK(of(u, kAquiferGuard).recommendation == Recommendation::Amend);
    CHECK(of(u, kAquiferGuard).first == Work::Survey);
    CHECK(!of(u, kAquiferGuard).counter.has_value());
    // a deepening with billions of tonnes of fill and waste placed nowhere: Rewild defers it
    PitDraft again_deeper = d;
    again_deeper.depth_m = 1000;
    SiteFigures heaped = start_site();
    heaped.unplaced_t = 5'000'000'000;
    CHECK(of(assessed(again_deeper, f, 2, 500, heaped), kRewild).recommendation == Recommendation::Defer);
    heaped.placings = 1;
    CHECK(of(assessed(again_deeper, f, 2, 500, heaped), kRewild).recommendation == Recommendation::Approve);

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
    CHECK(committees_for(Work::Pit) == std::vector<u8>({kExcavation, kEnergy, kWater, kMaterials, kEcology, kResilience}));
    CHECK(committees_for(Work::Tunnel) == std::vector<u8>({kExcavation, kTransport, kEnergy, kWater, kMaterials, kResilience}));
    CHECK(committees_for(Work::Terraces) == std::vector<u8>({kExcavation, kHabitat, kWater, kFood, kHealth, kCulture}));
    CHECK(committees_for(Work::Survey) == std::vector<u8>({kExcavation, kWater, kResearch}));
    // every committee of §8.1 sits on something (step 14)
    for (u8 c = 0; c < kCommittees; ++c) {
        bool sits = false;
        for (usize k = 0; k < kWorks; ++k) sits = sits || work_info(static_cast<Work>(k)).committees[c];
        CHECK(sits);
    }
    CHECK(committees_for(Work::GridTie) == std::vector<u8>({kEnergy, kMaterials, kResilience}));
    CHECK(committees_for(Work::Recycling) == std::vector<u8>({kMaterials}));
    CHECK_EQ(bill_tonnes(Work::SeaLoop), i64{1'118'000});
    CHECK_EQ(bill_tonnes(Work::Pit), i64{0});
    for (usize k = 1; k < kWorks; ++k) {
        const Work w = static_cast<Work>(k);
        Proposal p;
        p.id = 3;
        p.kind = w;
        p.site = start_site();
        p.at = work_at(w, site_info(kDefaultSite));
        CHECK(p.at.bill == work_info(w).bill); // Kymenlaakso's are the catalogue's own
        p.assessments = assess(p, Seed{1});
        CHECK_EQ(p.assessments.size(), committees_for(w).size() * 2);
        for (const Assessment& a : p.assessments) {
            CHECK(!a.reasons.empty());
            CHECK(!a.counter.has_value());
            CHECK(a.tonnes > bill_tonnes(w) * 80 / 100 && a.tonnes < bill_tonnes(w) * 120 / 100);
            CHECK_EQ(a.years10, static_cast<i32>(work_info(w).build_time * 10 / kYear));
            CHECK(a.recommendation != Recommendation::Reject); // nothing is rejected outright at the start
        }
        CHECK(assessment_time(p) >= 14 * kDay);
        decide(p, starting_standing(Seed{1}));
        CHECK_EQ(p.verdicts.size(), committees_for(w).size());
        CHECK_EQ(p.target_tonnes, i64{0});
    }
    // Deep Sink defers a grid tie while the site already makes three quarters of the heat that can leave
    Proposal tie;
    tie.kind = Work::GridTie;
    tie.at = work_at(Work::GridTie, site_info(kDefaultSite));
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
    decide(p, standing_of({60, 40, 50, 50, 50, 50}));
    CHECK_EQ(p.verdicts.size(), usize{6});
    CHECK(p.verdicts[0].recommendation == Recommendation::Approve);
    CHECK_EQ(p.verdicts[0].team, kDeepBore);
    CHECK(p.verdicts[1].recommendation == Recommendation::Approve); // Energy & Heat: the grid and the pit can take it
    CHECK(p.verdicts[2].recommendation == Recommendation::Approve); // Water & Atmosphere: the site is surveyed
    CHECK(p.verdicts[3].recommendation == Recommendation::Amend);
    CHECK_EQ(p.verdicts[3].team, kEveryTonne);
    CHECK(p.verdicts[4].recommendation == Recommendation::Approve); // Ecology & Surface
    CHECK(p.outcome == Recommendation::Amend); // approved with conditions
    CHECK(p.stage == Stage::Scheduled);
    CHECK_EQ(p.work.depth_m, 500);
    CHECK_EQ(p.work.pace_tpy, i64{3'000'000'000});
    CHECK_EQ(p.conditions.size(), usize{1});
    CHECK_EQ(p.target_tonnes, f.tonnes);
    CHECK_EQ(p.starts, p.decided + kMobilisation);

    // Shallow First stands higher: a first stage to 300 m
    Proposal q = assessed(d, f);
    decide(q, standing_of({40, 60, 40, 60, 50, 50}));
    CHECK(q.outcome == Recommendation::Amend);
    CHECK_EQ(q.work.depth_m, 300);
    CHECK_EQ(q.work.pace_tpy, i64{5'000'000'000}); // Legacy Stock First carried the materials committee
    CHECK_EQ(q.target_tonnes, tonnes_to_depth(f, 300));

    // steep walls: rejected outright
    PitDraft steep = d;
    steep.overall_deg = 65;
    Proposal r = assessed(steep, f);
    decide(r, standing_of({50, 50, 50, 50, 50, 50}));
    CHECK(r.outcome == Recommendation::Reject);
    CHECK(r.stage == Stage::Rejected);

    // before a survey, with Aquifer Guard carrying Water & Atmosphere: approved, waiting for the survey
    SiteFigures unsurveyed = start_site();
    unsurveyed.surveyed = false;
    Proposal u = assessed(d, f, 1, 0, unsurveyed);
    std::vector<i32> guard = standing_of({60, 40, 40, 60, 50, 50});
    guard[kAquiferGuard] = 60;
    guard[kClosedLoop] = 40;
    decide(u, guard);
    CHECK(u.stage == Stage::Scheduled);
    CHECK(u.waits_for == Work::Survey);
    bool said = false;
    for (const std::string& c : u.conditions) said = said || c.find("Not before a survey") != std::string::npos;
    CHECK(said);
    // and with Closed Loop carrying it, nothing waits
    guard[kAquiferGuard] = 40;
    guard[kClosedLoop] = 60;
    decide(u, guard);
    CHECK(u.waits_for == Work::Count);
}

TEST("civic", "standing: the closest estimate gains, the other loses, within 10 and 90") {
    const auto [d, f] = first_pit();
    Proposal p = assessed(d, f);
    std::vector<i32> standing = standing_of({50, 50, 89, 11, 50, 50});
    const std::vector<u8> gained = settle_standing(p, standing);
    CHECK(gained.size() >= usize{5} && gained.size() <= usize{6}); // (a committee whose teams tie moves no one)
    auto err = [&](u8 t) { return std::abs(of(p, t).tonnes - f.tonnes); };
    const u8 exc = err(kDeepBore) <= err(kShallowFirst) ? kDeepBore : kShallowFirst;
    const u8 mat = err(kEveryTonne) <= err(kLegacyFirst) ? kEveryTonne : kLegacyFirst;
    CHECK_EQ(gained[0], exc);
    CHECK(std::find(gained.begin(), gained.end(), mat) != gained.end());
    CHECK_EQ(standing[exc], 53);
    CHECK_EQ(standing[exc == kDeepBore ? kShallowFirst : kDeepBore], 47);
    for (i32 s : standing) CHECK(s >= 10 && s <= 90);
}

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

// A world whose site has been surveyed (step 9): Aquifer Guard lets any boring begin.
sim::World surveyed_world(Seed seed, i32 regions) {
    sim::World w = sim::World::create(seed, regions);
    build(w, Work::Survey);
    return w;
}

bool any_event(const std::vector<sim::Event>& ev, const std::string& part) {
    for (const sim::Event& e : ev)
        if (e.text.find(part) != std::string::npos) return true;
    return false;
}

} // namespace

TEST("sim", "a proposal's life: assessed, decided, begun and dug at the exact seconds") {
    const auto [d, f] = first_pit();
    sim::World w = surveyed_world(Seed{0x5EED}, 8);
    std::vector<sim::Event> ev;
    const std::vector<i32> start = w.standing();
    const u32 id = w.propose(d, f);
    CHECK_EQ(id, u32{2});
    CHECK_EQ(w.propose(d, f), u32{0}); // one open proposal at a time
    const Proposal* p = w.proposal(id);
    CHECK(p->stage == Stage::Assessment);
    CHECK_EQ(p->assessed, p->proposed + assessment_time(*p));
    // the committees deliberate by their trust (step 14): the survey, delivered, has earned some
    CHECK_EQ(p->decided, p->assessed + deliberation_time(*p, w.trust(), w.mandate()));
    CHECK(p->decided - p->assessed < kDeliberation);
    w.step(p->assessed - w.time() - 1, ev);
    CHECK(w.proposal(id)->stage == Stage::Assessment);
    w.step(1, ev);
    CHECK(w.proposal(id)->stage == Stage::Deliberation);
    CHECK_EQ(w.proposal(id)->assessments.size(), usize{12});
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
    // standing has moved: one team in each of its six committees gained 3, the other lost 3 (unless
    // their estimates came out the same)
    i32 moved = 0;
    for (usize t = 0; t < start.size(); ++t) moved += std::abs(w.standing()[t] - start[t]);
    CHECK(moved >= 30 && moved <= 36 && moved % 6 == 0);
    // a deepening must go deeper than the floor
    PitDraft same = d;
    same.depth_m = w.pit_floor_m();
    CHECK_EQ(w.propose(same, f), u32{0});
}

TEST("sim", "a proposal runs the same through small steps and one jump") {
    const auto [d, f] = first_pit();
    sim::World a = surveyed_world(Seed{3}, 4), b = surveyed_world(Seed{3}, 4);
    std::vector<sim::Event> ea, eb;
    const u32 id = a.propose(d, f);
    CHECK_EQ(b.propose(d, f), id);
    for (int i = 0; i < 40 * 12; ++i) a.step(kYear / 12, ea);
    b.step(kYear * 40, eb);
    const Proposal& pa = *a.proposal(id);
    const Proposal& pb = *b.proposal(id);
    CHECK(pa.stage == pb.stage);
    CHECK_EQ(pa.finished, pb.finished);
    CHECK_EQ(pa.starts, pb.starts);
    CHECK_EQ(a.pit_tonnes(), b.pit_tonnes());
    CHECK(a.standing() == b.standing());
    // part way through the digging, too
    sim::World c = surveyed_world(Seed{3}, 4), e = surveyed_world(Seed{3}, 4);
    c.propose(d, f);
    e.propose(d, f);
    for (int i = 0; i < 365 * 3; ++i) c.step(kDay, ea);
    e.step(kDay * 365 * 3, eb);
    CHECK(c.proposal(id)->stage == Stage::Construction);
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
    sim::World w = surveyed_world(Seed{4}, 8);
    const i64 steel_before = w.legacy_drawn()[index(Material::Steel)]; // the survey's own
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
    CHECK_EQ(w.legacy_drawn()[index(Material::Steel)] - steel_before, w.pit_tonnes() / 20'000); // the wear, to the tonne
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
    sim::World w = surveyed_world(seed, 8);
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
    sim::World w = surveyed_world(seed, 8);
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
    const i64 before = rock_warming_mk(w.site().rock_heat_gj); // up to a day's, as the run above stepped
    w.step(kYear, ev);
    const i64 mk = rock_warming_mk(w.site().rock_heat_gj);
    CHECK(mk > 1000 && mk - before <= rock_warming_mk_per_year(fl.to_rock_w) + 1); // (and a thousandth for the rounding)
    CHECK(any_event(ev, "has warmed 1 degrees"));
    // the same heat, stepped a day at a time, stores about the same (the spreading is worked per step)
    // ...and a sea loop takes it to the deep water
    build(w, Work::SeaLoop);
    const sim::Flows after = w.flows();
    CHECK(after.to_sea_w > 0);
    const i64 ocean = w.site().ocean_heat_gj;
    w.step(kYear, ev);
    const i64 sea = w.site().ocean_heat_gj - ocean, want = mul_div(after.to_sea_w, kYear, 1'000'000'000);
    CHECK(sea >= want && sea <= want + 1); // and a part of a gigajoule carried from before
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

// ---------------------------------------------------------------- the tutorial (step 9)

TEST("civic", "the thirteen land stations: their figures, the difficulties, the teams' case") {
    CHECK_EQ(sites().size(), usize{13});
    CHECK(site_info(kDefaultSite).id == "kymenlaakso");
    CHECK(site_info(kDefaultSite).cell == "8911262eda7ffff");
    for (u8 i = 0; i < sites().size(); ++i) {
        CHECK_EQ(site_by_id(site_info(i).id), i);
        for (u8 j = 0; j < i; ++j) CHECK(site_info(i).cell != site_info(j).cell);
        CHECK(!site_case(site_info(i)).empty());
    }
    CHECK_EQ(site_by_id("atlantis"), static_cast<u8>(sites().size()));
    const std::vector<u8> by = sites_by_difficulty();
    CHECK_EQ(by.size(), usize{4});
    CHECK(site_info(by[0]).id == "kymenlaakso" && site_info(by[1]).id == "free_state");
    CHECK(site_info(by[2]).id == "haut_mbomou" && site_info(by[3]).id == "hodh");
    CHECK(random_site(Seed{7}) == random_site(Seed{7}));
    CHECK(random_site(Seed{7}) < sites().size());
    // a heat loop is a tunnel as long as the way to the sea: 30 km at Kymenlaakso, 1,800 at Haut-Mbomou
    const SiteInfo& hard = site_info(by[2]);
    const WorkAtSite near = work_at(Work::SeaLoop, site_info(kDefaultSite));
    const WorkAtSite far = work_at(Work::SeaLoop, hard);
    CHECK_EQ(near.build_time, 4 * kYear);
    CHECK_EQ(far.build_time, kYear + 180 * kYear);
    CHECK_EQ(far.bill[index(Material::Steel)], near.bill[index(Material::Steel)] * 60);
    CHECK_EQ(far.spoil_t, near.spoil_t * 60);
    // water: the waterworks' bill grows as it is scarcer
    const SiteInfo& desert = site_info(by[3]);
    CHECK(desert.water == Water::None);
    const WorkAtSite water = work_at(Work::Waterworks, desert);
    CHECK_EQ(water.bill[index(Material::Steel)], 4 * work_info(Work::Waterworks).bill[index(Material::Steel)]);
    CHECK_EQ(water_w_per_person(desert), i64{400});
    // the desert's air takes a third of what Finland's does; its grid a twentieth
    CHECK(pit_cooling_w(desert, 5000) * 3 < pit_cooling_w(site_info(kDefaultSite), 5000));
    CHECK_EQ(pit_cooling_w(site_info(kDefaultSite), 5000), pit_cooling_w(5000));
    // Deep Sink is against the far sites, for the near one
    auto deep_sink = [](const SiteInfo& s) {
        for (const SiteArgument& a : site_case(s))
            if (a.team == kDeepSink) return a.for_it;
        return false;
    };
    CHECK(deep_sink(site_info(kDefaultSite)));
    CHECK(!deep_sink(hard));
}

TEST("sim", "the site is chosen before anything is proposed, sets the site's figures, and replays") {
    const u8 hard = sites_by_difficulty()[2];
    record::Session s(Seed{4}, 8);
    CHECK(!s.world().site_chosen());
    CHECK(!s.choose_site(static_cast<u8>(sites().size())));
    CHECK(s.choose_site(hard));
    CHECK(!s.choose_site(kDefaultSite)); // once
    const sim::Flows f = s.world().flows();
    CHECK_EQ(f.supply_w, site_info(hard).grid_w); // 100 MW: the old grid hardly reaches it
    const u32 loop = s.propose_work(Work::SeaLoop);
    CHECK(s.world().proposal(loop)->at.build_time == work_at(Work::SeaLoop, site_info(hard)).build_time);
    s.tick(60);
    const std::string text = s.save().to_text();
    CHECK(text.find("@0 site haut_mbomou") != std::string::npos);
    std::string error;
    const auto again = record::Session::replay(s.save(), &error);
    CHECK(again.has_value());
    if (again) {
        CHECK_EQ(again->world().site_index(), hard);
        CHECK_EQ(hex_u64(again->world().state_hash()), hex_u64(s.world().state_hash()));
    }
    // a site nobody knows is refused
    std::string bad = text;
    bad.replace(bad.find("site haut_mbomou"), 16, "site moon_base01");
    record::DecisionLog log;
    CHECK(record::DecisionLog::parse(bad, log));
    CHECK(!record::Session::replay(log, &error).has_value());
    // once anything is proposed, the site is fixed: Kymenlaakso, if none was chosen
    sim::World w = sim::World::create(Seed{4}, 8);
    CHECK(w.propose_work(Work::Survey) != 0);
    CHECK(w.site_chosen());
    CHECK_EQ(w.site_index(), kDefaultSite);
    CHECK(!w.choose_site(hard));
}

TEST("sim", "no boring before the survey: an approved pit waits for it, and begins when it is done") {
    // Aquifer Guard carries Water & Atmosphere
    const Seed seed = seed_where([](const std::vector<i32>& s) { return s[kAquiferGuard] > s[kClosedLoop]; });
    CHECK(seed.value != 0);
    const auto [d, f] = first_pit();
    sim::World w = sim::World::create(seed, 8);
    const u32 pit = w.propose(d, f);
    std::vector<sim::Event> ev = run(w, [&] { return w.proposal(pit)->stage != Stage::Assessment &&
                                                     w.proposal(pit)->stage != Stage::Deliberation &&
                                                     w.time() > w.proposal(pit)->decided + kMobilisation; });
    const Proposal* p = w.proposal(pit);
    CHECK(p->stage == Stage::Scheduled);
    CHECK(p->waits_for == Work::Survey);
    CHECK_EQ(p->starts, GameSeconds{-1});
    CHECK_EQ(p->next_time(), GameSeconds{-1});
    CHECK(any_event(ev, "waiting for a survey of the site"));
    CHECK_EQ(w.pit_tonnes(), i64{0});
    // the survey: when it is in service, the first blast, that very second
    const u32 survey = w.propose_work(Work::Survey);
    run(w, [&] { return w.proposal(survey)->stage == Stage::InService; }, kDay);
    CHECK(w.proposal(pit)->stage == Stage::Construction);
    CHECK_EQ(w.proposal(pit)->starts, w.proposal(survey)->finished);
    // and a pit put after it is read as surveyed: what was generated is now inferred
    PitFacts generated = f;
    generated.knowledge = 2;
    sim::World v = surveyed_world(seed, 8);
    const u32 later = v.propose(d, generated);
    CHECK_EQ(v.proposal(later)->facts.knowledge, u8{1});
}

TEST("sim", "the tutorial, end to end: from the site to the first 50,000 on their own loops") {
    record::Session s(Seed{4}, 8);
    CHECK_EQ(sim::tutorial_next(sim::tutorial(s.world())), usize{0});
    CHECK(s.choose_site(kDefaultSite));
    const auto [d, f] = first_pit();
    PitDraft pit = d;
    pit.pace_tpy = 3'000'000'000;
    s.propose_work(Work::Survey);
    s.propose_work(Work::SeaLoop);
    s.propose_work(Work::CompostPrinter);
    s.propose_work(Work::Recycling);
    CHECK(s.propose(pit, f) != 0);
    CHECK(!s.world().can_propose(Work::Terraces)); // nothing dug: no benches to make terraces of
    CHECK(!s.world().can_propose(Work::Tunnel));
    bool roofed = false;
    std::vector<sim::TutorialStep> steps;
    for (int year = 0; year < 80; ++year) { // a year at a time, as a player jumps (in steps of a day)
        const sim::World& w = s.world();
        auto want = [&](Work k, i32 n) {
            if (w.works_count(k) + (w.open_proposal(k) ? 1 : 0) < n && w.can_propose(k)) s.propose_work(k);
        };
        want(Work::Placing, 1);
        want(Work::Waterworks, 1);
        want(Work::AirPlant, 1);
        want(Work::Terraces, 2);
        want(Work::Tunnel, 1);
        if (!roofed && w.works_count(Work::Terraces) >= 2 && w.can_propose(Work::Roof)) roofed = s.propose_work(Work::Roof) != 0;
        s.start_jump(kYear);
        while (!s.continue_jump(100, sim::JumpStopsOn::Nothing)) {}
        steps = sim::tutorial(s.world());
        if (sim::tutorial_next(steps) == steps.size()) break;
    }
    const sim::World& w = s.world();
    for (const sim::TutorialStep& st : steps) CHECK(st.done);
    CHECK_EQ(sim::tutorial_next(steps), steps.size());
    CHECK(w.site().sustained_at > 0);
    CHECK(w.site().residents >= kFirstPopulation);
    CHECK_EQ(w.site().moved_in % kArrivalParty, i64{0}); // they came a party at a time
    const sim::Flows fl = w.flows();
    CHECK(fl.residents <= fl.keeps.least());
    CHECK_EQ(fl.to_rock_w, i64{0});
    CHECK(fl.life_w == fl.residents * (kWattsPerPerson + water_w_per_person(site_info(kDefaultSite)) + kAirWPerPerson) + fl.food_w);
    // the food (the night's N4): the sunlit benches feed a few thousand at Kymenlaakso's 60°N, the deep
    // farms the rest, at 6.6 kW a person, less once the research has made it cheaper
    CHECK(fl.sun_fed > 1000 && fl.sun_fed < fl.residents);
    CHECK_EQ(fl.food_w, (fl.residents - fl.sun_fed) * w.deep_food_w()); // by what has been researched (N5)
    CHECK(w.site().farmed_t > 0);
    // it replays to the same world
    std::string error;
    const auto again = record::Session::replay(s.save(), &error);
    CHECK(again.has_value());
    if (again) CHECK_EQ(hex_u64(again->world().state_hash()), hex_u64(w.state_hash()));

    // and when the legacy uranium is spent, the research has long since found uranium in the sea (the
    // night's N5 and N6): the old grid's reactors burn it, and the people stay
    std::vector<sim::Event> ev;
    sim::World later = w;
    for (int i = 0; i < 4'000 && later.legacy_total(Material::Uranium) > 0; ++i) later.step(10 * kYear, ev);
    later.step(kYear, ev);
    CHECK_EQ(later.legacy_total(Material::Uranium), i64{0});
    CHECK(later.researched(civic::Effect::SeawaterUranium));
    CHECK(!later.site().fuel_spent);
    CHECK(later.site().sea_uranium_t > 0);
    CHECK_EQ(later.site().residents, w.site().residents);
}
