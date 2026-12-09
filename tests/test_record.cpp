#include "test.hpp"

#include "golden.hpp"
#include "core/text.hpp"
#include "record/scenario.hpp"

using namespace ucbid;
using namespace ucbid::record;

TEST("record", "a log survives being written and read") {
    const Session s = standard_scenario();
    const DecisionLog saved = s.save();
    DecisionLog read;
    std::string error;
    CHECK(DecisionLog::parse(saved.to_text(), read, &error));
    CHECK_EQ(read.to_text(), saved.to_text());
    CHECK_EQ(error, std::string());
    // the scenario puts every kind of work, the first ring line among them (step 11)
    bool line = false;
    for (const civic::Proposal& p : s.world().proposals()) line |= p.kind == civic::Work::RingLine;
    CHECK(line);
}

TEST("record", "a broken log is refused, with the reason") {
    DecisionLog log;
    std::string error;
    CHECK(!DecisionLog::parse("hello\n", log, &error));
    CHECK(!DecisionLog::parse("ucbid-log 1\nseed 0x1\n@10 note a\n@5 note b\n", log, &error));
    CHECK(error.find("line 4") != std::string::npos);
    CHECK(!DecisionLog::parse("ucbid-log 1\n@0 fly 1 2\n", log, &error));
    CHECK(!DecisionLog::parse("ucbid-log 1\n@0 jump 10 20\n", log, &error)); // ran more than asked
}

TEST("record", "replaying a log gives the same world") {
    const Session live = standard_scenario();
    std::string error;
    const auto again = Session::replay(live.save(), &error);
    CHECK(again.has_value());
    if (again) CHECK_EQ(hex_u64(again->world().state_hash()), hex_u64(live.world().state_hash()));
    CHECK_EQ(error, std::string());
}

TEST("record", "a log that does not fit its world is refused") {
    DecisionLog log = standard_scenario().save();
    for (Entry& e : log.entries)
        if (e.verb == Verb::Jump) {
            e.b -= 1; // a jump that stopped a second short of a step boundary
            break;
        }
    std::string error;
    CHECK(!Session::replay(log, &error).has_value());
    CHECK(!error.empty());
}

TEST("determinism", "the standard scenario reaches the recorded state hash") {
    // The same on every platform, compiler and thread count (DESIGN.md §16.3). If this fails on one
    // platform only, something platform-dependent has reached the simulation: find it; never just
    // update the hash. Update it only for a deliberate change to the simulation, and say so.
    const Session s = standard_scenario();
    CHECK_EQ(hex_u64(s.world().state_hash()), std::string(golden::kScenarioStateHash));
    CHECK_EQ(s.world().time(), golden::kScenarioTime);
}

TEST("determinism", "the thread count makes no difference") {
    JobSystem one(1), many(8);
    CHECK_EQ(standard_scenario(&one).world().state_hash(), standard_scenario(&many).world().state_hash());
}
