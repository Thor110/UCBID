// sim: the world's state and how it moves forward (DESIGN.md §11).
//
// For now this is a stand-in: regions with people who grow towards what their region can carry, and
// rare disasters. It is here to carry the foundations (fixed-point arithmetic, seeds, the fixed tick
// order, the job system, events, the state hash, saving and replay) until the real stocks and flows of
// §11 replace it (roadmap steps 8 and 10). Everything the real simulation must obey, it obeys already.
#pragma once

#include "core/fixed.hpp"
#include "core/jobs.hpp"
#include "core/seed.hpp"
#include "core/time.hpp"

#include <string>
#include <vector>

namespace ucbid::sim {

enum class EventKind { Notice, Warning, Critical };
const char* event_kind_name(EventKind k);

struct Event {
    GameSeconds time = 0;
    EventKind kind = EventKind::Notice;
    i32 region = -1;
    std::string text;
};

struct Region {
    i64 population = 0;
    i64 capacity = 0;      // what the region can carry, for now
    Fixed growth_per_year; // how fast it closes the gap, per year
};

class World {
public:
    static World create(Seed seed, i32 region_count);

    Seed seed() const { return seed_; }
    GameSeconds time() const { return time_; }
    u64 steps() const { return steps_; }
    const std::vector<Region>& regions() const { return regions_; }
    i64 total_population() const;

    // Moves the world forward by dt seconds (dt > 0) in one step. Any step length is allowed; the same
    // sequence of steps always gives the same world. Events are appended to `events` in region order.
    void step(GameSeconds dt, std::vector<Event>& events, JobSystem* jobs = nullptr);

    // Decisions (recorded in the decision log by the caller).
    bool transfer(i32 from, i32 to, i64 people);

    // A digest of everything that makes up the state: equal digests, equal worlds.
    u64 state_hash() const;

private:
    Seed seed_;
    GameSeconds time_ = 0;
    u64 steps_ = 0;
    std::vector<Region> regions_;
};

} // namespace ucbid::sim
