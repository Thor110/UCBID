// Relief cities, invitations and the community engagement units (the night's N11).
#include "test.hpp"

#include "record/replay.hpp"
#include "sim/relief.hpp"
#include "sim/world.hpp"

using namespace ucbid;
using namespace ucbid::sim;

TEST("relief", "who comes: the struggling and the threatened sooner, the trusted more, the honestly warned more") {
    RegionProfile thriving, struggling;
    thriving.development = 920;
    thriving.low_pct = 5;
    struggling.development = 480;
    struggling.low_pct = 25;
    CHECK(willing_permille(struggling, 0, 0, 50, false) > 2 * willing_permille(thriving, 0, 0, 50, false));
    // the dangers becoming clear: the sea taken, a disaster lately
    CHECK(willing_permille(thriving, 300, 0, 50, false) > willing_permille(thriving, 0, 0, 50, false));
    CHECK(willing_permille(thriving, 0, 20'000, 50, false) > willing_permille(thriving, 0, 0, 50, false));
    CHECK(willing_permille(thriving, 0, 0, 90, false) > willing_permille(thriving, 0, 0, 20, false));
    CHECK(willing_permille(thriving, 0, 0, 50, true) > willing_permille(thriving, 0, 0, 50, false));
    CHECK(willing_permille(struggling, 1000, 10'000'000, 100, true) <= 900);
    // the relief centre trains its units over ten years
    CHECK_EQ(units_after(0), i64{0});
    CHECK_EQ(units_after(3), i64{120});
    CHECK_EQ(units_after(50), kMostUnitsPerCity);
}

TEST("relief", "how many: the units' reach, a tenth of a region a year at most, the room, and steps of any length") {
    i64 rem = 0;
    // 100 units, 200 in a thousand accept: 400,000 a year
    CHECK_EQ(movers(100, 200, 50'000'000, 10'000'000, kYear, rem), i64{400'000});
    CHECK_EQ(movers(100, 200, 1'000'000, 10'000'000, kYear, rem), i64{100'000}); // a tenth of the region
    CHECK_EQ(movers(100, 200, 50'000'000, 7'000, kYear, rem), i64{7'000});      // the room
    CHECK_EQ(movers(0, 200, 50'000'000, 10'000'000, kYear, rem), i64{0});
    // twelve months come to a year exactly
    i64 a = 0, b = 0, total = 0;
    for (int m = 0; m < 12; ++m) total += movers(37, 123, 50'000'000, 10'000'000, kYear / 12, a);
    CHECK_EQ(total, movers(37, 123, 50'000'000, 10'000'000, kYear, b));
    // a step of geological length fills it
    CHECK_EQ(movers(10, 50, 50'000'000, 900'000, kYear * 1'000'000'000, rem), i64{900'000});
}

TEST("relief", "in the world: put to the committees, built, its units trained, people invited, and the save replays") {
    record::Session s(Seed{11}, 8);
    const World& w = s.world();
    CHECK(!w.can_propose_relief(-1) && !w.can_propose_relief(8));
    CHECK_EQ(s.propose_work(civic::Work::ReliefCity), u32{0}); // a relief city needs its region
    const i64 before = w.total_population();
    CHECK(s.propose_relief(3) != 0);
    CHECK(!w.can_propose_relief(4)); // one in committee at a time
    for (int y = 0; y < 10 && w.relief_cities(3) == 0; ++y) {
        s.start_jump(kYear);
        while (!s.continue_jump(1000, JumpStopsOn::Nothing)) {}
    }
    CHECK_EQ(w.relief_cities(3), 1);
    s.start_jump(kYear * 5);
    while (!s.continue_jump(1000, JumpStopsOn::Nothing)) {}
    CHECK(w.engagement_units(3) >= 4 * kUnitsPerCityYear);
    CHECK(w.willing_permille(3) > 0);
    CHECK(w.regions()[3].relief > 0);
    CHECK(w.regions()[3].relief <= kReliefCapacity);
    CHECK_EQ(w.regions()[3].relief, w.relief_people());
    // the move counts everyone still alive
    CHECK(w.total_population() > before / 2);
    // the save replays to the same world
    std::string error;
    const auto again = record::Session::replay(s.save(), &error);
    CHECK(again.has_value());
    if (again) CHECK_EQ(again->world().state_hash(), w.state_hash());
}
