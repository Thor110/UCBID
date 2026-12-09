// sim: the world's state and how it moves forward (DESIGN.md §11).
//
// For now the people are a stand-in: regions with people who grow towards what their region can carry,
// and rare disasters. The first real works are here since roadmap step 7: proposals put to the
// committees (civic/proposal.hpp), which move on through assessment, deliberation and decision at their
// own times, and, once approved, the First Centre's pit, dug at the pace approved. It is here to carry the foundations (fixed-point arithmetic, seeds, the fixed tick
// order, the job system, events, the state hash, saving and replay) until the real stocks and flows of
// §11 replace it (roadmap steps 8 and 10). Everything the real simulation must obey, it obeys already.
#pragma once

#include "core/fixed.hpp"
#include "core/jobs.hpp"
#include "core/seed.hpp"
#include "core/time.hpp"
#include "civic/proposal.hpp"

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
    // Puts a draft of the First Centre's pit to the committees; its id, or 0 if one is already open (only
    // one at a time) or the draft makes no sense.
    u32 propose(const civic::PitDraft& draft, const civic::PitFacts& facts);
    // Takes back a proposal still in committee or scheduled, or stops one under construction.
    bool withdraw(u32 id);

    const std::vector<civic::Proposal>& proposals() const { return proposals_; }
    const civic::Proposal* proposal(u32 id) const;
    const civic::Proposal* open_proposal() const; // in committee, scheduled or being dug; null if none
    const std::vector<i32>& standing() const { return standing_; }
    i64 pit_tonnes() const { return pit_tonnes_; } // dug out of the First Centre so far
    i32 pit_floor_m() const; // the deepest floor a finished work has reached, or 0

    // A digest of everything that makes up the state: equal digests, equal worlds.
    u64 state_hash() const;

private:
    Seed seed_;
    GameSeconds time_ = 0;
    u64 steps_ = 0;
    std::vector<Region> regions_;
    std::vector<civic::Proposal> proposals_;
    std::vector<i32> standing_; // the teams', by civic::pit_teams()
    i64 pit_tonnes_ = 0;

    void advance_works(GameSeconds end, std::vector<Event>& events);
};

} // namespace ucbid::sim
