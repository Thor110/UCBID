#include "test.hpp"

#include "sim/clock.hpp"
#include "sim/jump.hpp"

using namespace ucbid;
using namespace ucbid::sim;

TEST("sim", "a world is made the same from the same seed") {
    const World a = World::create(Seed{7}, 32), b = World::create(Seed{7}, 32);
    CHECK_EQ(a.state_hash(), b.state_hash());
    CHECK(a.state_hash() != World::create(Seed{8}, 32).state_hash());
}

TEST("sim", "stepping does not depend on the job system's threads") {
    JobSystem one(1), four(4);
    World a = World::create(Seed{7}, 64), b = World::create(Seed{7}, 64);
    std::vector<Event> ea, eb;
    for (int i = 0; i < 300; ++i) {
        a.step(kYear * 100, ea, &one);
        b.step(kYear * 100, eb, &four);
    }
    CHECK_EQ(a.state_hash(), b.state_hash());
    CHECK_EQ(ea.size(), eb.size());
    for (usize i = 0; i < ea.size() && i < eb.size(); ++i) CHECK_EQ(ea[i].text, eb[i].text);
}

TEST("sim", "transfers move people, never make them") {
    World w = World::create(Seed{3}, 8);
    const i64 before = w.total_population();
    CHECK(w.transfer(0, 1, 1000));
    CHECK_EQ(w.total_population(), before);
    CHECK(!w.transfer(0, 0, 1));
    CHECK(!w.transfer(0, 99, 1));
    CHECK(!w.transfer(0, 1, w.regions()[0].population + 1));
}

TEST("sim", "the clock turns real time into close ticks") {
    Clock c;
    CHECK_EQ(c.advance(60000), i64{1}); // a real minute at x1: one tick
    c.set_speed_index(9);               // x1,000
    CHECK_EQ(c.speed(), i64{1000});
    CHECK_EQ(c.advance(1000), i64{16}); // 1,000 game seconds: 16 ticks, 40 s carried
    CHECK_EQ(c.advance(20), i64{1});    // +20 s of game time: 60 s carried, one more tick
    c.set_paused(true);
    CHECK_EQ(c.advance(100000), i64{0});
    c.set_speed_index(42);
    CHECK_EQ(c.speed_index(), 9);
}

TEST("sim", "a jump's steps add up exactly and are fine enough") {
    for (GameSeconds amount : Jump::presets()) {
        Jump j(amount);
        World w = World::create(Seed{1}, 4);
        std::vector<Event> ev;
        i64 steps = 0;
        while (!j.finished()) {
            j.run(w, 1, JumpStopsOn::Nothing, ev);
            ++steps;
        }
        CHECK_EQ(j.done(), amount);
        CHECK_EQ(w.time(), amount);
        CHECK(steps >= 200);
        CHECK(steps <= 3000);
    }
    Jump odd(kYear * 1234 + 17); // any amount typed, down to the second
    World w = World::create(Seed{1}, 4);
    std::vector<Event> ev;
    while (!odd.finished()) odd.run(w, 1000, JumpStopsOn::Nothing, ev);
    CHECK_EQ(w.time(), kYear * 1234 + 17);
}

TEST("sim", "a jump stops for the events chosen") {
    Jump j(kYear * 100000000);
    World w = World::create(Seed{11}, 64);
    std::vector<Event> ev;
    Event stop;
    Jump::Outcome o = Jump::Outcome::Running;
    while (o == Jump::Outcome::Running) o = j.run(w, 100, JumpStopsOn::CriticalOnly, ev, &stop);
    CHECK(o == Jump::Outcome::Stopped);
    CHECK(stop.kind == EventKind::Critical);
    CHECK(j.done() < j.requested());
}
