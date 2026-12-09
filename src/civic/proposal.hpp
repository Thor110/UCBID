// civic: proposals, the teams' assessments, the committees' decisions (DESIGN.md §7, §8; roadmap steps 7 to 9).
//
// Nothing is built unless the committees approve it (§7). The AI drafts a plan, freely; put to the
// committees it becomes a proposal, and goes to every committee it affects. Each committee is made of
// teams (§8.2), each with its own doctrine, its own reading of how well the rock is known, and its own
// standing; each team assesses the proposal (its estimate of the work, the risk and the benefit, a
// recommendation, and often a counter-proposal), and each committee decides by its teams' standing.
// Then the proposal is approved, approved with conditions (the counter-proposals that carried the
// day, applied to the work), deferred or rejected.
//
// The first proposal is the First Centre's pit (§6.2); since roadmap step 8, the works that keep it
// going (civic/works.hpp) are proposals too. They go to three committees of two teams:
//
//   - Excavation & Geology: Deep Bore (depth is shelter) and Shallow First (cost and heat rise with
//     depth: dig a first stage, and go deeper when the walls have stood);
//   - Energy & Heat: Old Fleet (run the old plants while their fuel lasts) and Deep Sink (every watt
//     becomes heat: build where the heat can go before what makes it), who read the site's power and
//     heat as the AI shows them;
//   - Materials & Recycling: Every Tonne Used (dig no faster than the spoil can be used) and Legacy
//     Stock First (build first from the old cities' stock; the spoil can wait in the yard).
//
// Since step 9 (the tutorial) four more committees sit, each of two teams:
//
//   - Transport: Trunk Lines First (every bore the start of a line round the planet) and Local Links
//     First (join the districts close at hand before the far ones);
//   - Habitat: Light & Space (the terraces face the open centre: keep the light well open, the terraces
//     before any roof and no more than half the mouth roofed) and Density (homes under cover and close
//     together: roof it over, and build more);
//   - Water & Atmosphere: Aquifer Guard (no boring until the aquifer is surveyed: it asks for a survey
//     first, and a work so approved waits, ready, until one is in service) and Closed Loop (every litre
//     and every breath goes round again: the loops first, then the people);
//   - Ecology: Rewild (the surface returns: place the spoil to mend the land, before digging deeper)
//     and Work First (the great work first: the surface can wait for it).
//
// Since step 14 the full set of §8.1 sits, the last five of two teams each:
//
//   - Food: Deep Farms (grow it below, under lights, beside the people) and Seed Vault (a year's food in
//     hand, and the seed of everything, before the mouths to feed);
//   - Research: Prove It First (know before you build: the survey, then the work) and Build to Learn
//     (the works teach more than the boreholes);
//   - Health & Care: Daylight (every home within reach of the sky) and Care Close (a clinic on every
//     terrace, and no one far from care);
//   - Resilience: Two of Everything (a second feed, a second loop, a second way out) and Watch the Sky
//     (the threat watch first: what comes from above comes without warning);
//   - Culture & Learning: Open Record (every plan explained, so that every vote on it can count) and
//     Archive (the record of humanity, kept below with the people).
//
// Every assessment reads the site as it is: its place among the thirteen land stations
// (civic/sites.hpp), its cooling, its water and its way to the sea.
//
// All of it is whole-number arithmetic from the proposal's figures, the world's seed and the teams'
// standing: the same on every system, so it replays from the decision log.
#pragma once

#include "civic/works.hpp"
#include "core/seed.hpp"
#include "core/time.hpp"

#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace ucbid::civic {

enum class Recommendation : u8 { Approve, Amend, Defer, Reject };
const char* recommendation_name(Recommendation r); // "approve"

// What the AI drafts (§6.2, §12.2): the pit, by its size and slope, and how fast to dig it.
struct PitDraft {
    i32 radius_m = 5000;
    i32 depth_m = 500;
    i32 overall_deg = 45;
    i64 pace_tpy = 5'000'000'000; // tonnes a year
    bool operator==(const PitDraft&) const = default;
};

// The AI's own figures for a draft, worked out from the site's geological column when it is drafted
// (gen::pit_facts). They go into the decision log with the proposal, so a replay needs no anchor.
struct PitFacts {
    i64 tonnes = 0;    // the drafted pit, dug to its floor
    i64 volume_m3 = 0;
    i64 loose_m3 = 0;  // its spoil, broken
    i64 useful_t = 0;  // of which topsoil, aggregate, cement rock and road base
    i64 placed_t = 0;  // and fill and waste, to be placed
    // the spoil by use: topsoil, aggregate, cement rock, road base, fill, waste (gen::SpoilUse's order)
    std::array<i64, 6> uses_t{};
    // The tonnes dug to 100 m, 200 m and so on, down to 1,000 m or the drafted floor if deeper, with the
    // drafted wall: what any depth a team proposes instead would come to.
    std::vector<i64> tonnes_by_100m;
    i32 strength_mpa = 0; // the weakest rock the walls are cut in, beneath the soil
    i32 soil_m = 0;
    i32 buildable_m = 0;
    u8 knowledge = 2; // how well the walls' rock is known: 0 measured, 1 inferred, 2 generated (§10.3)
    bool operator==(const PitFacts&) const = default;
};

// The tonnes dug to a depth, from the facts' table.
i64 tonnes_to_depth(const PitFacts& facts, i32 depth_m);

// A draft and its facts as the decision log keeps them: "radius=5000 depth=500 ...", and back.
std::string pit_to_text(const PitDraft& draft, const PitFacts& facts);
bool pit_from_text(std::string_view text, PitDraft& draft, PitFacts& facts);

// The committees and teams so far (§8.1, §8.2).
struct TeamInfo {
    u8 committee;           // index into starting_committees()
    std::string_view id;    // "deep_bore"
    std::string_view name;  // "Deep Bore"
    std::string_view doctrine;
};
constexpr u8 kExcavation = 0, kTransport = 1, kHabitat = 2, kEnergy = 3, kWater = 4, kFood = 5, kMaterials = 6,
             kResearch = 7, kHealth = 8, kEcology = 9, kResilience = 10, kCulture = 11; // in starting_committees()
constexpr usize kCommittees = 12;
// The teams, by their index in teams().
enum TeamId : u8 {
    kDeepBore, kShallowFirst, kEveryTonne, kLegacyFirst, kOldFleet, kDeepSink, // steps 7 and 8
    kAquiferGuard, kClosedLoop, kLightSpace, kDensity, kRewild, kWorkFirst, kTrunkLines, kLocalLinks, // step 9
    kDeepFarms, kSeedVault, kProveIt, kBuildToLearn, kDaylight, kCareClose, kTwoOfEverything, kWatchTheSky,
    kOpenRecord, kArchive, // step 14
    kTeamCount
};
std::span<const TeamInfo> teams();
// The committees a work goes to, in starting_committees() order.
std::vector<u8> committees_for(Work w);
// The teams' standing within their committees at the start: 40 to 60, from the world's seed (§8.2).
std::vector<i32> starting_standing(Seed world);

struct Assessment {
    u8 team = 0; // index into teams()
    Recommendation recommendation = Recommendation::Approve;
    i64 tonnes = 0, tonnes_lo = 0, tonnes_hi = 0; // the team's estimate of the work (the pit's tonnes, or
                                                  // a work's bill of materials), and its range
    i32 years10 = 0;  // its estimate of the time to dig or build, in tenths of a year
    i32 risk = 0;     // 0 to 100: how likely, as the team sees it, the work fails badly somewhere
    i32 benefit = 0;  // 0 to 100
    std::optional<PitDraft> counter; // its own version of the plan
    Work first = Work::Count;        // a work that must be in service before this one begins (step 9)
    std::vector<std::string> reasons;
};

struct Verdict {
    u8 committee = 0;
    Recommendation recommendation = Recommendation::Approve;
    u8 team = 0; // the team whose view carried it
};

enum class Stage : u8 { Assessment, Deliberation, Scheduled, Construction, InService, Deferred, Rejected, Withdrawn };
const char* stage_name(Stage s); // "in assessment"
bool stage_open(Stage s);        // still in committee, or approved and not yet in service

struct Proposal {
    u32 id = 0;
    Work kind = Work::Pit;
    PitDraft draft; // the pit's (kind Pit only)
    PitFacts facts;
    SiteFigures site; // the site as the AI showed it to the teams
    WorkAtSite at;    // a work other than the pit, as it would be built at the site: its bill and time
    LineFacts line;   // a ring line's (kind RingLine only, step 11)
    i32 region = -1;  // a relief city's region (kind ReliefCity only, the night's N11)
    bool emergency = false; // begun under emergency powers, without the committees (the night's N13)
    i32 from_depth_m = 0; // the pit's floor when it was put: a deepening starts there
    Stage stage = Stage::Assessment;
    // when it was put, and when each next stage is (or was) reached
    GameSeconds proposed = 0, assessed = 0, decided = 0, starts = 0, finished = -1;
    GameSeconds promised = -1; // when the work was promised to be done, set as it begins (step 14)
    std::vector<Assessment> assessments; // once assessed
    std::vector<Verdict> verdicts;       // once decided
    Recommendation outcome = Recommendation::Approve;
    PitDraft work;                       // as approved: the draft with the conditions applied
    std::vector<std::string> conditions;
    // A condition that it waits for another work (§8.3: "no boring under the aquifer before the survey is
    // done"): approved, it begins only once one of that kind is in service; until then `starts` is -1.
    Work waits_for = Work::Count;
    i64 target_tonnes = 0;               // the pit dug to the work's floor, from the surface
    // The pit's digging, worked out from its last change of pace (the first blast, or when the power
    // it can draw changed): pit tonnes then, and the pace since. A pace of 0: stopped, for want of power.
    GameSeconds pace_from = 0;
    i64 pace_tonnes = 0;
    i64 pace_now = 0;

    // When it next moves on by itself, or -1.
    GameSeconds next_time() const;
};

// The timings (§8.3: deliberation takes game time, longer for bigger works): the assessment takes two
// weeks, and a day more for every 10 billion tonnes of a pit, or 100,000 tonnes of a work's bill.
constexpr GameSeconds kDeliberation = 7 * kDay;
constexpr GameSeconds kMobilisation = 90 * kDay; // from approval to the first blast
GameSeconds assessment_time(const Proposal& p);
// Digging at a pace (tonnes a year): the whole seconds to dig some tonnes (rounded up), and the tonnes
// dug in some seconds (rounded down). Worked from the first blast, so stepping never changes them.
GameSeconds dig_time(i64 tonnes, i64 pace);
i64 dug_in(GameSeconds t, i64 pace);

// The teams' assessments. `world` seeds each team's reading of the figures.
std::vector<Assessment> assess(const Proposal& p, Seed world);
// The committees' decisions, by the teams' standing: fills verdicts, outcome, work, conditions and the
// target, and moves the proposal on (to Scheduled, Deferred or Rejected).
void decide(Proposal& p, const std::vector<i32>& standing);
// The team's estimate is set against the truth: the pit's tonnes, or the work's bill.
i64 actual_tonnes(const Proposal& p);
// When the work is done: the team in each committee whose estimate came closest gains standing, the
// other loses it (§8.2). Returns, for each committee, the team that gained.
std::vector<u8> settle_standing(const Proposal& p, std::vector<i32>& standing);

} // namespace ucbid::civic
