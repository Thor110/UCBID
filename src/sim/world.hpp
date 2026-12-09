// sim: the world's state and how it moves forward (DESIGN.md §11).
//
// The people are regions with people who grow towards what their region can carry, with rare
// disasters; since step 10 each region holds its people as cohorts by age (sim/people.hpp), which
// every growth, move and loss keeps, and the dividend is worked out from the world (sim/dividend.hpp). The first real works are here since roadmap step 7: proposals put to the
// committees (civic/proposal.hpp), which move on through assessment, deliberation and decision at their
// own times, and, once approved, the First Centre's pit, dug at the pace approved. Since step 8 the
// First Centre is a site with stocks and flows (sim/site.hpp): the works beside the pit (grid ties, sea
// loops, a recycling centre, compost printers), the legacy grid and its uranium, the heat to the air,
// the sea and the rock, the yard, the camp's waste, and every region's share of the old cities' stock,
// all integrated exactly between one change and the next. Since step 9 the world opens with a choice of
// site (one of the thirteen land stations, logged before anything else), and the First Centre takes its
// first residents: they move in a party at a time while it has homes, water, air, food and power for
// them, and leave when it runs short (sim/tutorial.hpp follows them to the first 50,000), a slice of
// their home region's cohorts. Since step 11 the ring lines run out from it along the OLAP grid's rings
// (olap/grid.hpp), a section at a time from the stations the network reaches, towards the first line
// round the planet. Everything the real simulation must obey, it obeys
// already: every steady flow carries what falls below a whole unit to the next step, so that no total
// depends on how finely the time is stepped.
#pragma once

#include "core/fixed.hpp"
#include "core/jobs.hpp"
#include "core/seed.hpp"
#include "core/time.hpp"
#include "civic/proposal.hpp"
#include "civic/sites.hpp"
#include "civic/trust.hpp"
#include "sim/dividend.hpp"
#include "sim/horizon.hpp"
#include "sim/site.hpp"

#include <array>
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
    Cohorts cohorts;       // its people by age (sim/people.hpp), since step 10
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
    // Where the First Centre starts (step 9, §6.1): one of civic::sites(), chosen in the opening debate,
    // before anything is proposed. Without a choice it is Kymenlaakso, fixed by the first proposal.
    bool choose_site(u8 site);
    u8 site_index() const { return site_index_; }
    bool site_chosen() const { return site_chosen_; }
    // Puts a draft of the First Centre's pit to the committees; its id, or 0 if one is already open (only
    // one at a time) or the draft makes no sense.
    u32 propose(const civic::PitDraft& draft, const civic::PitFacts& facts);
    // Puts another work to the committees (step 8: a grid tie, a sea loop, a recycling centre, a compost
    // printer); its id, or 0 if one of its kind is already open or the First Centre has all it can take.
    u32 propose_work(civic::Work kind);
    bool can_propose(civic::Work kind) const;
    // A section of ring line (step 11), along an arc of the OLAP grid, with the AI's figures for it
    // (gen::track_for). It must start from a station the network reaches: the First Centre's, or the
    // far end of a line in service; and its arc must not already be built or open. Its id, or 0.
    u32 propose_line(const civic::LineFacts& facts);
    bool can_propose_line(u8 arc, u8 from) const;
    u8 home_station() const;                // the First Centre's station
    bool station_reached(u8 station) const; // by the lines in service, or the First Centre's own
    // The arcs' state: 0 none, 1 open (in committee or being built), 2 in service; by olap::arcs().
    std::array<u8, 72> line_state() const;
    // The arcs in service on each ring.
    std::array<i32, 9> ring_progress() const;
    i32 works_count(civic::Work kind) const; // in service
    // Takes back a proposal still in committee or scheduled, or stops one under construction.
    bool withdraw(u32 id);

    const std::vector<civic::Proposal>& proposals() const { return proposals_; }
    const civic::Proposal* proposal(u32 id) const;
    // The open proposal of a kind: in committee, scheduled or being built; null if none.
    const civic::Proposal* open_proposal(civic::Work kind = civic::Work::Pit) const;
    // When the next open proposal moves on by itself, or -1.
    GameSeconds next_stage_time() const;
    const std::vector<i32>& standing() const { return standing_; }
    i64 pit_tonnes() const { return pit_tonnes_; } // dug out of the First Centre so far
    i32 pit_floor_m() const; // the deepest floor a finished work has reached, or 0
    // The terrace levels the pit is dug deep enough for (one for every 100 m of wall dug), and how
    // many more of them can still be proposed.
    i32 terrace_levels() const;

    // The stocks and flows (step 8): the site's stocks, the flows at this moment, and the old cities'
    // stock, region by region and in all, with what has been drawn from it.
    const Site& site() const { return site_; }
    Flows flows() const;
    civic::SiteFigures site_figures() const;
    const std::vector<civic::Tonnes>& legacy() const { return legacy_; }
    i64 legacy_total(civic::Material m) const;
    const civic::Tonnes& legacy_drawn() const { return drawn_; }

    // The long horizon (step 13, sim/horizon.hpp). The horizon is set at the start, before anything is
    // proposed: from a year to two billion years, and after the time already run.
    bool set_horizon(GameSeconds horizon);
    GameSeconds horizon() const { return horizon_; }
    i64 sun_ppm() const { return sun_brightness_ppm(time_); }
    u8 stages_passed() const { return stages_passed_; }
    Ending ending() const { return ending_; }      // None while the game goes on; once ended, it stays so
    GameSeconds ended_at() const { return ended_at_; }
    const std::array<i64, kLosses>& lost() const { return lost_; }
    i64 first_population() const { return first_population_; }
    // The snapshot stone's, since it was laid (the tutorial's end), oldest first.
    const std::vector<Snapshot>& snapshots() const { return snapshots_; }
    // Who lives in a habitat that keeps itself: the First Centre's people, once it has kept its first
    // on its own loops.
    i64 sustained_people() const { return site_.sustained_at >= 0 ? site_.residents : 0; }

    // Trust and the General Meeting (step 14, civic/trust.hpp). Whether dismissal ends the game is chosen
    // at the start, before anything is proposed; by default a new AI takes over.
    bool set_dismissal_ends(bool ends);
    bool dismissal_ends() const { return dismissal_ends_; }
    const civic::Trust& trust() const { return trust_; }
    civic::Mandate mandate() const { return mandate_; }
    const Weights& weights() const { return weights_; } // the dividend's, as the last meeting set them
    u32 meetings_held() const { return meetings_held_; }
    GameSeconds next_meeting() const { return (static_cast<GameSeconds>(meetings_held_) + 1) * civic::kTerm; }
    // The last meetings, oldest first (the last 64; meetings_held() counts them all).
    const std::vector<civic::Meeting>& meetings() const { return meetings_; }
    u32 ai() const { return ai_; } // 1 for the first AI; one more for each that succeeded a dismissed one

    // A digest of everything that makes up the state: equal digests, equal worlds.
    u64 state_hash() const;

private:
    Seed seed_;
    GameSeconds time_ = 0;
    u64 steps_ = 0;
    std::vector<Region> regions_;
    std::vector<civic::Proposal> proposals_;
    std::vector<i32> standing_; // the teams', by civic::teams()
    i64 pit_tonnes_ = 0;
    std::vector<civic::Tonnes> legacy_; // by region: what is left
    civic::Tonnes drawn_{};
    Site site_;
    u8 site_index_ = civic::kDefaultSite;
    bool site_chosen_ = false;
    // since step 13
    GameSeconds horizon_ = kDefaultHorizon;
    u8 stages_passed_ = 0;
    Ending ending_ = Ending::None;
    GameSeconds ended_at_ = -1;
    std::array<i64, kLosses> lost_{};
    i64 first_population_ = 0;
    std::vector<Snapshot> snapshots_;
    i64 generations_ = 0;       // the generations since the stone was laid, each with its snapshot
    bool habitat_empty_ = false; // the First Centre, once it kept its people, stands empty
    // since step 14
    civic::Trust trust_ = civic::starting_trust();
    civic::Mandate mandate_ = civic::Mandate::Standard;
    Weights weights_ = kEqualWeights;
    u32 meetings_held_ = 0;
    std::vector<civic::Meeting> meetings_;
    i32 last_wellbeing_ = 0;
    u32 ai_ = 1;
    bool dismissal_ends_ = false;

    civic::Proposal new_proposal(civic::Work kind) const;
    void file(civic::Proposal p);
    // Moves the works and the flows on to `end`, every proposal's stage at its own second, in order.
    void advance_works(GameSeconds end, std::vector<Event>& events);
    void integrate(GameSeconds from, GameSeconds to, std::vector<Event>& events);
    // Sets the pit's pace to what the power allows, starting its clock again where that changes.
    void repace(GameSeconds now, std::vector<Event>& events);
    i64 pace_power_allows(const civic::Proposal& p) const;
    // The people (step 9): what the site can keep them with, and their moving in and out, and the
    // tutorial's end, at `now`; and when that next needs doing by itself.
    Keeps keeps() const;
    void reckon(GameSeconds now, std::vector<Event>& events);
    i64 grid_w() const;   // what the legacy grid gives, at the site, with its ties
    i64 life_w(i64 people) const; // what that many people take: their homes, water and air
    i32 opened(civic::Work kind) const; // in service, or open
    i64 draw_legacy(civic::Material m, i64 tonnes);
    i64 take(civic::Material m, i64 tonnes); // from the yard, then the legacy stock
    // The horizon's part of a step that ran from `from` to now (step 13): the stages of the end, the
    // stone's snapshots, the ending.
    void reckon_horizon(GameSeconds from, std::vector<Event>& events);
    void snapshot(Moment m);
    // Trust (step 14): moves every committee a proposal goes to; and the General Meeting, if a term has
    // ended since the last.
    void trust_of(const civic::Proposal& p, i32 by);
    void trust_of(std::initializer_list<u8> committees, i32 by);
    void reckon_meeting(std::vector<Event>& events);
};

} // namespace ucbid::sim
