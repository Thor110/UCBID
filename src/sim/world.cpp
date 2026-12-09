#include "sim/world.hpp"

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
    }
    w.standing_ = civic::starting_standing(seed);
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
    if (dt <= 0) return;
    const Fixed years = Fixed::ratio(dt, kYear);
    const Seed step_seed = seed_.child("step").child(steps_);
    std::vector<std::vector<Event>> found(regions_.size());

    auto one = [&](usize i) {
        Region& g = regions_[i];
        // close the gap to capacity: a fraction growth * years of it, never more than all of it
        const Fixed f = min(g.growth_per_year * years, Fixed::one());
        g.population += f.scale(g.capacity - g.population);

        // a disaster, with probability years / kDisasterYears (at most certain)
        Rng rng(step_seed.child(static_cast<u64>(i)));
        const Fixed p = min(years / Fixed::from_int(kDisasterYears), Fixed::one());
        if (rng.chance(p)) {
            const Fixed lost = Fixed::ratio(rng.between(5, 40), 100);
            const i64 people = lost.scale(g.population);
            g.population -= people;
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
    advance_works(time_ + dt, events);
    time_ += dt;
    ++steps_;
}

bool World::transfer(i32 from, i32 to, i64 people) {
    const auto n = static_cast<i32>(regions_.size());
    if (from < 0 || to < 0 || from >= n || to >= n || from == to || people < 0) return false;
    Region& a = regions_[static_cast<usize>(from)];
    if (people > a.population) return false;
    a.population -= people;
    regions_[static_cast<usize>(to)].population += people;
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
    return s;
}

civic::Proposal World::new_proposal(Work kind) const {
    civic::Proposal p;
    p.id = static_cast<u32>(proposals_.size() + 1);
    p.kind = kind;
    p.site = site_figures();
    p.proposed = time_;
    return p;
}

void World::file(civic::Proposal p) {
    p.assessed = time_ + civic::assessment_time(p);
    p.decided = p.assessed + civic::kDeliberation;
    p.starts = p.decided + civic::kMobilisation; // (set again at the decision)
    proposals_.push_back(std::move(p));
}

u32 World::propose(const civic::PitDraft& d, const civic::PitFacts& f) {
    if (open_proposal(Work::Pit)) return 0;
    if (d.radius_m < 500 || d.radius_m > 20000 || d.depth_m < 50 || d.depth_m > 5000 || d.overall_deg < 20 ||
        d.overall_deg > 70 || d.pace_tpy <= 0 || f.tonnes <= 0 || f.tonnes_by_100m.empty())
        return 0;
    const i32 floor = pit_floor_m();
    if (d.depth_m <= floor) return 0; // a deepening must go deeper
    civic::Proposal p = new_proposal(Work::Pit);
    p.from_depth_m = floor;
    p.draft = d;
    p.facts = f;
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

bool World::can_propose(Work kind) const {
    if (kind == Work::Pit || kind >= Work::Count || open_proposal(kind)) return false;
    return works_count(kind) < civic::work_info(kind).most;
}

u32 World::propose_work(Work kind) {
    if (!can_propose(kind)) return 0;
    file(new_proposal(kind));
    return proposals_.back().id;
}

bool World::withdraw(u32 id) {
    if (id == 0 || id > proposals_.size()) return false;
    civic::Proposal& p = proposals_[id - 1];
    if (!civic::stage_open(p.stage)) return false;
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
    f.supply_w = site_.fuel_spent ? 0 : civic::kGridStartW + f.grid_ties * civic::kGridTieW;
    f.camp_w = civic::kCampCrew * civic::kWattsPerPerson;
    for (const civic::Proposal& p : proposals_)
        if (pit_in_construction(p)) {
            f.pace_asked = p.work.pace_tpy;
            f.pace = p.pace_now;
        }
    f.dig_w = civic::dig_power_w(f.pace);
    f.crew = civic::kCampCrew + civic::dig_crew(f.pace);
    f.demand_w = std::min(f.camp_w, f.supply_w) + f.dig_w;
    f.heat_w = f.demand_w + f.crew * civic::kHeatPerPerson;
    f.air_w = civic::kCampCoolingW + civic::pit_cooling_w(site_.pit_radius_m);
    f.sea_w = f.sea_loops * civic::kSeaLoopW;
    f.to_air_w = std::min(f.heat_w, f.air_w);
    f.to_sea_w = std::min(f.heat_w - f.to_air_w, f.sea_w);
    f.to_rock_w = f.heat_w - f.to_air_w - f.to_sea_w;
    f.rock_leak_w = mul_div(site_.rock_heat_gj, 1'000'000'000, civic::kRockLeakYears * kYear);
    f.fuel_tpy = mul_div(f.demand_w, civic::kUraniumTonnesPerGWYear, 1'000'000'000);
    f.jars_tpy = f.crew * 120 / 1000;
    f.printing_tpy = f.printers * civic::kPrinterTonnesPerYear;
    return f;
}

i64 World::pace_power_allows(const civic::Proposal& p) const {
    if (site_.fuel_spent) return 0;
    const i64 supply = civic::kGridStartW + works_count(Work::GridTie) * civic::kGridTieW;
    const i64 spare = supply - civic::kCampCrew * civic::kWattsPerPerson;
    const i64 can = civic::pace_for_power(spare) / 1'000'000 * 1'000'000; // to the million tonnes
    return std::min(p.work.pace_tpy, can);
}

void World::repace(GameSeconds now, std::vector<Event>& events) {
    for (civic::Proposal& p : proposals_) {
        if (!pit_in_construction(p)) continue;
        const i64 pace = pace_power_allows(p);
        if (pace == p.pace_now) continue;
        const bool first = p.pace_from == 0 && p.pace_now == 0 && pit_tonnes_ == p.pace_tonnes && now == p.starts;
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
        if (!e.text.empty()) events.push_back(std::move(e));
    }
}

void World::integrate(GameSeconds from, GameSeconds to, std::vector<Event>& events) {
    const GameSeconds dt = to - from;
    if (dt <= 0) return;
    const Flows f = flows();
    auto per = [&](i64 per_year) { return mul_div(per_year, dt, kYear); }; // tonnes a year over dt
    auto gj = [&](i64 watts) { return mul_div(watts, dt, 1'000'000'000); };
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
    site_.energy_mwh += mul_div(f.demand_w, dt, 3'600'000'000);
    if (f.demand_w > 0 && !site_.fuel_spent) {
        const i64 fuel = mul_div(f.demand_w, dt * civic::kUraniumTonnesPerGWYear, 1'000'000'000 * kYear);
        site_.fuel_t += draw_legacy(Material::Uranium, fuel);
        if (legacy_total(Material::Uranium) == 0) {
            site_.fuel_spent = true;
            events.push_back({to, EventKind::Warning, -1, "The legacy uranium is spent: the old grid can give the First Centre nothing more"});
        }
    }

    // heat: to the air, the sea, the rock, and the rock's spreading to the rock beyond
    site_.heat_air_gj += gj(f.to_air_w);
    site_.heat_sea_gj += gj(f.to_sea_w);
    site_.ocean_heat_gj += gj(f.to_sea_w);
    const i64 into_rock = gj(f.to_rock_w);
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

    // the crew's waste: the jars, and what the recycling centre recovers (or all of it, to be placed)
    const i64 jars = per(f.crew * 120) / 1000;
    yard[civic::index(Material::Organics)] += jars;
    site_.jars_t += jars;
    struct Stream { Material m; i64 kg; i64 recovered_pct; };
    static constexpr Stream kStreams[] = {{Material::Steel, 25, 95}, {Material::Aluminium, 5, 95},
                                          {Material::Glass, 30, 90}, {Material::Polymers, 40, 60}};
    for (const Stream& st : kStreams) {
        const i64 t = per(f.crew * st.kg) / 1000;
        const i64 back = f.recycling > 0 ? t * st.recovered_pct / 100 : 0;
        yard[civic::index(st.m)] += back;
        yard[civic::index(Material::Waste)] += t - back;
        site_.recovered_t += back;
    }
    // the compost printers: the jars, each tonne mixed with a tonne of topsoil while there is any
    i64& organics = yard[civic::index(Material::Organics)];
    const i64 used = std::min(organics, per(f.printing_tpy));
    i64& topsoil = yard[civic::index(Material::Topsoil)];
    const i64 soil = std::min(topsoil, used);
    organics -= used;
    topsoil -= soil;
    yard[civic::index(Material::Compost)] += used + soil;
    site_.compost_t += used + soil;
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
                say(now, no ? EventKind::Warning : EventKind::Notice,
                    name + ": " + (p.outcome == civic::Recommendation::Approve  ? "approved"
                                   : p.outcome == civic::Recommendation::Amend ? "approved with conditions"
                                                                               : civic::stage_name(p.stage)));
                break;
            }
            case Stage::Scheduled:
                p.stage = Stage::Construction;
                if (p.kind == Work::Pit) {
                    site_.pit_radius_m = std::max(site_.pit_radius_m, p.work.radius_m);
                    p.pace_from = now;
                    p.pace_tonnes = pit_tonnes_;
                    p.pace_now = 0;
                    say(now, EventKind::Notice, "The First Centre: the first blast");
                } else {
                    for (usize m = 0; m < civic::kMaterialCount; ++m) take(static_cast<Material>(m), info.bill[m]);
                    say(now, EventKind::Notice, name + ": the work begins");
                }
                break;
            case Stage::Construction: {
                if (p.kind == Work::Pit) pit_tonnes_ = std::max(pit_tonnes_, p.target_tonnes);
                else site_.yard[civic::index(Material::Aggregate)] += info.spoil_t;
                p.finished = now;
                p.stage = Stage::InService;
                const std::vector<u8> gained = civic::settle_standing(p, standing_);
                std::string text = p.kind == Work::Pit ? "The First Centre's pit is dug to " + group_thousands(p.work.depth_m) + " m"
                                                       : name + ": in service";
                for (u8 t : gained) text += "; " + std::string(civic::teams()[t].name) + "'s estimate was closest";
                say(now, EventKind::Notice, text);
                break;
            }
            default: break;
            }
        }
        repace(now, events);
    }
    integrate(now, end, events);
}

u64 World::state_hash() const {
    Hasher h;
    h.add(seed_.value).add(time_).add(steps_).add(static_cast<u64>(regions_.size()));
    for (const Region& r : regions_) h.add(r.population).add(r.capacity).add(r.growth_per_year.raw());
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
    return h.digest();
}

} // namespace ucbid::sim
