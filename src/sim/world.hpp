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
#include "civic/research.hpp"
#include "civic/sites.hpp"
#include "civic/trust.hpp"
#include "gen/star.hpp"
#include "olap/programme.hpp"
#include "sim/demography.hpp"
#include "sim/dividend.hpp"
#include "sim/food.hpp"
#include "sim/hazards.hpp"
#include "sim/labour.hpp"
#include "sim/motions.hpp"
#include "sim/horizon.hpp"
#include "sim/mining.hpp"
#include "sim/site.hpp"

#include <array>
#include <memory>
#include <optional>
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
    RegionProfile profile; // its coast, climate, ground and development (sim/hazards.hpp)
    i64 sea_permille = 0;  // of what it could carry, given up to the sea so far
    // its demography (sim/demography.hpp): development at the start (the profile's rises from it), and
    // now its fertility (children per woman, thousandths) and life expectancy (tenths of a year)
    i32 development_start = 700;
    i32 tfr_milli = kReplacementTfr;
    i32 life_tenths = 730;
    // its relief cities' people (sim/relief.hpp; the night's N11), apart from its own: on high ground,
    // out of the local disasters' reach
    i64 relief = 0;
    Cohorts relief_cohorts;
    i64 relief_rem = 0;   // what the last step left below a person
    i64 relieved = 0;     // all who have come to them
};

// A mine at work (the night's N10): which deposit it works (-1: the common rock), for what metal, and
// what its last step left below a whole tonne.
struct Mine {
    u32 proposal = 0;
    i32 deposit = -1;
    civic::Material metal = civic::Material::Steel;
    i64 ore_rem = 0, metal_rem = 0;
    bool operator==(const Mine&) const = default;
};

// A disaster that struck: kept, the last 64, for the risk register.
struct Disaster {
    GameSeconds time = 0;
    Hazard hazard = Hazard::Earthquake;
    i32 region = -1; // -1 for the world
    i64 deaths = 0;
    i64 saved = 0;   // by the warnings
    bool operator==(const Disaster&) const = default;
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
    // A random planet (roadmap 15): its numbers and name, then its sites one at a time, at the start,
    // before a site is chosen or anything proposed. Without it the planet is the Earth. Its stages of the
    // end and its star's brightening follow from its numbers (gen/star.hpp).
    bool set_planet(const gen::PlanetParams& params, std::string name);
    bool add_place(const civic::SiteInfo& site, u8 station);
    bool generated_planet() const { return planet_.has_value(); }
    const gen::PlanetParams* planet() const { return planet_ ? &*planet_ : nullptr; }
    const std::string& planet_name() const { return planet_name_; }
    const civic::SiteTable& site_table() const { return *sites_; }
    const civic::SiteInfo& site_info() const; // where the First Centre is
    // The years after the start at which each of the stages of the end comes (sim::end_stages()'s on Earth).
    i64 stage_years(usize stage) const;
    u8 site_index() const { return site_index_; }
    bool site_chosen() const { return site_chosen_; }
    // Puts a draft of the First Centre's pit to the committees; its id, or 0 if one is already open (only
    // one at a time) or the draft makes no sense.
    u32 propose(const civic::PitDraft& draft, const civic::PitFacts& facts);
    // Puts another work to the committees (step 8: a grid tie, a sea loop, a recycling centre, a compost
    // printer); its id, or 0 if one of its kind is already open or the First Centre has all it can take.
    u32 propose_work(civic::Work kind);
    bool can_propose(civic::Work kind) const;
    // A relief city in a region (the night's N11): at most kReliefPerRegion a region, one in committee at
    // a time. Its id, or 0.
    u32 propose_relief(i32 region);
    bool can_propose_relief(i32 region) const;
    i32 relief_cities(i32 region) const;          // in service
    i64 engagement_units(i32 region) const;       // trained by its relief centres
    i64 willing_permille(i32 region) const;       // of those the units reach, who come in a year
    i64 relief_people() const;                    // in every relief city
    // The great work's crews (sim/labour.hpp; the night's N12): by skill, what the works need now (the
    // dig's, the camp's, those being built and those in service), and who there is: the volunteers and
    // the trained. Standing orders say where the trained go.
    struct Labour {
        Skills need{}, have{}, trained{};
        i64 workers = 0; // of working age, the world over
    };
    Labour labour() const;
    Orders orders() const { return orders_; }
    bool set_orders(Orders o);
    // Shareholder motions and emergency powers (sim/motions.hpp; the night's N13): the motions tabled
    // (the last 64), whether an extinction-class threat is known, and a work begun at once under the
    // powers it gives (with a region for a relief city). Its id, or 0.
    const std::vector<Motion>& motions() const { return motions_; }
    bool emergency_open() const;
    u32 propose_emergency(civic::Work kind, i32 region = -1);
    i32 emergency_uses() const { return emergency_uses_; } // since the last meeting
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
    i64 sun_ppm() const { return sun_ppm_at(time_); }
    // The star's brightness at a time, in millionths of its brightness at the start: the Sun's, or the
    // planet's own star's.
    i64 sun_ppm_at(GameSeconds t) const { return planet_ ? gen::brightness_after_ppm(*planet_, t / kYear) : sun_brightness_ppm(t); }
    // The horizons offered at the start: the Earth's presets, or, on a random planet, the times of its
    // own stages of the end (from a million years to the longest horizon). The first is the default.
    std::vector<GameSeconds> horizon_choices() const;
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

    // The far end-game (roadmap 16, olap/programme.hpp). The asteroid programme's aim, chosen before its
    // first pass (the orbit's shape is settled with it: widened as a circle, or stretched towards
    // Jupiter); the orbit its passes have made; the passes, the near misses, and the people gone to the
    // stars in the colony ships.
    bool set_aim(olap::Aim aim);
    olap::Aim aim() const { return aim_; }
    i64 kick_ums() const { return kick_ums_; }
    olap::OrbitNow orbit() const { return olap::orbit_after(kick_ums_, aim_); }
    i64 passes() const { return passes_; }
    i64 near_misses() const { return near_misses_; }
    i64 colonists() const { return colonists_; }
    bool oceans_frozen() const { return frozen_; }
    // The sunlight the planet gets now, of what it got at the start: the star's brightness over the
    // orbit's reach.
    i64 sunlight_ppm() const { return mul_div(sun_ppm(), orbit().flux_ppm, 1'000'000); }
    // A pass as the programme makes them, and its chance of striking, parts per billion.
    static olap::Pass asteroid_pass() { return olap::pass_by(olap::Asteroid{}); }
    i64 impact_ppb() const { return olap::impact_ppb(asteroid_pass(), researched(civic::Effect::PlanetaryDefence)); }
    // The asteroids in service, and the passes a year they make between them.
    i32 asteroids() const { return works_count(civic::Work::Asteroid); }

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

    // The hazards (sim/hazards.hpp): what each has taken, the threats detected and coming, the last
    // disasters, and the sea.
    const std::array<i64, kHazards>& hazard_lost() const { return hazard_lost_; }
    const std::vector<Threat>& threats() const { return threats_; }
    const std::vector<Disaster>& disasters() const { return disasters_; }
    const SeaScenario& sea() const { return sea_; }
    i64 sea_rise_mm() const { return sim::sea_rise_mm(sea_, time_); }

    // Food (sim/food.hpp): how many the sunlit benches feed; whether the rest eat electrosynthetic food.
    i64 sun_fed() const;
    bool electrosynthetic_food() const { return researched(civic::Effect::Electrosynthetic); }
    i64 deep_food_w() const; // a person's, by what has been researched
    // The uranium burned for so much drawn from the old grid and from the First Centre's reactors, in
    // hundredths of a tonne a GW-year times the watts.
    i64 fuel_rate(i64 legacy_w, i64 fission_w) const;


    // Research (civic/research.hpp; the night's N5): the work done on each topic (thousandths of a
    // researcher-year), when it began and when it is (or will be) ready; the topic chosen to be next.
    bool choose_research(u8 topic);            // logged; false if it is done or unknown
    u8 research_pick() const { return research_pick_; }
    u8 research_now() const;                   // what the researchers work on now, or kNone
    i64 researchers() const;
    bool research_open(u8 topic, GameSeconds at) const; // its needs ready by then
    bool research_ready(u8 topic) const { return research_ready_[topic] >= 0 && research_ready_[topic] <= time_; }
    bool researched(civic::Effect e) const;
    const std::array<i64, civic::kTopics>& research_done() const { return research_done_; }
    const std::array<GameSeconds, civic::kTopics>& research_ready_at() const { return research_ready_; }
    bool cable_possible() const { return cable_possible_; }

    // Mines and upkeep (sim/mining.hpp; the night's N7 and N10): the deposits round the site (known
    // once it has a survey), what has been taken from each, the mines at work; the works' upkeep a
    // year, what of it is owed, and their condition (thousandths: what they give, of what they could).
    std::vector<Deposit> deposits() const { return deposits_for(seed_, site_index_, site_info().lat_udeg); }
    bool deposits_known() const { return works_count(civic::Work::Survey) > 0; }
    const std::vector<i64>& mined() const { return mined_; }
    const std::vector<Mine>& mines() const { return mines_; }
    civic::Tonnes upkeep_tpy() const;
    const civic::Tonnes& upkeep_debt() const { return upkeep_debt_; }
    i64 condition_permille() const;
    i64 mines_w() const; // the mines' power, at full work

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
    // a random planet's (roadmap 15)
    std::optional<gen::PlanetParams> planet_;
    std::string planet_name_;
    std::array<i64, 4> planet_stages_{};
    std::shared_ptr<const civic::SiteTable> sites_{std::shared_ptr<const civic::SiteTable>(), &civic::earth_sites()};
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
    // the far end-game (roadmap 16)
    olap::Aim aim_ = olap::Aim::Widen;
    i64 kick_ums_ = 0;
    i64 passes_ = 0;
    i64 near_misses_ = 0;
    i64 colonists_ = 0;
    bool frozen_ = false;
    bool jupiter_warned_ = false;
    // since step 14
    civic::Trust trust_ = civic::starting_trust();
    civic::Mandate mandate_ = civic::Mandate::Standard;
    Weights weights_ = kEqualWeights;
    u32 meetings_held_ = 0;
    std::vector<civic::Meeting> meetings_;
    i32 last_wellbeing_ = 0;
    u32 ai_ = 1;
    bool dismissal_ends_ = false;
    // the night's hazards
    std::array<i64, kHazards> hazard_lost_{};
    std::vector<Threat> threats_;
    std::vector<Disaster> disasters_;
    SeaScenario sea_;
    i64 sea_noted_mm_ = 0;
    // research (the night's N5)
    std::array<i64, civic::kTopics> research_done_{};
    std::array<GameSeconds, civic::kTopics> research_started_{};
    std::array<GameSeconds, civic::kTopics> research_ready_{};
    u8 research_pick_ = civic::kNone;
    bool cable_possible_ = false;
    // mines and upkeep (the night's N7 and N10)
    std::vector<i64> mined_;   // ore taken, by deposit
    std::vector<Mine> mines_;
    // the trained (the night's N12), and where they go
    Skills trained_{}; // in millionths of a person
    Orders orders_ = Orders::Shortest;
    // shareholder motions and emergency powers (the night's N13)
    std::vector<Motion> motions_;
    i32 emergency_uses_ = 0;
    civic::Tonnes upkeep_debt_{};
    civic::Tonnes upkeep_carry_{};
    bool upkeep_warned_ = false;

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
    i64 grid_w() const;   // what the legacy grid gives, at the site, with its ties, and the First Centre's own
    i64 life_w(i64 people) const; // what that many people take: their homes, water, air and food
    i64 base_w_per_person() const; // their homes, water and air alone
    i32 opened(civic::Work kind) const; // in service, or open
    i64 draw_legacy(civic::Material m, i64 tonnes);
    i64 take(civic::Material m, i64 tonnes); // from the yard, then the legacy stock
    // The horizon's part of a step that ran from `from` to now (step 13): the stages of the end, the
    // stone's snapshots, the ending.
    void reckon_horizon(GameSeconds from, std::vector<Event>& events);
    void reckon_programme(GameSeconds from, std::vector<Event>& events);
    bool stage_due(u8 stage) const;
    void end_with(Ending e, std::string text, std::vector<Event>& events);
    void snapshot(Moment m);
    // Trust (step 14): moves every committee a proposal goes to; and the General Meeting, if a term has
    // ended since the last.
    void trust_of(const civic::Proposal& p, i32 by);
    void trust_of(std::initializer_list<u8> committees, i32 by);
    void reckon_meeting(std::vector<Event>& events);
    // The global hazards over a step from `from` to now: threats detected, and those that strike.
    void reckon_threats(GameSeconds from, std::vector<Event>& events);
    void strike(const Threat& t, std::vector<Event>& events);
    void note_disaster(const Disaster& d);
    void reckon_sea(std::vector<Event>& events);
    void reckon_research(GameSeconds from, std::vector<Event>& events);
    void open_mine(u32 proposal, GameSeconds now, std::vector<Event>& events);
    i32 next_deposit(civic::Material metal) const; // the best unworked deposit of a metal, or -1
    // The mines' and the upkeep's part of integrating from `from` to `to`, at `share` (thousandths) of
    // the mines' power.
    void work_mines(GameSeconds from, GameSeconds to, i64 share, std::vector<Event>& events);
    // The relief cities' part of a step (the night's N11): the units invite, and people come.
    void reckon_relief(GameSeconds from, GameSeconds to, std::vector<Event>& events);
    // The training centres' part of a step.
    void reckon_training(GameSeconds dt);
    // At a meeting: the open motion judged (and the emergency powers' cost), and a new one tabled.
    void judge_motions(std::vector<Event>& events);
    void table_motion(u32 term, i32 mood, std::vector<Event>& events);
    bool honoured(const Motion& m) const;
    // The crews a work would find spare, were it to begin now (all but its own).
    Skills spare_for(u32 id) const;
    void keep_up(GameSeconds from, GameSeconds to, std::vector<Event>& events);
    u8 research_at(GameSeconds t) const; // the topic to work on at t, or kNone
};

} // namespace ucbid::sim
