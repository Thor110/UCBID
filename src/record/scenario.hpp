// record: the standard scenario the determinism test runs (DESIGN.md §16.3).
//
// A fixed seed and a fixed list of decisions: close ticks, transfers, notes, and jumps of every length
// up to a million years. Every platform must reach the same state hash; the test and the headless tool
// both run it, and continuous integration compares the hash with the one recorded in the tests.
#pragma once

#include "record/replay.hpp"

namespace ucbid::record {

constexpr Seed kScenarioSeed{0x0000000000005EEDull};
constexpr i32 kScenarioRegions = 64;

Session standard_scenario(JobSystem* jobs = nullptr);

} // namespace ucbid::record
