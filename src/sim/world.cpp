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

u32 World::propose(const civic::PitDraft& d, const civic::PitFacts& f) {
    if (open_proposal()) return 0;
    if (d.radius_m < 500 || d.radius_m > 20000 || d.depth_m < 50 || d.depth_m > 5000 || d.overall_deg < 20 ||
        d.overall_deg > 70 || d.pace_tpy <= 0 || f.tonnes <= 0 || f.tonnes_by_100m.empty())
        return 0;
    const i32 floor = pit_floor_m();
    if (d.depth_m <= floor) return 0; // a deepening must go deeper
    civic::Proposal p;
    p.from_depth_m = floor;
    p.id = static_cast<u32>(proposals_.size() + 1);
    p.draft = d;
    p.facts = f;
    p.work = d;
    p.proposed = time_;
    p.assessed = time_ + civic::assessment_time(f);
    p.decided = p.assessed + civic::kDeliberation;
    p.starts = p.decided + civic::kMobilisation; // (set again at the decision)
    proposals_.push_back(std::move(p));
    return proposals_.back().id;
}

bool World::withdraw(u32 id) {
    if (id == 0 || id > proposals_.size()) return false;
    civic::Proposal& p = proposals_[id - 1];
    if (!civic::stage_open(p.stage)) return false;
    p.stage = civic::Stage::Withdrawn;
    p.finished = time_;
    return true;
}

const civic::Proposal* World::proposal(u32 id) const {
    return id == 0 || id > proposals_.size() ? nullptr : &proposals_[id - 1];
}

i32 World::pit_floor_m() const {
    i32 floor = 0;
    for (const civic::Proposal& p : proposals_)
        if (p.stage == civic::Stage::InService) floor = std::max(floor, p.work.depth_m);
    return floor;
}

const civic::Proposal* World::open_proposal() const {
    for (const civic::Proposal& p : proposals_)
        if (civic::stage_open(p.stage)) return &p;
    return nullptr;
}

void World::advance_works(GameSeconds end, std::vector<Event>& events) {
    using civic::Stage;
    auto say = [&](GameSeconds at, EventKind kind, std::string text) {
        Event e;
        e.time = at;
        e.kind = kind;
        e.region = -1;
        e.text = std::move(text);
        events.push_back(std::move(e));
    };
    for (civic::Proposal& p : proposals_) {
        const std::string name = "Proposal " + std::to_string(p.id) + " (the First Centre)";
        for (bool moved = true; moved;) {
            moved = false;
            switch (p.stage) {
            case Stage::Assessment:
                if (p.assessed <= end) {
                    p.assessments = civic::assess(p, seed_);
                    p.stage = Stage::Deliberation;
                    say(p.assessed, EventKind::Notice, name + ": the teams have assessed it");
                    moved = true;
                }
                break;
            case Stage::Deliberation:
                if (p.decided <= end) {
                    civic::decide(p, standing_);
                    const bool no = p.stage != Stage::Scheduled;
                    say(p.decided, no ? EventKind::Warning : EventKind::Notice,
                        name + ": " + (p.outcome == civic::Recommendation::Approve  ? "approved"
                                       : p.outcome == civic::Recommendation::Amend ? "approved with conditions"
                                                                                   : civic::stage_name(p.stage)));
                    moved = true;
                }
                break;
            case Stage::Scheduled:
                if (p.starts <= end) {
                    p.stage = Stage::Construction;
                    p.start_tonnes = pit_tonnes_;
                    say(p.starts, EventKind::Notice, "The First Centre: the first blast");
                    moved = true;
                }
                break;
            case Stage::Construction: {
                // dug at the pace from the first blast, worked out from then: the same however the
                // time is stepped, and done at the exact second the last tonne is out
                const GameSeconds done = p.next_time();
                if (done <= end) {
                    pit_tonnes_ = std::max(pit_tonnes_, p.target_tonnes);
                    p.finished = done;
                    p.stage = Stage::InService;
                    const std::vector<u8> gained = civic::settle_standing(p, standing_);
                    std::string text = "The First Centre's pit is dug to " + group_thousands(p.work.depth_m) + " m";
                    for (u8 t : gained) text += "; " + std::string(civic::pit_teams()[t].name) + "'s estimate was closest";
                    say(p.finished, EventKind::Notice, text);
                } else {
                    pit_tonnes_ = p.start_tonnes + civic::dug_in(end - p.starts, p.work.pace_tpy);
                }
                break;
            }
            default: break;
            }
        }
    }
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
        h.add(static_cast<u64>(p.id)).add(u64{static_cast<u8>(p.stage)}).add(u64{static_cast<u8>(p.outcome)});
        h.add(p.proposed).add(p.assessed).add(p.decided).add(p.starts).add(p.finished);
        for (const civic::PitDraft* d : {&p.draft, &p.work})
            h.add(static_cast<i64>(d->radius_m)).add(static_cast<i64>(d->depth_m)).add(static_cast<i64>(d->overall_deg)).add(d->pace_tpy);
        h.add(p.facts.tonnes).add(p.target_tonnes).add(p.start_tonnes).add(static_cast<i64>(p.from_depth_m));
        for (const civic::Assessment& a : p.assessments)
            h.add(u64{a.team}).add(u64{static_cast<u8>(a.recommendation)}).add(a.tonnes).add(static_cast<i64>(a.risk));
    }
    return h.digest();
}

} // namespace ucbid::sim
