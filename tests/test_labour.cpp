// The great work's crews, their skills and their training (the night's N12).
#include "test.hpp"

#include "record/replay.hpp"
#include "sim/labour.hpp"
#include "sim/world.hpp"

using namespace ucbid;
using namespace ucbid::sim;
using civic::Work;

TEST("labour", "who comes, what the works need, and how much longer they take without them") {
    const Skills v = volunteers(1'000'000'000);
    CHECK_EQ(v[static_cast<usize>(Skill::Construction)], i64{3'750'000}); // 7.5% of the workers, one in twenty
    CHECK_EQ(v[static_cast<usize>(Skill::Excavation)], i64{300'000});
    const civic::WorkAtSite fission{civic::work_info(Work::Fission).bill, civic::work_info(Work::Fission).build_time, 0};
    const Skills b = build_crew(Work::Fission, fission);
    i64 all = 0;
    for (i64 n : b) all += n;
    const i64 builders = civic::bill_tonnes(fission.bill) / (fission.build_time / kYear) / kBuildTonnesPerWorkerYear;
    CHECK(all <= builders && all >= builders - 3);
    CHECK(b[static_cast<usize>(Skill::Power)] > 0);
    const Skills fission_staff = run_crew(Work::Fission), pit_staff = run_crew(Work::Pit);
    CHECK_EQ(fission_staff[static_cast<usize>(Skill::Power)], i64{700});
    CHECK_EQ(pit_staff[0], i64{0});
    // stretched by the worst ratio, at most four times
    Skills need{}, spare{};
    need[1] = 100;
    spare[1] = 200;
    CHECK_EQ(stretched(kYear, need, spare), kYear);
    spare[1] = 50;
    CHECK_EQ(stretched(kYear, need, spare), 2 * kYear);
    spare[1] = 0;
    CHECK_EQ(stretched(kYear, need, spare), kMostStretch * kYear);
}

TEST("labour", "training: the trained settle at a working life's graduates, and leave as they retire") {
    CHECK_EQ(trained_after(0, 2'000, 0), i64{0});
    const i64 settled = 2'000 * kWorkingLifeYears;
    CHECK(std::abs(trained_after(0, 2'000, kYear * 10'000) - settled) <= 1);
    const i64 one_life = trained_after(1'000'000, 0, kWorkingLifeYears * kYear);
    CHECK(one_life > 367'000 && one_life < 369'000); // e^-1
    // a year in months, near a year at once
    i64 t = 0;
    for (int m = 0; m < 12; ++m) t = trained_after(t, 2'000, kYear / 12);
    CHECK(std::abs(t - trained_after(0, 2'000, kYear)) < 10);
}

TEST("labour", "in the world: the ledger, a mine begun short of miners, training centres and the standing orders") {
    record::Session s(Seed{7}, 1); // a small world: 4,104 volunteer miners
    const World& w = s.world();
    const World::Labour start = w.labour();
    CHECK(start.workers > 0);
    const Skills v = volunteers(start.workers);
    CHECK_EQ(start.have[static_cast<usize>(Skill::Construction)], v[static_cast<usize>(Skill::Construction)]);
    CHECK(start.need[static_cast<usize>(Skill::Construction)] >= civic::kCampCrew);
    auto until = [&](Work k, i32 n) {
        for (int y = 0; y < 40 && w.works_count(k) < n; ++y) {
            s.start_jump(kYear);
            while (!s.continue_jump(1000, JumpStopsOn::Nothing)) {}
        }
    };
    CHECK(s.propose_work(Work::Survey) != 0);
    until(Work::Survey, 1);
    // three mines' 6,000 miners are more than a small world's volunteers: the next begins short of them
    for (i32 n = 1; n <= 3; ++n) {
        CHECK(s.propose_work(Work::Mine) != 0);
        until(Work::Mine, n);
    }
    CHECK(w.labour().need[static_cast<usize>(Skill::Excavation)] > w.labour().have[static_cast<usize>(Skill::Excavation)]);
    const u32 second = s.propose_work(Work::Mine);
    CHECK(second != 0);
    for (int y = 0; y < 10 && w.proposal(second)->stage != civic::Stage::Construction; ++y) {
        s.start_jump(kYear / 4);
        while (!s.continue_jump(1000, JumpStopsOn::Nothing)) {}
    }
    CHECK_EQ(w.proposal(second)->at.build_time, kMostStretch * civic::work_info(Work::Mine).build_time);
    // a training centre sends its people to the skill most short
    CHECK(s.set_orders(Orders::Shortest));
    CHECK(s.propose_work(Work::TrainingCentre) != 0);
    until(Work::TrainingCentre, 1);
    s.start_jump(kYear * 5);
    while (!s.continue_jump(1000, JumpStopsOn::Nothing)) {}
    CHECK(w.labour().trained[static_cast<usize>(Skill::Excavation)] > 5'000);
    CHECK(s.set_orders(Orders::Even));
    s.start_jump(kYear);
    while (!s.continue_jump(1000, JumpStopsOn::Nothing)) {}
    CHECK(w.labour().trained[static_cast<usize>(Skill::Research)] > 0);
    std::string error;
    const auto again = record::Session::replay(s.save(), &error);
    CHECK(again.has_value());
    if (again) CHECK_EQ(again->world().state_hash(), w.state_hash());
}
