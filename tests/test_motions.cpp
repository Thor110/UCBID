// Shareholder motions and emergency powers (the night's N13).
#include "test.hpp"

#include "record/replay.hpp"
#include "sim/motions.hpp"
#include "sim/world.hpp"

using namespace ucbid;
using namespace ucbid::sim;
using civic::Work;

namespace {

void run(record::Session& s, GameSeconds t) {
    s.start_jump(t);
    while (!s.continue_jump(1000, JumpStopsOn::Nothing)) {}
}

} // namespace

TEST("motions", "the shareholders table motions from what they see, judged at the next meeting, never the same twice in five") {
    World w = World::create(Seed{1}, 8);
    std::vector<Event> ev;
    for (int i = 0; i < 400 && w.motions().size() < 6; ++i) w.step(kYear * 10, ev);
    CHECK(!w.motions().empty());
    for (usize i = 0; i < w.motions().size(); ++i) {
        const Motion& m = w.motions()[i];
        CHECK(!motion_text(m).empty());
        CHECK(m.support_pct >= 0 && m.support_pct <= 100);
        CHECK((m.state == MotionState::Lost) == (m.support_pct < 50));
        if (i + 1 < w.motions().size()) CHECK(m.state != MotionState::Open); // judged at the next meeting
        for (usize j = 0; j < i; ++j)
            if (w.motions()[j].kind == m.kind && w.motions()[j].region == m.region) CHECK(w.motions()[j].meeting + 5 <= m.meeting);
    }
    bool told = false;
    for (const Event& e : ev) told = told || e.text.find("shareholders' motion") != std::string::npos;
    CHECK(told);
}

TEST("motions", "emergency powers: only under an extinction-class threat; the work begins in a week, and trust pays") {
    record::Session s(Seed{4}, 8);
    const World& w = s.world();
    CHECK(!w.emergency_open());
    CHECK_EQ(s.propose_emergency(Work::Survey), u32{0});
    for (int i = 0; i < 1000 && !w.emergency_open(); ++i) run(s, kYear * 10);
    CHECK(w.emergency_open());
    if (!w.emergency_open()) return;
    const i32 before = w.trust().committee[civic::kHabitat];
    const u32 id = s.propose_emergency(Work::ReliefCity, 2);
    CHECK(id != 0);
    const civic::Proposal* p = w.proposal(id);
    CHECK(p->emergency && p->stage == civic::Stage::Scheduled && p->assessments.empty());
    CHECK_EQ(p->starts, w.time() + kEmergencyStart);
    const i32 after = std::max(before - kTrustEmergency, 0);
    CHECK_EQ(w.trust().committee[civic::kHabitat], after);
    CHECK_EQ(w.emergency_uses(), 1);
    run(s, civic::kTerm + kYear); // a meeting, and the three years it takes
    CHECK_EQ(w.relief_cities(2), 1);
    CHECK_EQ(w.emergency_uses(), 0); // the meeting has taken its price
    std::string error;
    const auto again = record::Session::replay(s.save(), &error);
    CHECK(again.has_value());
    if (again) CHECK_EQ(again->world().state_hash(), w.state_hash());
}
