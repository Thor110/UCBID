// The horizon (roadmap step 13): the Sun's brightening, the stages of the end, the endings, the snapshot
// stone and the scoreboard.
#include "test.hpp"

#include "civic/proposal.hpp"
#include "civic/sites.hpp"
#include "record/replay.hpp"
#include "sim/score.hpp"
#include "sim/tutorial.hpp"
#include "ui/screens.hpp"

using namespace ucbid;
using namespace ucbid::sim;

namespace {

constexpr const char* kFirstPit =
    "radius=5000 depth=500 slope=45 pace=3000000000 tonnes=91272654587 volume=35368166172 loose=55771403952 "
    "useful=82519177435 placed=8753477152 strength=200 soil=30 buildable=7015 knowledge=0 "
    "uses=3737883078,61274340056,0,17506954301,8753477150,2 "
    "stages=17888636730,37415034711,56144838733,74090421202,91272654587,107708152930,123409562122,"
    "138397484893,152688531539,166295621435";

void run(record::Session& s, GameSeconds amount) {
    s.start_jump(amount);
    while (!s.continue_jump(1000, JumpStopsOn::Nothing)) {}
}

// The tutorial played to its end (as test_civic's end-to-end test plays it), a year at a time.
void play_tutorial(record::Session& s) {
    using civic::Work;
    s.choose_site(civic::kDefaultSite);
    civic::PitDraft d;
    civic::PitFacts f;
    CHECK(civic::pit_from_text(kFirstPit, d, f));
    s.propose_work(Work::Survey);
    s.propose_work(Work::SeaLoop);
    s.propose_work(Work::CompostPrinter);
    s.propose_work(Work::Recycling);
    s.propose(d, f);
    bool roofed = false;
    for (int year = 0; year < 80 && s.world().site().sustained_at < 0; ++year) {
        const World& w = s.world();
        auto want = [&](Work k, i32 n) {
            if (w.works_count(k) + (w.open_proposal(k) ? 1 : 0) < n && w.can_propose(k)) s.propose_work(k);
        };
        want(Work::Placing, 1);
        want(Work::Waterworks, 1);
        want(Work::AirPlant, 1);
        want(Work::Terraces, 2);
        want(Work::Tunnel, 1);
        if (!roofed && w.works_count(Work::Terraces) >= 2 && w.can_propose(Work::Roof)) roofed = s.propose_work(Work::Roof) != 0;
        run(s, kYear);
    }
}

} // namespace

TEST("horizon", "the Sun brightens on Gough's curve") {
    CHECK_EQ(sun_brightness_ppm(0), i64{1'000'000});
    CHECK_EQ(brightness_text(1'000'000), std::string("100.000%"));
    // 1.1 billion years on: the runaway greenhouse's 1.107 times today's (§5.1)
    const i64 at_oceans = sun_brightness_ppm(kYear * 1'100'000'000);
    CHECK(at_oceans > 1'106'000 && at_oceans < 1'108'000);
    // the longest horizon: about 1.21 times
    const i64 at_most = sun_brightness_ppm(kLongestHorizon);
    CHECK(at_most > 1'210'000 && at_most < 1'214'000);
    CHECK_EQ(brightness_text(1'045'774), std::string("104.577%"));
    // it only ever brightens
    i64 last = 0;
    for (i64 y = 0; y <= 2'000'000'000; y += 50'000'000) {
        const i64 b = sun_brightness_ppm(kYear * y);
        CHECK(b >= last);
        last = b;
    }
    CHECK(end_stages()[0].years == 500'000'000 && end_stages()[3].years == 1'200'000'000);
    CHECK_EQ(horizon_presets().front(), kDefaultHorizon);
    CHECK_EQ(horizon_presets().back(), kLongestHorizon);
}

TEST("horizon", "the horizon is set at the start, logged, and replayed") {
    record::Session s(Seed{3}, 8);
    CHECK_EQ(s.world().horizon(), kDefaultHorizon);
    CHECK(!s.set_horizon_years(0));
    CHECK(!s.set_horizon_years(2'000'000'001));
    CHECK(s.set_horizon_years(1'500'000'000));
    CHECK_EQ(s.world().horizon(), kYear * 1'500'000'000);
    s.propose_work(civic::Work::Survey);
    CHECK(!s.set_horizon_years(1'000'000'000)); // once anything is proposed, it is set
    s.tick(10);
    const std::string text = s.save().to_text();
    CHECK(text.find("horizon 1500000000") != std::string::npos);
    std::string error;
    const auto again = record::Session::replay(s.save(), &error);
    CHECK(again.has_value());
    if (again) {
        CHECK_EQ(again->world().horizon(), kYear * 1'500'000'000);
        CHECK(again->world().state_hash() == s.world().state_hash());
    }
}

TEST("horizon", "at the horizon with no habitat the game is lost, and stays over") {
    record::Session s(Seed{5}, 8);
    CHECK(s.set_horizon_years(10));
    const i64 surface = s.world().total_population();
    run(s, kYear * 1000); // asked for more: the jump stops at the horizon
    const World& w = s.world();
    CHECK(w.ending() == Ending::Lost);
    CHECK_EQ(w.time(), kYear * 10);
    CHECK_EQ(w.ended_at(), kYear * 10);
    CHECK(w.lost()[static_cast<usize>(Loss::Stayed)] == w.total_population());
    CHECK(w.total_population() > surface / 2);
    CHECK(w.snapshots().empty()); // no stone: the First Centre never kept anyone
    bool said = false;
    for (const Event& e : s.take_events()) said = said || (e.kind == EventKind::Critical && e.text.find("The game is lost") != std::string::npos);
    CHECK(said);
    // nothing more happens, and nothing more can be put
    const u64 hash = w.state_hash();
    s.tick(100);
    run(s, kYear);
    CHECK(s.world().state_hash() == hash);
    CHECK(!s.world().can_propose(civic::Work::Survey));
    CHECK_EQ(s.propose_work(civic::Work::Survey), u32{0});
    CHECK(!s.transfer(0, 1, 1000));
    const Score sc = score(s.world());
    CHECK(sc.ending == Ending::Lost);
    CHECK_EQ(sc.saved, i64{0});
    CHECK_EQ(sc.saved_ppm, i64{0});
    CHECK_EQ(sc.time, sc.horizon);
}

TEST("horizon", "the stages of the end: the surface fails, and without a habitat humanity dies out") {
    record::Session s(Seed{6}, 8);
    CHECK(s.set_horizon_years(2'000'000'000));
    run(s, kYear * 600'000'000);
    CHECK_EQ(s.world().stages_passed(), u8{1}); // the plants fail at 500 million years
    i64 capacity = 0;
    for (const Region& r : s.world().regions()) capacity += r.capacity;
    CHECK(s.world().total_population() <= capacity);
    CHECK(s.world().lost()[static_cast<usize>(Loss::Stages)] > 0);
    CHECK(s.world().ending() == Ending::None);
    run(s, kYear * 1'000'000'000);
    const World& w = s.world();
    // the oxygen-rich air ends at 1.08 billion: no one can live at the surface, and no one lives below
    CHECK_EQ(w.stages_passed(), u8{2});
    CHECK(w.ending() == Ending::Lost);
    CHECK_EQ(w.total_population(), i64{0});
    CHECK(w.ended_at() >= kYear * 1'080'000'000 && w.ended_at() < kYear * 1'082'000'000);
    CHECK_EQ(w.lost()[static_cast<usize>(Loss::Stayed)], i64{0}); // they died with the air; none stayed to the horizon
}

TEST("horizon", "the snapshot stone, the Long Wait and the scoreboard, replayed") {
    record::Session s(Seed{4}, 8);
    CHECK(s.set_horizon_years(150)); // short: the legacy grid's uranium lasts past it
    play_tutorial(s);
    const World& w = s.world();
    CHECK(w.site().sustained_at > 0);
    CHECK(!w.snapshots().empty());
    CHECK(w.snapshots().front().moment == Moment::Founding);
    CHECK(w.snapshots().front().crowd > 1);
    run(s, kYear * 200);
    CHECK(w.ending() == Ending::LongWait);
    CHECK_EQ(w.time(), kYear * 150);
    const auto& shots = w.snapshots();
    // the stone's: a generation every 25 years, and the end
    usize generations = 0;
    for (usize i = 1; i < shots.size(); ++i) {
        CHECK(shots[i].time >= shots[i - 1].time);
        generations += shots[i].moment == Moment::Generation;
    }
    CHECK_EQ(generations, static_cast<usize>((kYear * 150 - w.site().sustained_at) / kGeneration));
    CHECK(shots.back().moment == Moment::Ending);
    CHECK(shots.back().residents > 0);
    for (const Snapshot& sn : shots) CHECK(sn.ground == Ground::Green && sn.brightness_ppm < 1'000'100);
    const Score sc = score(w);
    CHECK(sc.ending == Ending::LongWait);
    CHECK_EQ(sc.saved, w.site().residents);
    CHECK(sc.saved_ppm > 0 && sc.saved_ppm < 1'000);
    CHECK_EQ(sc.lost[static_cast<usize>(Loss::Stayed)], w.total_population());
    CHECK(sc.dug_t > 0 && sc.legacy_drawn_t > 0 && sc.legacy_left_t > 0);
    CHECK(sc.curve.size() >= shots.size());
    CHECK_EQ(sc.curve.front().time, GameSeconds{0});
    std::string error;
    const auto again = record::Session::replay(s.save(), &error);
    CHECK(again.has_value());
    if (again) {
        CHECK(again->world().state_hash() == w.state_hash());
        CHECK(again->world().snapshots() == shots);
    }
}

TEST("horizon", "power of its own (step 14): a geothermal plant outlasts the uranium, and the default game ends in the Long Wait") {
    record::Session s(Seed{4}, 8);
    play_tutorial(s);
    const World& w = s.world();
    CHECK(w.site().sustained_at > 0);
    const i64 fuel_before = w.flows().fuel_tpy;
    const u32 id = s.propose_work(civic::Work::Geothermal);
    CHECK(id != 0);
    for (int year = 0; year < 20 && w.works_count(civic::Work::Geothermal) == 0; ++year) run(s, kYear);
    CHECK_EQ(w.works_count(civic::Work::Geothermal), 1);
    CHECK_EQ(w.flows().own_w, civic::kGeothermalW);
    // the deep rock's first: the old grid's fuel only for what it cannot give
    CHECK(w.flows().fuel_tpy < fuel_before);
    CHECK_EQ(w.flows().fuel_tpy, mul_div(std::max<i64>(w.flows().demand_w - civic::kGeothermalW, 0), civic::kUraniumTonnesPerGWYear, 1'000'000'000));
    // and mines for the works' upkeep (the night's N7 and N10): over geological time only the rock can
    // make good what every renewal loses, once the old cities' stock is gone
    for (int k = 0; k < 5; ++k) { // steel, cement, copper, aluminium, rare earths
        CHECK(s.propose_work(civic::Work::Mine) != 0);
        for (int year = 0; year < 20 && w.open_proposal(civic::Work::Mine); ++year) run(s, kYear);
    }
    CHECK_EQ(w.works_count(civic::Work::Mine), 5);
    const i64 residents = w.site().residents;
    run(s, kYear * 1000);
    CHECK(w.site().residents == residents); // no one leaves
    run(s, kYear * 500'000'000);
    CHECK(w.condition_permille() >= 990); // the mines keep the works up
    CHECK(w.ending() == Ending::LongWait);
    CHECK_EQ(w.time(), kDefaultHorizon);
    CHECK_EQ(w.sustained_people(), residents);
    CHECK(w.meetings_held() > 1000); // a meeting every term the steps passed, one a step
    const Score sc = score(w);
    CHECK(sc.ending == Ending::LongWait && sc.saved == residents);
}

TEST("horizon", "the crowd at the stone, and the time-lapse kept to its size") {
    CHECK_EQ(crowd_for(50'000, 70, 1'000'000), 233);
    CHECK_EQ(crowd_for(10'000'000, 90, 100'000'000), 400); // at most
    CHECK_EQ(crowd_for(100, 10, 1'000), 1);
    CHECK_EQ(crowd_for(0, 0, 1'000'000), 1); // the caretaker
    CHECK_EQ(crowd_for(0, 0, 0), 0);
    std::vector<Snapshot> shots;
    for (i64 i = 0; i < 3000; ++i) {
        Snapshot sn;
        sn.time = i * kGeneration;
        sn.moment = i % 500 == 0 ? Moment::Stage : Moment::Generation;
        shots.push_back(sn);
    }
    thin_snapshots(shots);
    CHECK(shots.size() <= kMostSnapshots);
    CHECK(shots.size() > kMostSnapshots / 2);
    usize stages = 0;
    for (usize i = 0; i < shots.size(); ++i) {
        stages += shots[i].moment == Moment::Stage;
        if (i) CHECK(shots[i].time > shots[i - 1].time);
    }
    CHECK_EQ(stages, usize{6}); // the great moments all kept
}

TEST("view", "the scoreboard: L opens it so far; the ending opens it by itself") {
    ui::Settings st;
    ui::Bindings b;
    ui::Interface ui(st, b);
    record::Session session(Seed{7}, 16);
    CHECK(session.set_horizon_years(2));
    session.choose_site(civic::kDefaultSite);
    ui.set_session(&session);
    ui.show(ui::Interface::Screen::Game);
    ui::UiContext ctx;
    ui::DrawList dl;
    ui::UiRequests req;
    ui::UiInput in;
    in.real_ms = 16;
    auto shows = [&](std::string_view what) {
        for (const ui::DrawCmd& c : dl.commands())
            if (c.kind == ui::DrawCmd::Kind::Text && c.text.find(what) != std::string::npos) return true;
        return false;
    };
    ui.frame(in, ctx, 1920, 1080, dl, req);
    CHECK(!shows("The scoreboard"));
    in.pressed = {"L"};
    dl.clear();
    ui.frame(in, ctx, 1920, 1080, dl, req);
    in.pressed.clear();
    CHECK(shows("The scoreboard so far"));
    CHECK(shows("not yet laid"));
    CHECK(shows("Time survived"));
    CHECK(shows("of 72 arcs in service"));
    in.pressed = {"L"};
    dl.clear();
    ui.frame(in, ctx, 1920, 1080, dl, req);
    in.pressed.clear();
    CHECK(!shows("The scoreboard"));
    run(session, kYear * 5);
    CHECK(session.world().ending() == Ending::Lost);
    dl.clear();
    ui.frame(in, ctx, 1920, 1080, dl, req);
    CHECK(shows("The scoreboard"));
    CHECK(!shows("so far"));
    CHECK(shows("Lost"));
    CHECK(shows("those who stayed at the surface"));
}
