// The full committee set, trust and the General Meeting (roadmap step 14).
#include "test.hpp"

#include "civic/committees.hpp"
#include "civic/trust.hpp"
#include "record/replay.hpp"
#include "sim/score.hpp"
#include "ui/screens.hpp"

#include <algorithm>

using namespace ucbid;
using namespace ucbid::civic;

namespace {

bool any_event(const std::vector<sim::Event>& ev, const std::string& part) {
    for (const sim::Event& e : ev)
        if (e.text.find(part) != std::string::npos) return true;
    return false;
}

// Works withdrawn as soon as they are being built, over and over, until `until`: a broken promise each
// time, with every committee the work goes to.
void break_promises(sim::World& w, GameSeconds until, std::vector<sim::Event>& ev) {
    static constexpr Work kKinds[] = {Work::GridTie, Work::Survey, Work::CompostPrinter, Work::Waterworks, Work::AirPlant,
                                      Work::Recycling, Work::Placing, Work::SeaLoop};
    while (w.time() < until) {
        for (Work k : kKinds) {
            const Proposal* open = w.open_proposal(k);
            if (open && open->stage == Stage::Construction) w.withdraw(open->id);
            else if (!open && w.can_propose(k)) w.propose_work(k);
        }
        w.step(kDay * 5, ev);
    }
}

} // namespace

TEST("meeting", "the full committee set: twelve committees, two teams each, every one sitting") {
    CHECK_EQ(starting_committees().size(), kCommittees);
    CHECK_EQ(teams().size(), usize{24});
    std::array<int, kCommittees> per{};
    for (const TeamInfo& t : teams()) ++per[t.committee];
    for (int n : per) CHECK_EQ(n, 2);
    // the five new committees each assess something the tutorial builds
    for (u8 c : {kFood, kResearch, kHealth, kResilience, kCulture}) {
        bool sits = false;
        for (usize k = 0; k < kWorks; ++k) sits = sits || work_info(static_cast<Work>(k)).committees[c];
        CHECK(sits);
    }
    CHECK(work_info(Work::RingLine).committees[kCulture]);
    CHECK(work_info(Work::Terraces).committees[kFood] && work_info(Work::Terraces).committees[kHealth]);
}

TEST("meeting", "trust: earned on time, lost when late, never past 0 or 100") {
    CHECK_EQ(delivered_trust(0, 100, 100), kTrustDelivered);
    CHECK_EQ(delivered_trust(0, 100, 99), kTrustDelivered);
    CHECK_EQ(delivered_trust(0, 100, 105), kTrustDelivered - 1); // a twentieth late: a tenth begun
    CHECK_EQ(delivered_trust(0, 100, 150), kTrustDelivered - 5);
    CHECK_EQ(delivered_trust(0, 100, 10'000), -kTrustLateMost);
    Trust t = starting_trust();
    CHECK_EQ(t.mean(), kTrustStart);
    t.add(kFood, 80);
    CHECK_EQ(t.committee[kFood], kTrustMost);
    t.add(kFood, -500);
    CHECK_EQ(t.committee[kFood], 0);
    CHECK_EQ(no_trust().meeting, 0);
}

TEST("meeting", "deliberation: shorter with trust, longer under a narrow mandate, none for small works under a wide one") {
    Proposal p;
    p.kind = Work::GridTie;
    p.at = work_at(Work::GridTie, site_info(kDefaultSite));
    Trust t = starting_trust();
    CHECK_EQ(deliberation_time(p, t, Mandate::Standard), kDeliberation);
    for (u8 c : committees_for(p.kind)) t.committee[c] = 100;
    CHECK_EQ(deliberation_time(p, t, Mandate::Standard), kDeliberation / 2);
    for (u8 c : committees_for(p.kind)) t.committee[c] = 0;
    CHECK_EQ(deliberation_time(p, t, Mandate::Standard), kDeliberation * 3 / 2);
    CHECK_EQ(deliberation_time(p, t, Mandate::Narrow), kDeliberation * 3);
    CHECK(small_work(p));
    CHECK_EQ(deliberation_time(p, t, Mandate::Wide), GameSeconds{0});
    Proposal pit;
    pit.kind = Work::Pit;
    CHECK(!small_work(pit));
    CHECK(deliberation_time(pit, starting_trust(), Mandate::Wide) == kDeliberation);
}

TEST("meeting", "the General Meeting: its trust, the votes that count, the mandate and the term's priorities") {
    MeetingFigures f;
    f.time = kTerm;
    f.number = 1;
    f.shareholders = 1'000'000;
    f.adults = 700'000;
    f.wellbeing = 60;
    f.measures = {30, 70, 70, 70, 20, 70, 50, 60, 60, 70, 10};
    Trust t = starting_trust();
    for (i32& c : t.committee) c = 90;
    Mandate m = Mandate::Standard;
    const Meeting a = hold_meeting(f, t, m, Seed{1});
    CHECK_EQ(a.record, 90);
    CHECK_EQ(a.trust, 70); // halfway to the committees'
    CHECK_EQ(t.meeting, 70);
    CHECK(a.voters > 0 && a.voters < f.adults);
    CHECK(a.valid <= a.voters && a.in_favour <= a.valid);
    CHECK(a.support_pct >= 65);
    CHECK(m == Mandate::Wide && a.before == Mandate::Standard && a.after == Mandate::Wide);
    // the measures the planet does worst on weigh most: the surface wild again (10), food (20)
    CHECK_EQ(a.weights[10], 3);
    CHECK_EQ(a.weights[4], 3);
    CHECK_EQ(a.weights[0], 2); // survival (30)
    CHECK_EQ(a.weights[6], 2); // travel (50)
    CHECK_EQ(a.weights[1], 1);
    // understanding: Culture & Learning's trust and the planet's learning raise it
    Trust low = t;
    low.committee[kCulture] = 0;
    MeetingFigures dull = f;
    dull.measures[8] = 0;
    Mandate m2 = Mandate::Standard;
    const Meeting b = hold_meeting(dull, low, m2, Seed{1});
    CHECK(b.understood_pct < a.understood_pct);
    // a dividend falling since the last meeting costs trust
    MeetingFigures worse = f;
    worse.first = false;
    worse.last_wellbeing = 70;
    Trust t3 = starting_trust();
    Mandate m3 = Mandate::Standard;
    const Meeting c = hold_meeting(worse, t3, m3, Seed{1});
    CHECK_EQ(c.change, -10);
    CHECK_EQ(c.trust, 30);
    // the same figures, the same meeting
    Trust t4 = starting_trust();
    Mandate m4 = Mandate::Standard;
    CHECK(hold_meeting(worse, t4, m4, Seed{1}) == c);
    // no trust: narrowed; and narrow already, dismissed
    Trust none = no_trust();
    Mandate n = Mandate::Standard;
    const Meeting d = hold_meeting(f, none, n, Seed{1});
    CHECK(!d.dismissed && n == Mandate::Narrow);
    const Meeting e = hold_meeting(f, none, n, Seed{2});
    CHECK(e.dismissed && n == Mandate::Narrow);
}

TEST("meeting", "the world: a meeting every term, one a step at most; works earn trust, broken promises lose it") {
    sim::World w = sim::World::create(Seed{0x5EED}, 8);
    std::vector<sim::Event> ev;
    CHECK_EQ(w.meetings_held(), u32{0});
    CHECK_EQ(w.next_meeting(), kTerm);
    const u32 id = w.propose_work(Work::Recycling);
    const i32 before = w.trust().committee[kMaterials];
    w.step(kYear * 2, ev);
    CHECK(w.proposal(id)->stage == Stage::InService);
    CHECK(w.proposal(id)->promised == w.proposal(id)->finished);
    CHECK_EQ(w.trust().committee[kMaterials], before + kTrustDelivered);
    CHECK_EQ(w.trust().committee[kFood], kTrustStart); // not its committee
    // a broken promise: stopped while it is being built
    const u32 tie = w.propose_work(Work::GridTie);
    for (int i = 0; i < 400 && w.proposal(tie)->stage != Stage::Construction; ++i) w.step(kDay, ev);
    CHECK(w.proposal(tie)->stage == Stage::Construction);
    const i32 energy = w.trust().committee[kEnergy];
    CHECK(w.withdraw(tie));
    CHECK_EQ(w.trust().committee[kEnergy], energy - kTrustBrokenPromise);
    // the first meeting, at five years
    w.step(kTerm - w.time() - 1, ev);
    CHECK_EQ(w.meetings_held(), u32{0});
    ev.clear();
    w.step(1, ev);
    CHECK_EQ(w.meetings_held(), u32{1});
    CHECK(any_event(ev, "The General Meeting, term 1"));
    CHECK_EQ(w.meetings().size(), usize{1});
    const Meeting& m = w.meetings().back();
    CHECK_EQ(m.time, kTerm);
    CHECK(m.voters > 0 && m.valid > 0);
    CHECK_EQ(w.trust().meeting, m.trust);
    i32 sum = 0;
    for (i32 x : w.weights()) sum += x;
    CHECK_EQ(sum, 3 + 3 + 2 + 2 + 7); // the term's priorities
    // a century in one step: twenty terms pass, one meeting is held, the last's
    w.step(kYear * 100, ev);
    CHECK_EQ(w.meetings_held(), u32{21});
    CHECK_EQ(w.meetings().size(), usize{2});
    CHECK_EQ(w.meetings().back().number, u32{21});
    // the crowd at the stone grows with trust
    CHECK(sim::crowd_for(50'000, 60, 1'000'000, 100) > sim::crowd_for(50'000, 60, 1'000'000, 0));
    CHECK_EQ(sim::crowd_for(50'000, 60, 1'000'000, 50), sim::crowd_for(50'000, 60, 1'000'000));
}

TEST("meeting", "dismissal: a new AI with no one's trust, or the end of the game, as chosen") {
    for (bool ends : {false, true}) {
        sim::World w = sim::World::create(Seed{0x5EED}, 8);
        CHECK(w.set_dismissal_ends(ends));
        std::vector<sim::Event> ev;
        break_promises(w, kTerm - kDay * 30, ev);
        CHECK(w.trust().mean() < 25);
        CHECK(!w.set_dismissal_ends(!ends)); // not once anything is proposed
        // the meetings narrow the mandate, then dismiss the AI
        for (int term = 0; term < 6 && w.ai() == 1 && w.ending() == sim::Ending::None; ++term) w.step(kTerm, ev);
        CHECK(any_event(ev, "the AI is dismissed"));
        if (ends) {
            CHECK(w.ending() == sim::Ending::Dismissed);
            CHECK_EQ(w.ai(), u32{1});
            const GameSeconds t = w.time();
            w.step(kYear, ev);
            CHECK_EQ(w.time(), t); // over
            CHECK(sim::score(w).ending == sim::Ending::Dismissed);
        } else {
            CHECK(w.ending() == sim::Ending::None);
            CHECK_EQ(w.ai(), u32{2});
            CHECK(w.mandate() == Mandate::Narrow);
            CHECK_EQ(w.trust().mean(), 0);
            CHECK_EQ(sim::score(w).ais, u32{2});
        }
    }
}

TEST("meeting", "the choice of what dismissal means is logged and replayed") {
    record::Session s(Seed{9}, 8);
    CHECK(s.set_dismissal_ends(true));
    s.propose_work(Work::Recycling);
    s.start_jump(kYear * 6);
    while (!s.continue_jump(1000, sim::JumpStopsOn::Nothing)) {}
    CHECK(s.world().dismissal_ends());
    CHECK(s.log().entries[0].verb == record::Verb::Dismissal);
    const std::string text = s.log().to_text();
    CHECK(text.find("dismissal ends") != std::string::npos);
    record::DecisionLog parsed;
    std::string error;
    CHECK(record::DecisionLog::parse(text, parsed, &error));
    const auto again = record::Session::replay(parsed, &error);
    CHECK(again.has_value());
    if (!again) return;
    CHECK(again->world().dismissal_ends());
    CHECK_EQ(again->world().meetings_held(), u32{1});
    CHECK_EQ(again->world().state_hash(), s.world().state_hash());
}

TEST("view", "the committees and the General Meeting on U; the debate's choice of what dismissal means") {
    ui::Settings st;
    ui::Bindings b;
    ui::Interface ui(st, b);
    record::Session session(Seed{7}, 16);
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
    CHECK(shows("If the General Meeting dismisses the AI"));
    CHECK(shows("a new AI takes over"));
    session.choose_site(kDefaultSite);
    in.pressed = {"U"};
    dl.clear();
    ui.frame(in, ctx, 1920, 1080, dl, req);
    in.pressed.clear();
    CHECK(shows("The committees and the General Meeting"));
    CHECK(shows("It has not sat yet"));
    CHECK(shows("Culture & Learning"));
    CHECK(shows("Two of Everything (standing"));
    session.start_jump(kYear * 6);
    while (!session.continue_jump(1000, sim::JumpStopsOn::Nothing)) {}
    dl.clear();
    ui.frame(in, ctx, 1920, 1080, dl, req);
    CHECK(shows("Term 1"));
    CHECK(shows("votes counted"));
    CHECK(shows("The term's priorities"));
}
