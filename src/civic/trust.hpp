// civic: trust, the mandate and the General Meeting (DESIGN.md §3, §7, §8.3; roadmap step 14).
//
// Each committee, and the General Meeting, keeps a running trust in the AI, from 0 to 100, starting at
// 50 (§7). It is earned by delivered work and lost by overruns, broken promises and failures of care:
//
//   - a work in service, on time: 3 with each committee it went to; late, a point less for every tenth
//     of its promised time it overran, down to 10 lost (only the pit can be late, when the power holds
//     its digging back: the other works take the time they were promised);
//   - a proposal withdrawn: 1 with each of its committees while they are still at it, 3 once it is
//     approved and waiting, and 6 once it is being built (a broken promise);
//   - a proposal deferred costs 1, rejected 2, with each committee that deferred or rejected it;
//   - people leaving the First Centre for want of what keeps them: 4 with Habitat, Health & Care, and
//     the committee whose want it was (water and air, food, power);
//   - the First Centre keeping its first people on its own loops, and the first line round the planet:
//     5 with every committee; a stage of the end that takes people at the surface: 5 with Resilience.
//
// Higher trust buys faster approval (§8.3): the committees deliberate for 7 days at a trust of 50, half
// that at 100 and half as long again at none, by the mean trust of the committees a proposal goes to;
// twice as long under a narrow mandate, and not at all for small works (every work but the pit, the
// roof and the lines, with a bill under a million tonnes) under a wide one.
//
// The General Meeting (§3) sits every five years, a term: once a step at most, however long the step.
// The shareholders review the AI's work, aggregated by cohort as the Open Source World Order sets it out:
//
//   - its trust moves halfway towards the committees' (their record), and by twice the change in the
//     planet's dividend since the last meeting;
//   - those who take part are the shareholders of 20 and over, more of them the further the trust is
//     from even (30% at 50, 60% at 0 or 100, give or take 5 from the seed);
//   - a vote counts only if it is understood: the share that passes the questionnaire is 40%, a fifth of
//     Culture & Learning's trust and a quarter of the planet's learning, at most 95%;
//   - the valid votes for the AI's mandate follow the meeting's trust, give or take 5;
//   - 65% for, and the mandate is widened a step; under 40%, narrowed; under 20%, narrowed to the
//     narrowest, and if it already was, the AI is dismissed. A dismissed AI is succeeded by a new one,
//     which inherits the log and a trust of zero everywhere, under a narrow mandate; or, if the player
//     chose so at the start, the game ends;
//   - it sets the next term's priorities, the dividend's weights (§11.7): three for the two measures the
//     planet does worst on, two for the next two, one for the rest.
//
// All of it whole numbers, from the world and its seed: it replays from the decision log.
#pragma once

#include "civic/proposal.hpp"
#include "core/seed.hpp"
#include "core/time.hpp"

#include <array>

namespace ucbid::civic {

constexpr i32 kTrustStart = 50;
constexpr i32 kTrustMost = 100;
constexpr usize kMeasureCount = 11; // the dividend's measures (sim/dividend.hpp)
constexpr GameSeconds kTerm = 5 * kYear;
constexpr i64 kSmallWorkTonnes = 1'000'000;

enum class Mandate : u8 { Narrow, Standard, Wide };
const char* mandate_name(Mandate m); // "narrow"

struct Trust {
    std::array<i32, kCommittees> committee{};
    i32 meeting = kTrustStart;
    i32 mean() const; // the committees'
    // moves a committee's trust by `by`, within 0 and 100
    void add(u8 committee, i32 by);
    bool operator==(const Trust&) const = default;
};
Trust starting_trust();
Trust no_trust(); // a new AI's

// The figures for trust (see above).
constexpr i32 kTrustDelivered = 3;
constexpr i32 kTrustLateMost = 10;
constexpr i32 kTrustWithdrawnInCommittee = 1;
constexpr i32 kTrustWithdrawnApproved = 3;
constexpr i32 kTrustBrokenPromise = 6;
constexpr i32 kTrustDeferred = 1;
constexpr i32 kTrustRejected = 2;
constexpr i32 kTrustPeopleLeft = 4;
constexpr i32 kTrustMilestone = 5;
constexpr i32 kTrustStageLosses = 5;

// What a work in service earns with each of its committees: 3 on time, less when late.
i32 delivered_trust(GameSeconds started, GameSeconds promised, GameSeconds finished);

bool small_work(const Proposal& p);
// How long the committees deliberate on a proposal, by their trust and the mandate.
GameSeconds deliberation_time(const Proposal& p, const Trust& trust, Mandate mandate);

// What the General Meeting reads.
struct MeetingFigures {
    GameSeconds time = 0;
    u32 number = 0;               // the term it closes
    i64 shareholders = 0;         // everyone alive
    i64 adults = 0;               // of 20 and over
    i32 wellbeing = 0;            // the planet's dividend, by the weights of the term that ends
    i32 last_wellbeing = 0;       // at the last meeting
    bool first = true;            // no meeting before it
    std::array<i32, kMeasureCount> measures{}; // the planet's dividend, measure by measure
};

// A General Meeting, as the record keeps it.
struct Meeting {
    GameSeconds time = 0;
    u32 number = 0;
    u32 ai = 1;                   // which AI it reviewed
    i32 record = 0;               // the committees' mean trust
    i32 wellbeing = 0, change = 0;
    i32 trust_before = 0, trust = 0;
    i32 turnout_pct = 0, understood_pct = 0, support_pct = 0;
    i64 shareholders = 0, voters = 0, valid = 0, in_favour = 0;
    Mandate before = Mandate::Standard, after = Mandate::Standard;
    bool dismissed = false;
    std::array<i32, kMeasureCount> weights{}; // the next term's
    bool operator==(const Meeting&) const = default;
};

// Holds a meeting: moves the meeting's trust and the mandate, and returns the record. `seed` is the
// world's.
Meeting hold_meeting(const MeetingFigures& f, Trust& trust, Mandate& mandate, Seed seed);

} // namespace ucbid::civic
