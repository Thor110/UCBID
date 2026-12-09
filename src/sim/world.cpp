#include "sim/world.hpp"

#include "sim/dividend.hpp"

#include "core/random.hpp"

#include <algorithm>

namespace ucbid::sim {

namespace {
// The stand-in's disaster rate: one in 200,000 per region per year.
constexpr i64 kDisasterYears = 200000;
} // namespace

const char* event_kind_name(EventKind k) {
    switch (k) {
    case EventKind::Notice: return "notice";
    case EventKind::Warning: return "warning";
    case EventKind::Critical: return "critical";
    }
    return "?";
}

World World::create(Seed seed, i32 region_count) {
    World w;
    w.seed_ = seed;
    w.regions_.resize(static_cast<usize>(region_count));
    for (i32 r = 0; r < region_count; ++r) {
        Rng rng(seed.child("region").child(static_cast<u64>(r)));
        Region& g = w.regions_[static_cast<usize>(r)];
        g.population = rng.between(1000000, 100000000);
        g.capacity = Fixed::ratio(rng.between(120, 300), 100).scale(g.population);
        g.growth_per_year = Fixed::ratio(rng.between(5, 30), 1000); // 0.5% to 3% of the gap a year
        g.cohorts = Cohorts::start(g.population, 0, seed.child("cohorts").child(static_cast<u64>(r)));
    }
    w.standing_ = civic::starting_standing(seed);
    w.first_population_ = w.total_population();
    // the old cities' stock (§11.3): a person's share of each material, region by region, more or less
    w.legacy_.resize(static_cast<usize>(region_count));
    for (i32 r = 0; r < region_count; ++r) {
        Rng rng(seed.child("legacy").child(static_cast<u64>(r)));
        const i64 people = w.regions_[static_cast<usize>(r)].population;
        for (usize m = 0; m < civic::kMaterialCount; ++m) {
            const i64 g = civic::material_info(static_cast<civic::Material>(m)).legacy_g_per_person;
            const i64 share = rng.between(80, 120); // per cent
            w.legacy_[static_cast<usize>(r)][m] = mul_div(people, g * share, 100'000'000);
        }
    }
    return w;
}

i64 World::total_population() const {
    i64 total = 0;
    for (const Region& r : regions_) total += r.population;
    return total;
}

void World::step(GameSeconds dt, std::vector<Event>& events, JobSystem* jobs) {
    if (dt <= 0 || ending_ != Ending::None) return;
    dt = std::min(dt, horizon_ - time_); // the game ends at the horizon, not past it
    if (dt <= 0) return;
    const Fixed years = Fixed::ratio(dt, kYear);
    const Seed step_seed = seed_.child("step").child(steps_);
    std::vector<std::vector<Event>> found(regions_.size());
    std::vector<i64> disaster_lost(regions_.size(), 0);

    auto one = [&](usize i) {
        Region& g = regions_[i];
        // close the gap to capacity: a fraction growth * years of it, never more than all of it
        const Fixed f = min(g.growth_per_year * years, Fixed::one());
        const i64 was = g.population;
        g.population += f.scale(g.capacity - g.population);
        g.cohorts.advance(time_, time_ + dt, was, g.population);

        // a disaster, with probability years / kDisasterYears (at most certain)
        Rng rng(step_seed.child(static_cast<u64>(i)));
        const Fixed p = min(years / Fixed::from_int(kDisasterYears), Fixed::one());
        if (rng.chance(p)) {
            const Fixed lost = Fixed::ratio(rng.between(5, 40), 100);
            const i64 people = lost.scale(g.population);
            g.cohorts.take(people, g.population); // of every age
            g.population -= people;
            disaster_lost[i] = people;
            Event e;
            e.time = time_ + dt;
            e.kind = lost >= Fixed::ratio(25, 100) ? EventKind::Critical : EventKind::Warning;
            e.region = static_cast<i32>(i);
            e.text = "disaster in region " + std::to_string(i) + ": " + group_thousands(people) + " lost";
            found[i].push_back(std::move(e));
        }
    };
    if (jobs) jobs->parallel_for(regions_.size(), one);
    else
        for (usize i = 0; i < regions_.size(); ++i) one(i);

    for (auto& list : found)
        for (auto& e : list) events.push_back(std::move(e));
    for (i64 n : disaster_lost) lost_[static_cast<usize>(Loss::Disasters)] += n;
    site_.cohorts.advance(time_, time_ + dt, site_.residents, site_.residents);
    advance_works(time_ + dt, events);
    const GameSeconds from = time_;
    time_ += dt;
    ++steps_;
    reckon_horizon(from, events);
    if (ending_ == Ending::None) reckon_meeting(events);
}

bool World::set_dismissal_ends(bool ends) {
    if (!proposals_.empty() || ending_ != Ending::None) return false;
    dismissal_ends_ = ends;
    return true;
}

void World::trust_of(const civic::Proposal& p, i32 by) {
    for (u8 c : civic::committees_for(p.kind)) trust_.add(c, by);
}

void World::trust_of(std::initializer_list<u8> committees, i32 by) {
    for (u8 c : committees) trust_.add(c, by);
}

void World::reckon_meeting(std::vector<Event>& events) {
    const auto terms = static_cast<u32>(time_ / civic::kTerm);
    if (terms <= meetings_held_) return;
    meetings_held_ = terms; // one meeting a step at most, the last term's
    civic::MeetingFigures f;
    f.time = time_;
    f.number = terms;
    f.shareholders = total_population() + site_.residents;
    auto adults = [&](const Cohorts& c, i64 total) {
        const auto alive = c.alive(total, time_);
        i64 n = 0;
        for (usize k = 4; k < alive.size(); ++k) n += alive[k]; // 20 and over
        return n;
    };
    for (const Region& g : regions_) f.adults += adults(g.cohorts, g.population);
    f.adults += adults(site_.cohorts, site_.residents);
    const Dividend planet = planet_dividend(*this);
    f.wellbeing = planet.total(weights_);
    f.last_wellbeing = last_wellbeing_;
    f.first = meetings_.empty();
    for (usize m = 0; m < kMeasures; ++m) f.measures[m] = planet.score[m];
    civic::Meeting m = civic::hold_meeting(f, trust_, mandate_, seed_);
    m.ai = ai_;
    for (usize k = 0; k < kMeasures; ++k) weights_[k] = m.weights[k];
    last_wellbeing_ = planet.total(weights_);
    std::string text = "The General Meeting, term " + group_thousands(terms) + ": " + std::to_string(m.support_pct) +
                       "% of the valid votes for the AI; ";
    EventKind kind = EventKind::Notice;
    if (m.dismissed) {
        kind = EventKind::Critical;
        if (dismissal_ends_) {
            text += "the AI is dismissed, and, as chosen at the start, the game ends";
            ending_ = Ending::Dismissed;
            ended_at_ = time_;
        } else {
            ++ai_;
            trust_ = civic::no_trust();
            mandate_ = civic::Mandate::Narrow;
            m.after = mandate_;
            text += "the AI is dismissed; AI " + std::to_string(ai_) + " takes over the log, trusted by no one";
        }
    } else if (m.after < m.before) {
        kind = EventKind::Warning;
        text += std::string("the mandate is narrowed to ") + civic::mandate_name(m.after);
    } else if (m.after > m.before) {
        text += std::string("the mandate is widened to ") + civic::mandate_name(m.after);
    } else {
        text += std::string("the mandate stays ") + civic::mandate_name(m.after);
    }
    events.push_back({time_, kind, -1, std::move(text)});
    meetings_.push_back(m);
    if (meetings_.size() > 64) meetings_.erase(meetings_.begin());
    if (ending_ == Ending::Dismissed && site_.sustained_at >= 0) snapshot(Moment::Ending);
}

bool World::set_horizon(GameSeconds horizon) {
    if (!proposals_.empty() || ending_ != Ending::None) return false;
    if (horizon < kYear || horizon > kLongestHorizon || horizon <= time_) return false;
    horizon_ = horizon;
    return true;
}

void World::snapshot(Moment m) {
    Snapshot s;
    s.time = time_;
    s.moment = m;
    s.stage = stages_passed_;
    s.ground = stages_passed_ == 0 ? Ground::Green : stages_passed_ == 1 ? Ground::Failing : stages_passed_ == 2 ? Ground::Dead : Ground::Dry;
    s.brightness_ppm = sun_ppm();
    s.residents = site_.residents;
    s.population = total_population() + site_.residents;
    s.wellbeing = site_.residents > 0 ? centre_dividend(*this).total(weights_) : 0;
    s.trust = trust_.meeting;
    s.crowd = crowd_for(s.residents, s.wellbeing, s.population, s.trust);
    snapshots_.push_back(s);
    thin_snapshots(snapshots_);
}

void World::reckon_horizon(GameSeconds from, std::vector<Event>& events) {
    // the stone, laid when the First Centre first keeps its people on its own loops
    const bool stone = site_.sustained_at >= 0;
    if (stone && snapshots_.empty()) snapshot(Moment::Founding);
    // the stages of the end (§5.1), each at its time: what the surface can carry falls, and those it can
    // no longer carry are lost
    while (stages_passed_ < end_stages().size() && time_ >= end_stages()[stages_passed_].years * kYear) {
        const EndStage& st = end_stages()[stages_passed_];
        i64 gone = 0;
        for (Region& g : regions_) {
            g.capacity = g.capacity * st.surface_left_pct / 100;
            if (g.population > g.capacity) {
                const i64 n = g.population - g.capacity;
                g.cohorts.take(n, g.population);
                g.population -= n;
                gone += n;
            }
        }
        lost_[static_cast<usize>(Loss::Stages)] += gone;
        if (gone > 0) trust_.add(civic::kResilience, -civic::kTrustStageLosses);
        ++stages_passed_;
        events.push_back({time_, EventKind::Critical, -1,
                          std::string(st.title) + ": " + st.text + (gone > 0 ? "; " + group_thousands(gone) + " lost at the surface" : "")});
        if (stone) snapshot(Moment::Stage);
    }
    if (stone) {
        if (site_.round_at > from && site_.round_at <= time_) snapshot(Moment::Round);
        // a generation's snapshot: one a step at most, however long the step
        const i64 gens = (time_ - site_.sustained_at) / kGeneration;
        if (gens > generations_) {
            generations_ = gens;
            snapshot(Moment::Generation);
        }
        // the First Centre standing empty
        if (site_.residents == 0 && !habitat_empty_) {
            habitat_empty_ = true;
            events.push_back({time_, EventKind::Critical, -1,
                              "The First Centre stands empty: no habitat keeps anyone now. Unless one does by the horizon, "
                              "humanity has nowhere to wait"});
            snapshot(Moment::Lost);
        } else if (site_.residents > 0) {
            habitat_empty_ = false;
        }
    }
    // the ending
    const i64 alive = total_population() + site_.residents;
    if (alive <= 0) {
        ending_ = Ending::Lost;
    } else if (time_ >= horizon_) {
        lost_[static_cast<usize>(Loss::Stayed)] += total_population();
        ending_ = sustained_people() > 0 ? Ending::LongWait : Ending::Lost;
    }
    if (ending_ != Ending::None) {
        ended_at_ = time_;
        std::string text = alive <= 0 ? "Humanity has died out. The game is lost"
                           : ending_ == Ending::LongWait
                               ? "The horizon: " + group_thousands(sustained_people()) +
                                     " people wait out the end underground, in habitats that keep themselves. The Long Wait"
                               : "The horizon: no habitat keeps anyone, and the " + group_thousands(total_population()) +
                                     " people at the surface have nowhere to go. The game is lost";
        events.push_back({time_, EventKind::Critical, -1, std::move(text)});
        if (stone) snapshot(Moment::Ending);
    }
}

bool World::choose_site(u8 site) {
    if (site >= civic::sites().size() || site_chosen_ || !proposals_.empty() || ending_ != Ending::None) return false;
    site_index_ = site;
    site_chosen_ = true;
    return true;
}

bool World::transfer(i32 from, i32 to, i64 people) {
    const auto n = static_cast<i32>(regions_.size());
    if (from < 0 || to < 0 || from >= n || to >= n || from == to || people < 0 || ending_ != Ending::None) return false;
    Region& a = regions_[static_cast<usize>(from)];
    if (people > a.population) return false;
    Region& b = regions_[static_cast<usize>(to)];
    b.cohorts.add(a.cohorts.take(people, a.population)); // of every age
    a.population -= people;
    b.population += people;
    return true;
}

namespace {

using civic::Material;
using civic::Stage;
using civic::Work;

bool pit_in_construction(const civic::Proposal& p) { return p.kind == Work::Pit && p.stage == Stage::Construction; }

std::string tonnes_text(i64 t) {
    if (t >= 1'000'000'000) return std::to_string(t / 1'000'000'000) + "." + std::to_string(t % 1'000'000'000 / 100'000'000) + " billion t";
    if (t >= 1'000'000) return std::to_string(t / 1'000'000) + "." + std::to_string(t % 1'000'000 / 100'000) + " million t";
    return group_thousands(t) + " t";
}

} // namespace

civic::SiteFigures World::site_figures() const {
    const Flows f = flows();
    civic::SiteFigures s;
    s.supply_w = f.supply_w;
    s.demand_w = f.demand_w;
    s.rejection_w = f.air_w + f.sea_w;
    s.heat_w = f.heat_w;
    s.rock_mk = civic::rock_warming_mk(site_.rock_heat_gj);
    s.uranium_t = legacy_total(Material::Uranium);
    s.yard_aggregate_t = site_.yard[civic::index(Material::Aggregate)];
    s.pit_open = site_.pit_radius_m > 0;
    s.site = site_index_;
    s.surveyed = works_count(Work::Survey) > 0;
    s.unplaced_t = site_.yard[civic::index(Material::Fill)] + site_.yard[civic::index(Material::Waste)];
    s.placings = opened(Work::Placing);
    s.terraces = works_count(Work::Terraces);
    s.terraces_open = terrace_levels() - opened(Work::Terraces);
    s.roofs = works_count(Work::Roof);
    s.life = opened(Work::Waterworks) + opened(Work::AirPlant);
    s.residents = site_.residents;
    return s;
}

civic::Proposal World::new_proposal(Work kind) const {
    civic::Proposal p;
    p.id = static_cast<u32>(proposals_.size() + 1);
    p.kind = kind;
    p.site = site_figures();
    p.proposed = time_;
    if (kind != Work::Pit) p.at = civic::work_at(kind, civic::site_info(site_index_));
    return p;
}

void World::file(civic::Proposal p) {
    p.assessed = time_ + civic::assessment_time(p);
    p.decided = p.assessed + civic::deliberation_time(p, trust_, mandate_);
    p.starts = p.decided + civic::kMobilisation; // (set again at the decision)
    proposals_.push_back(std::move(p));
}

u32 World::propose(const civic::PitDraft& d, const civic::PitFacts& f) {
    if (open_proposal(Work::Pit) || ending_ != Ending::None) return 0; // the game over, nothing more is put
    if (d.radius_m < 500 || d.radius_m > 20000 || d.depth_m < 50 || d.depth_m > 5000 || d.overall_deg < 20 ||
        d.overall_deg > 70 || d.pace_tpy <= 0 || f.tonnes <= 0 || f.tonnes_by_100m.empty())
        return 0;
    const i32 floor = pit_floor_m();
    if (d.depth_m <= floor) return 0; // a deepening must go deeper
    civic::Proposal p = new_proposal(Work::Pit);
    p.from_depth_m = floor;
    p.draft = d;
    p.facts = f;
    // the survey (step 9) turns what was only generated into what is inferred (§10.3)
    if (p.site.surveyed) p.facts.knowledge = std::min<u8>(p.facts.knowledge, 1);
    site_chosen_ = true;
    p.work = d;
    file(std::move(p));
    return proposals_.back().id;
}

i32 World::works_count(Work kind) const {
    i32 n = 0;
    for (const civic::Proposal& p : proposals_)
        if (p.kind == kind && p.stage == Stage::InService) ++n;
    return n;
}

i32 World::opened(Work kind) const {
    i32 n = 0;
    for (const civic::Proposal& p : proposals_)
        if (p.kind == kind && (p.stage == Stage::InService || civic::stage_open(p.stage))) ++n;
    return n;
}

i32 World::terrace_levels() const {
    // by the newest pit begun: its tonnes at every 100 m down, against what has been dug
    const civic::Proposal* pit = nullptr;
    for (const civic::Proposal& p : proposals_)
        if (p.kind == Work::Pit && (p.stage == Stage::Construction || p.stage == Stage::InService)) pit = &p;
    if (!pit) return 0;
    i32 levels = 0;
    for (i64 t : pit->facts.tonnes_by_100m)
        if (t <= pit_tonnes_) ++levels;
    return std::min(levels, civic::work_info(Work::Terraces).most);
}

bool World::can_propose(Work kind) const {
    if (ending_ != Ending::None) return false;
    if (kind == Work::RingLine) return works_count(Work::Tunnel) > 0; // the first maglev link is its start
    if (kind == Work::Pit || kind >= Work::Count || open_proposal(kind)) return false;
    if (works_count(kind) >= civic::work_info(kind).most) return false;
    switch (kind) {
    case Work::Terraces: return opened(Work::Terraces) < terrace_levels(); // the benches must be dug first
    case Work::Roof: return site_.pit_radius_m > 0;                       // a pit to roof
    case Work::Tunnel: return pit_floor_m() > 0;                          // a floor to bore from
    default: return true;
    }
}

u32 World::propose_work(Work kind) {
    if (kind == Work::RingLine || !can_propose(kind)) return 0;
    site_chosen_ = true;
    file(new_proposal(kind));
    return proposals_.back().id;
}

u8 World::home_station() const { return civic::site_station(site_index_); }

std::array<u8, 72> World::line_state() const {
    std::array<u8, 72> s{};
    for (const civic::Proposal& p : proposals_) {
        if (p.kind != Work::RingLine || p.line.arc >= s.size()) continue;
        if (p.stage == Stage::InService) s[p.line.arc] = 2;
        else if (civic::stage_open(p.stage) && s[p.line.arc] == 0) s[p.line.arc] = 1;
    }
    return s;
}

std::array<i32, 9> World::ring_progress() const {
    std::array<i32, 9> r{};
    const auto state = line_state();
    for (usize a = 0; a < state.size(); ++a)
        if (state[a] == 2) ++r[olap::arcs()[a].ring];
    return r;
}

bool World::station_reached(u8 station) const {
    if (station == home_station()) return true;
    for (const civic::Proposal& p : proposals_)
        if (p.kind == Work::RingLine && p.stage == Stage::InService && (p.line.from == station || p.line.to == station))
            return true;
    return false;
}

bool World::can_propose_line(u8 arc, u8 from) const {
    if (!can_propose(Work::RingLine) || arc >= olap::arcs().size()) return false;
    const olap::Arc& a = olap::arcs()[arc];
    if (from != a.from && from != a.to) return false;
    return line_state()[arc] == 0 && station_reached(from);
}

u32 World::propose_line(const civic::LineFacts& f) {
    if (!can_propose_line(f.arc, f.from)) return 0;
    const olap::Arc& a = olap::arcs()[f.arc];
    if (f.to != (f.from == a.from ? a.to : a.from) || f.length_m <= 0 || f.land_m + f.sea_m != f.length_m) return 0;
    civic::Proposal p = new_proposal(Work::RingLine);
    p.line = f;
    p.at = civic::line_work(f);
    site_chosen_ = true;
    file(std::move(p));
    return proposals_.back().id;
}

bool World::withdraw(u32 id) {
    if (id == 0 || id > proposals_.size() || ending_ != Ending::None) return false;
    civic::Proposal& p = proposals_[id - 1];
    if (!civic::stage_open(p.stage)) return false;
    trust_of(p, p.stage == Stage::Construction ? -civic::kTrustBrokenPromise
                : p.stage == Stage::Scheduled  ? -civic::kTrustWithdrawnApproved
                                               : -civic::kTrustWithdrawnInCommittee);
    p.stage = Stage::Withdrawn;
    p.finished = time_;
    return true;
}

const civic::Proposal* World::proposal(u32 id) const {
    return id == 0 || id > proposals_.size() ? nullptr : &proposals_[id - 1];
}

i32 World::pit_floor_m() const {
    i32 floor = 0;
    for (const civic::Proposal& p : proposals_)
        if (p.kind == Work::Pit && p.stage == Stage::InService) floor = std::max(floor, p.work.depth_m);
    return floor;
}

const civic::Proposal* World::open_proposal(Work kind) const {
    for (const civic::Proposal& p : proposals_)
        if (p.kind == kind && civic::stage_open(p.stage)) return &p;
    return nullptr;
}

GameSeconds World::next_stage_time() const {
    GameSeconds t = -1;
    for (const civic::Proposal& p : proposals_) {
        if (!civic::stage_open(p.stage)) continue;
        const GameSeconds n = p.next_time();
        if (n >= time_ && (t < 0 || n < t)) t = n;
    }
    return t;
}

i64 World::legacy_total(Material m) const {
    i64 t = 0;
    for (const civic::Tonnes& r : legacy_) t += r[civic::index(m)];
    return t;
}

i64 World::draw_legacy(Material m, i64 tonnes) {
    const usize k = civic::index(m);
    const i64 total = legacy_total(m);
    if (tonnes <= 0 || total <= 0) return 0;
    if (tonnes >= total) {
        for (civic::Tonnes& r : legacy_) r[k] = 0;
        drawn_[k] += total;
        return total;
    }
    // from every region in proportion to what it holds, the odd tonnes from the first that have them
    i64 taken = 0;
    for (civic::Tonnes& r : legacy_) {
        const i64 t = mul_div(tonnes, r[k], total);
        r[k] -= t;
        taken += t;
    }
    for (civic::Tonnes& r : legacy_) {
        if (taken == tonnes) break;
        const i64 t = std::min(r[k], tonnes - taken);
        r[k] -= t;
        taken += t;
    }
    drawn_[k] += taken;
    return taken;
}

i64 World::take(Material m, i64 tonnes) {
    if (tonnes <= 0) return 0;
    i64& yard = site_.yard[civic::index(m)];
    const i64 from_yard = std::min(yard, tonnes);
    yard -= from_yard;
    const i64 got = from_yard + draw_legacy(m, tonnes - from_yard);
    site_.shortfall_t += tonnes - got;
    return got;
}

Flows World::flows() const {
    Flows f;
    f.grid_ties = works_count(Work::GridTie);
    f.sea_loops = works_count(Work::SeaLoop);
    f.recycling = works_count(Work::Recycling);
    f.printers = works_count(Work::CompostPrinter);
    f.surveys = works_count(Work::Survey);
    f.placings = works_count(Work::Placing);
    f.terraces = works_count(Work::Terraces);
    f.waterworks = works_count(Work::Waterworks);
    f.air_plants = works_count(Work::AirPlant);
    f.roofs = works_count(Work::Roof);
    f.tunnels = works_count(Work::Tunnel);
    f.geothermal = works_count(Work::Geothermal);
    f.supply_w = grid_w();
    f.own_w = f.geothermal * civic::kGeothermalW;
    f.camp_w = civic::kCampCrew * civic::kWattsPerPerson;
    f.residents = site_.residents;
    f.life_w = life_w(site_.residents);
    for (const civic::Proposal& p : proposals_)
        if (pit_in_construction(p)) {
            f.pace_asked = p.work.pace_tpy;
            f.pace = p.pace_now;
        }
    f.dig_w = civic::dig_power_w(f.pace);
    f.crew = civic::kCampCrew + civic::dig_crew(f.pace);
    f.demand_w = std::min(f.camp_w + f.life_w, f.supply_w) + f.dig_w;
    f.heat_w = f.demand_w + (f.crew + f.residents) * civic::kHeatPerPerson;
    const civic::SiteInfo& where = civic::site_info(site_index_);
    f.air_w = civic::camp_cooling_w(where) +
              civic::pit_cooling_w(where, site_.pit_radius_m) * (civic::kRoofStages - f.roofs) / civic::kRoofStages;
    f.sea_w = f.sea_loops * civic::kSeaLoopW;
    f.to_air_w = std::min(f.heat_w, f.air_w);
    f.to_sea_w = std::min(f.heat_w - f.to_air_w, f.sea_w);
    f.to_rock_w = f.heat_w - f.to_air_w - f.to_sea_w;
    f.rock_leak_w = mul_div(site_.rock_heat_gj, 1'000'000'000, civic::kRockLeakYears * kYear);
    f.fuel_tpy = site_.fuel_spent ? 0 : mul_div(std::max<i64>(f.demand_w - f.own_w, 0), civic::kUraniumTonnesPerGWYear, 1'000'000'000);
    f.jars_tpy = (f.crew + f.residents) * 120 / 1000;
    f.printing_tpy = f.printers * civic::kPrinterTonnesPerYear;
    f.farms_tpy = f.residents * civic::kCompostKgPerPerson / 1000;
    f.placing_tpy = f.placings * civic::kPlacingTonnesPerYear;
    f.keeps = keeps();
    return f;
}

i64 World::grid_w() const {
    const i64 own = works_count(Work::Geothermal) * civic::kGeothermalW; // the First Centre's own (step 14)
    if (site_.fuel_spent) return own;
    return own + civic::site_info(site_index_).grid_w + works_count(Work::GridTie) * civic::kGridTieW;
}

i64 World::life_w(i64 people) const {
    return people * (civic::kWattsPerPerson + civic::water_w_per_person(civic::site_info(site_index_)) + civic::kAirWPerPerson);
}

i64 Keeps::least() const { return std::min({homes, water, air, food, power}); }

const char* Keeps::short_of() const {
    const i64 l = least();
    if (homes == l) return "homes";
    if (water == l) return "water";
    if (air == l) return "air";
    if (food == l) return "food";
    return "power";
}

Keeps World::keeps() const {
    Keeps k;
    const i64 terraces = works_count(Work::Terraces);
    k.homes = terraces * civic::kHomesPerTerrace + works_count(Work::Roof) * civic::kHomesPerRoof;
    k.water = works_count(Work::Waterworks) * civic::kServedPerPlant;
    k.air = works_count(Work::AirPlant) * civic::kServedPerPlant;
    // the terraces' farms, their soil the compost: while there is compost in the yard, or printers making it
    const i64 farms = terraces * civic::kHomesPerTerrace;
    const i32 printers = works_count(Work::CompostPrinter);
    if (printers > 0) {
        const bool topsoil = site_.yard[civic::index(Material::Topsoil)] > 0;
        const i64 made_tpy = printers * civic::kPrinterTonnesPerYear * (topsoil ? 2 : 1);
        k.food = std::min(farms, made_tpy * 1000 / civic::kCompostKgPerPerson);
    } else {
        k.food = site_.yard[civic::index(Material::Compost)] > 0 ? farms : 0;
    }
    const i64 per = life_w(1);
    k.power = std::max<i64>(grid_w() - civic::kCampCrew * civic::kWattsPerPerson, 0) / per;
    return k;
}

i64 World::pace_power_allows(const civic::Proposal& p) const {
    if (grid_w() == 0) return 0;
    // the people's homes, water and air first, the dig after
    const i64 spare = grid_w() - civic::kCampCrew * civic::kWattsPerPerson - life_w(site_.residents);
    // the approved pace, if the power carries it to the next million tonnes (as the search below would
    // find, and much sooner: this is asked at every step)
    const i64 whole = (p.work.pace_tpy + 999'999) / 1'000'000 * 1'000'000;
    if (civic::dig_power_w(whole) <= spare) return p.work.pace_tpy;
    const i64 can = civic::pace_for_power(spare) / 1'000'000 * 1'000'000; // to the million tonnes
    return std::min(p.work.pace_tpy, can);
}

void World::repace(GameSeconds now, std::vector<Event>& events) {
    for (civic::Proposal& p : proposals_) {
        if (!pit_in_construction(p)) continue;
        const i64 pace = pace_power_allows(p);
        if (pace == p.pace_now) continue;
        const bool first = p.pace_from == 0 && p.pace_now == 0 && pit_tonnes_ == p.pace_tonnes && now == p.starts;
        // told only when it stops, is held, or is back to its pace; not at every change while held
        auto state = [&](i64 v) { return v == 0 ? 0 : v < p.work.pace_tpy ? 1 : 2; };
        const bool tell = first ? state(pace) < 2 : state(pace) != state(p.pace_now);
        p.pace_from = now;
        p.pace_tonnes = pit_tonnes_;
        p.pace_now = pace;
        Event e;
        e.time = now;
        e.region = -1;
        e.kind = pace < p.work.pace_tpy ? EventKind::Warning : EventKind::Notice;
        if (pace == 0) e.text = "The First Centre's dig has stopped: the grid has no power to give it";
        else if (pace < p.work.pace_tpy) e.text = "The First Centre's dig is held to " + tonnes_text(pace) + " a year by the power";
        else if (!first) e.text = "The First Centre's dig is back to its approved " + tonnes_text(pace) + " a year";
        if (tell && !e.text.empty()) events.push_back(std::move(e));
    }
}

void World::integrate(GameSeconds from, GameSeconds to, std::vector<Event>& events) {
    const GameSeconds dt = to - from;
    if (dt <= 0) return;
    const Flows f = flows();
    // a steady flow over dt, rate * dt / unit, with what falls below a whole unit carried to the next
    // step: the totals are then the same however finely the time is stepped
    enum Carry : usize { kEnergy, kFuel, kHeatAir, kHeatSea, kHeatRock, kJars, kBack, kLost = kBack + 4,
                         kPrinting = kLost + 4, kFarms, kPlacing };
    static_assert(kPlacing < std::tuple_size_v<decltype(site_.carry)>);
    auto carried = [&](i64 rate, i64 unit, usize slot) {
        if (rate <= 0) return i64{0};
        U128 n = mul_u64(static_cast<u64>(rate), static_cast<u64>(dt));
        i64& rem = site_.carry[slot];
        n.lo += static_cast<u64>(rem);
        if (n.lo < static_cast<u64>(rem)) ++n.hi;
        u64 r = 0;
        const u64 q = div_u128(n, static_cast<u64>(unit), &r);
        rem = static_cast<i64>(r);
        return static_cast<i64>(q);
    };
    civic::Tonnes& yard = site_.yard;

    // the dig: the pit's tonnes from the last change of pace, and its spoil to the yard by use
    for (const civic::Proposal& p : proposals_) {
        if (!pit_in_construction(p) || p.pace_now <= 0) continue;
        const i64 now = std::min(p.target_tonnes, p.pace_tonnes + civic::dug_in(to - p.pace_from, p.pace_now));
        const i64 was = pit_tonnes_;
        const i64 dug = now - was;
        if (dug <= 0) continue;
        pit_tonnes_ = now;
        static constexpr Material kUse[6] = {Material::Topsoil, Material::Aggregate, Material::CementRock,
                                             Material::RoadBase, Material::Fill, Material::Waste};
        i64 all = 0;
        for (i64 u : p.facts.uses_t) all += u;
        i64 placed = 0;
        for (usize u = 0; u < 6 && all > 0; ++u) {
            // by the running total, so that no tonne is lost to rounding however the time is stepped
            const i64 t = mul_div(now, p.facts.uses_t[u], all) - mul_div(was, p.facts.uses_t[u], all);
            yard[civic::index(kUse[u])] += t;
            placed += t;
        }
        yard[civic::index(Material::Fill)] += dug - placed;
        take(Material::Steel, now / 20'000 - was / 20'000); // the wear: 50 g a tonne
    }

    // power, and its fuel
    site_.energy_mwh += carried(f.demand_w, 3'600'000'000, kEnergy);
    const i64 legacy_drawn_w = std::max<i64>(f.demand_w - f.own_w, 0); // the geothermal plants' first
    if (legacy_drawn_w > 0 && !site_.fuel_spent) {
        const i64 fuel = carried(legacy_drawn_w * civic::kUraniumTonnesPerGWYear, 1'000'000'000 * kYear, kFuel);
        site_.fuel_t += draw_legacy(Material::Uranium, fuel);
        if (legacy_total(Material::Uranium) == 0) {
            site_.fuel_spent = true;
            site_.next_reckoning = to; // the people must be reckoned with: their power is gone
            events.push_back({to, EventKind::Warning, -1,
                              f.own_w > 0 ? "The legacy uranium is spent: the old grid is dark, and the First Centre has only its own " +
                                                group_thousands(f.own_w / 1'000'000) + " MW from the deep rock"
                                          : std::string("The legacy uranium is spent: the old grid can give the First Centre nothing more")});
        }
    }

    // heat: to the air, the sea, the rock, and the rock's spreading to the rock beyond
    const i64 to_air = carried(f.to_air_w, 1'000'000'000, kHeatAir);
    const i64 to_sea = carried(f.to_sea_w, 1'000'000'000, kHeatSea);
    site_.heat_air_gj += to_air;
    site_.heat_sea_gj += to_sea;
    site_.ocean_heat_gj += to_sea;
    const i64 into_rock = carried(f.to_rock_w, 1'000'000'000, kHeatRock);
    site_.heat_rock_gj += into_rock;
    const i64 leak = std::min(site_.rock_heat_gj, mul_div(site_.rock_heat_gj, dt, civic::kRockLeakYears * kYear));
    site_.rock_heat_gj += into_rock - leak;
    const i64 k = civic::rock_warming_mk(site_.rock_heat_gj) / 1000;
    if (k > site_.rock_warned_k) {
        site_.rock_warned_k = static_cast<i32>(k);
        events.push_back({to, k >= 10 ? EventKind::Warning : EventKind::Notice, -1,
                          "The rock round the First Centre has warmed " + std::to_string(k) + " degrees"});
    } else if (k < site_.rock_warned_k) {
        site_.rock_warned_k = static_cast<i32>(k);
    }

    // the crew's waste and the people's: the jars, and what the recycling centre recovers (or all of it,
    // to be placed)
    const i64 people = f.crew + f.residents;
    const i64 jars = carried(people * 120, 1000 * kYear, kJars);
    yard[civic::index(Material::Organics)] += jars;
    site_.jars_t += jars;
    struct Stream { Material m; i64 kg; i64 recovered_pct; };
    static constexpr Stream kStreams[] = {{Material::Steel, 25, 95}, {Material::Aluminium, 5, 95},
                                          {Material::Glass, 30, 90}, {Material::Polymers, 40, 60}};
    for (usize i = 0; i < 4; ++i) {
        const Stream& st = kStreams[i];
        const i64 pct = f.recycling > 0 ? st.recovered_pct : 0;
        const i64 back = carried(people * st.kg * pct, 100'000 * kYear, kBack + i);
        const i64 lost = carried(people * st.kg * (100 - pct), 100'000 * kYear, kLost + i);
        yard[civic::index(st.m)] += back;
        yard[civic::index(Material::Waste)] += lost;
        site_.recovered_t += back;
    }
    // the compost printers: the jars, each tonne mixed with a tonne of topsoil while there is any
    i64& organics = yard[civic::index(Material::Organics)];
    const i64 used = std::min(organics, carried(f.printing_tpy, kYear, kPrinting));
    i64& topsoil = yard[civic::index(Material::Topsoil)];
    const i64 soil = std::min(topsoil, used);
    organics -= used;
    topsoil -= soil;
    yard[civic::index(Material::Compost)] += used + soil;
    site_.compost_t += used + soil;
    // the terraces' farms: their soil built with the compost
    i64& compost = yard[civic::index(Material::Compost)];
    const i64 want = carried(f.farms_tpy, kYear, kFarms);
    const i64 farmed = std::min(compost, want);
    compost -= farmed;
    site_.farmed_t += farmed;
    site_.hungry_t += want - farmed;
    if (want > farmed && site_.next_reckoning < 0) site_.next_reckoning = to; // the farms ran short
    // the placings: the waste first, then the fill
    i64 room = carried(f.placing_tpy, kYear, kPlacing);
    for (Material m : {Material::Waste, Material::Fill}) {
        i64& heap = yard[civic::index(m)];
        const i64 t = std::min(heap, room);
        heap -= t;
        room -= t;
        site_.placed_t += t;
    }
}

void World::reckon(GameSeconds now, std::vector<Event>& events) {
    const Keeps k = keeps();
    const i64 can = k.least();
    Region& home = regions_[0]; // the First Centre's people come from its own region, and go back to it
    if (site_.residents > can) {
        const i64 leave = site_.residents - can;
        home.cohorts.add(site_.cohorts.take(leave, site_.residents));
        site_.residents = can;
        site_.moved_out += leave;
        home.population += leave;
        const std::string want = k.short_of();
        const u8 whose = want == "homes" ? civic::kHabitat : want == "food" ? civic::kFood : want == "power" ? civic::kEnergy : civic::kWater;
        trust_of({civic::kHabitat, civic::kHealth}, -civic::kTrustPeopleLeft);
        if (whose != civic::kHabitat) trust_.add(whose, -civic::kTrustPeopleLeft);
        events.push_back({now, EventKind::Warning, -1,
                          group_thousands(leave) + " people leave the First Centre: it is short of " + k.short_of()});
    } else if (site_.residents < can && now >= site_.next_arrival) {
        const i64 come = std::min({can - site_.residents, civic::kArrivalParty, home.population});
        if (come > 0) {
            if (site_.moved_in == 0)
                events.push_back({now, EventKind::Notice, -1, "The first people move into the First Centre's terraces"});
            site_.cohorts.add(home.cohorts.take(come, home.population));
            site_.residents += come;
            site_.moved_in += come;
            home.population -= come;
            site_.next_arrival = now + civic::kArrivalGap;
        }
    }
    // the tutorial's end (§6.2.9): its first population, kept on its own loops
    if (site_.sustained_at < 0 && site_.residents >= civic::kFirstPopulation) {
        const Flows f = flows();
        if (f.to_rock_w == 0 && f.recycling > 0 && f.printers > 0 && f.demand_w <= f.supply_w) {
            site_.sustained_at = now;
            for (u8 c = 0; c < civic::kCommittees; ++c) trust_.add(c, civic::kTrustMilestone);
            events.push_back({now, EventKind::Notice, -1,
                              "The First Centre sustains its first " + group_thousands(site_.residents) +
                                  " people on its own loops: the tutorial is done, and the globe opens"});
        }
    }
    // when next by itself: the next party while there is room; or when the farms' compost runs out, with
    // no printer to make more
    site_.next_reckoning = -1;
    const i64 room = keeps().least() - site_.residents;
    if (room > 0 && home.population > 0) site_.next_reckoning = std::max(site_.next_arrival, now + 1);
    if (site_.residents > 0 && works_count(Work::CompostPrinter) == 0) {
        const i64 need = site_.residents * civic::kCompostKgPerPerson / 1000;
        const i64 stock = site_.yard[civic::index(Material::Compost)];
        if (need > 0 && stock > 0) {
            const GameSeconds out = now + std::max<GameSeconds>(1, mul_div(stock, kYear, need));
            if (site_.next_reckoning < 0 || out < site_.next_reckoning) site_.next_reckoning = out;
        }
    }
    // (what the people need changes only when a work comes into service, or the people move: both
    // reckoned with as they happen)
}

void World::advance_works(GameSeconds end, std::vector<Event>& events) {
    auto say = [&](GameSeconds at, EventKind kind, std::string text) { events.push_back({at, kind, -1, std::move(text)}); };
    GameSeconds now = time_;
    repace(now, events);
    for (;;) {
        // the next proposal to move on, and when
        GameSeconds next = -1;
        for (const civic::Proposal& p : proposals_) {
            if (!civic::stage_open(p.stage)) continue;
            const GameSeconds t = p.next_time();
            if (t >= 0 && (next < 0 || t < next)) next = std::max(t, now);
        }
        // and the people, when they next move by themselves
        if (site_.next_reckoning >= 0 && (next < 0 || site_.next_reckoning < next)) next = std::max(site_.next_reckoning, now);
        if (next < 0 || next > end) break;
        integrate(now, next, events);
        now = next;
        for (civic::Proposal& p : proposals_) {
            if (!civic::stage_open(p.stage) || p.next_time() != now) continue;
            const civic::WorkInfo& info = civic::work_info(p.kind);
            const std::string name = "Proposal " + std::to_string(p.id) + ", " + std::string(info.tag);
            switch (p.stage) {
            case Stage::Assessment:
                p.assessments = civic::assess(p, seed_);
                p.stage = Stage::Deliberation;
                say(now, EventKind::Notice, name + ": the teams have assessed it");
                break;
            case Stage::Deliberation: {
                civic::decide(p, standing_);
                const bool no = p.stage != Stage::Scheduled;
                for (const civic::Verdict& v : p.verdicts) {
                    if (v.recommendation == civic::Recommendation::Defer) trust_.add(v.committee, -civic::kTrustDeferred);
                    if (v.recommendation == civic::Recommendation::Reject) trust_.add(v.committee, -civic::kTrustRejected);
                }
                say(now, no ? EventKind::Warning : EventKind::Notice,
                    name + ": " + (p.outcome == civic::Recommendation::Approve  ? "approved"
                                   : p.outcome == civic::Recommendation::Amend ? "approved with conditions"
                                                                               : civic::stage_name(p.stage)));
                break;
            }
            case Stage::Scheduled:
                if (p.waits_for != Work::Count && works_count(p.waits_for) == 0) {
                    // a condition: it begins once the work it waits for is in service
                    p.starts = -1;
                    say(now, EventKind::Notice,
                        name + ": ready, and waiting for " + std::string(civic::work_info(p.waits_for).name) + ", as approved");
                    break;
                }
                p.stage = Stage::Construction;
                if (p.kind == Work::Pit) {
                    site_.pit_radius_m = std::max(site_.pit_radius_m, p.work.radius_m);
                    p.pace_from = now;
                    p.pace_tonnes = pit_tonnes_;
                    p.pace_now = 0;
                    p.promised = now + civic::dig_time(p.target_tonnes - pit_tonnes_, p.work.pace_tpy);
                    say(now, EventKind::Notice, "The First Centre: the first blast");
                } else {
                    for (usize m = 0; m < civic::kMaterialCount; ++m) take(static_cast<Material>(m), p.at.bill[m]);
                    p.promised = now + p.at.build_time;
                    say(now, EventKind::Notice, name + ": the work begins");
                }
                break;
            case Stage::Construction: {
                if (p.kind == Work::Pit) pit_tonnes_ = std::max(pit_tonnes_, p.target_tonnes);
                else if (p.kind == Work::RingLine) site_.line_spoil_t += p.at.spoil_t; // placed along it
                else site_.yard[civic::index(Material::Aggregate)] += p.at.spoil_t;
                p.finished = now;
                p.stage = Stage::InService;
                const std::vector<u8> gained = civic::settle_standing(p, standing_);
                const i32 earned = civic::delivered_trust(p.starts, p.promised, now);
                trust_of(p, earned);
                std::string text = p.kind == Work::Pit ? "The First Centre's pit is dug to " + group_thousands(p.work.depth_m) + " m"
                                                       : name + ": in service";
                if (p.kind == Work::RingLine)
                    text = name + ": " + group_thousands(p.line.length_m / 1000) + " km in service, from " +
                           civic::station_name(p.line.from) + " to " + civic::station_name(p.line.to);
                if (earned < civic::kTrustDelivered && p.promised > p.starts)
                    text += "; " + std::to_string((now - p.promised) * 100 / (p.promised - p.starts)) +
                            "% later than promised, and the committees mark it";
                for (u8 t : gained) text += "; " + std::string(civic::teams()[t].name) + "'s estimate was closest";
                say(now, EventKind::Notice, text);
                // the first ring closed: the first line round the planet
                if (p.kind == Work::RingLine && site_.round_at < 0) {
                    const u8 ring = olap::arcs()[p.line.arc].ring;
                    if (ring_progress()[ring] == olap::GridFacts::kStationsPerRing) {
                        site_.round_at = now;
                        for (u8 c = 0; c < civic::kCommittees; ++c) trust_.add(c, civic::kTrustMilestone);
                        say(now, EventKind::Notice,
                            "The first line round the planet is complete: ring " + std::to_string(ring + 1) + ", " +
                                group_thousands(olap::arc_length_m(360 * kNanodegreesPerDegree) / 1000) + " km");
                    }
                }
                // what was waiting for it begins now
                for (civic::Proposal& q : proposals_)
                    if (q.stage == Stage::Scheduled && q.starts < 0 && q.waits_for == p.kind) q.starts = now;
                break;
            }
            default: break;
            }
        }
        reckon(now, events);
        repace(now, events);
    }
    integrate(now, end, events);
}

u64 World::state_hash() const {
    Hasher h;
    h.add(seed_.value).add(time_).add(steps_).add(static_cast<u64>(regions_.size()));
    for (const Region& r : regions_) {
        h.add(r.population).add(r.capacity).add(r.growth_per_year.raw());
        for (i64 b : r.cohorts.born) h.add(b);
    }
    for (i64 b : site_.cohorts.born) h.add(b);
    // the works (step 7)
    h.add(pit_tonnes_).add(static_cast<u64>(standing_.size()));
    for (i32 s : standing_) h.add(static_cast<i64>(s));
    h.add(static_cast<u64>(proposals_.size()));
    for (const civic::Proposal& p : proposals_) {
        h.add(static_cast<u64>(p.id)).add(u64{static_cast<u8>(p.kind)}).add(u64{static_cast<u8>(p.stage)}).add(u64{static_cast<u8>(p.outcome)});
        h.add(p.proposed).add(p.assessed).add(p.decided).add(p.starts).add(p.finished);
        for (const civic::PitDraft* d : {&p.draft, &p.work})
            h.add(static_cast<i64>(d->radius_m)).add(static_cast<i64>(d->depth_m)).add(static_cast<i64>(d->overall_deg)).add(d->pace_tpy);
        h.add(p.facts.tonnes).add(p.target_tonnes).add(static_cast<i64>(p.from_depth_m));
        h.add(p.pace_from).add(p.pace_tonnes).add(p.pace_now);
        h.add(p.site.supply_w).add(p.site.demand_w).add(p.site.rejection_w).add(p.site.heat_w).add(p.site.rock_mk);
        h.add(p.site.uranium_t).add(p.site.yard_aggregate_t).add(u64{p.site.pit_open});
        h.add(u64{p.site.site}).add(u64{p.site.surveyed}).add(p.site.unplaced_t).add(static_cast<i64>(p.site.placings));
        h.add(static_cast<i64>(p.site.terraces)).add(static_cast<i64>(p.site.terraces_open)).add(static_cast<i64>(p.site.roofs));
        h.add(static_cast<i64>(p.site.life)).add(p.site.residents).add(u64{p.facts.knowledge});
        for (i64 t : p.at.bill) h.add(t);
        h.add(p.at.build_time).add(p.at.spoil_t).add(u64{static_cast<u8>(p.waits_for)}).add(p.promised);
        const civic::LineFacts& l = p.line;
        h.add(u64{l.arc}).add(u64{l.from}).add(u64{l.to}).add(l.length_m).add(l.land_m).add(l.sea_m).add(l.longest_sea_m);
        h.add(static_cast<i64>(l.deepest_m)).add(static_cast<i64>(l.highest_m)).add(static_cast<i64>(l.grade_pm)).add(static_cast<i64>(l.stops));
        for (const civic::Assessment& a : p.assessments)
            h.add(u64{a.team}).add(u64{static_cast<u8>(a.recommendation)}).add(a.tonnes).add(static_cast<i64>(a.risk));
    }
    // the stocks and flows (step 8)
    for (const civic::Tonnes& r : legacy_)
        for (i64 t : r) h.add(t);
    for (i64 t : drawn_) h.add(t);
    for (i64 t : site_.yard) h.add(t);
    h.add(site_.rock_heat_gj).add(site_.ocean_heat_gj).add(site_.energy_mwh).add(site_.fuel_t);
    h.add(site_.heat_air_gj).add(site_.heat_sea_gj).add(site_.heat_rock_gj).add(site_.jars_t).add(site_.compost_t);
    h.add(site_.recovered_t).add(site_.shortfall_t).add(static_cast<i64>(site_.pit_radius_m));
    h.add(static_cast<i64>(site_.rock_warned_k)).add(u64{site_.fuel_spent});
    // the people, and where (step 9)
    h.add(u64{site_index_}).add(u64{site_chosen_}).add(site_.placed_t).add(site_.residents).add(site_.moved_in);
    h.add(site_.moved_out).add(site_.farmed_t).add(site_.hungry_t).add(site_.next_arrival).add(site_.next_reckoning);
    h.add(site_.sustained_at);
    h.add(site_.line_spoil_t).add(site_.round_at);
    for (i64 c : site_.carry) h.add(c);
    // the horizon (step 13)
    h.add(horizon_).add(u64{stages_passed_}).add(u64{static_cast<u8>(ending_)}).add(ended_at_);
    for (i64 n : lost_) h.add(n);
    h.add(first_population_).add(generations_).add(u64{habitat_empty_}).add(static_cast<u64>(snapshots_.size()));
    for (const Snapshot& sn : snapshots_) {
        h.add(sn.time).add(u64{static_cast<u8>(sn.moment)}).add(u64{sn.stage}).add(u64{static_cast<u8>(sn.ground)});
        h.add(sn.brightness_ppm).add(sn.population).add(sn.residents).add(static_cast<i64>(sn.wellbeing)).add(static_cast<i64>(sn.crowd));
        h.add(static_cast<i64>(sn.trust));
    }
    // trust and the General Meeting (step 14)
    for (i32 t : trust_.committee) h.add(static_cast<i64>(t));
    h.add(static_cast<i64>(trust_.meeting)).add(u64{static_cast<u8>(mandate_)}).add(u64{meetings_held_}).add(u64{ai_});
    h.add(u64{dismissal_ends_}).add(static_cast<i64>(last_wellbeing_));
    for (i32 w : weights_) h.add(static_cast<i64>(w));
    h.add(static_cast<u64>(meetings_.size()));
    for (const civic::Meeting& m : meetings_) {
        h.add(m.time).add(u64{m.number}).add(u64{m.ai}).add(static_cast<i64>(m.trust)).add(static_cast<i64>(m.support_pct));
        h.add(m.voters).add(m.valid).add(m.in_favour).add(u64{static_cast<u8>(m.after)}).add(u64{m.dismissed});
    }
    return h.digest();
}

} // namespace ucbid::sim
