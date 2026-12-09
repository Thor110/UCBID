#include "sim/world.hpp"

#include "core/random.hpp"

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

u64 World::state_hash() const {
    Hasher h;
    h.add(seed_.value).add(time_).add(steps_).add(static_cast<u64>(regions_.size()));
    for (const Region& r : regions_) h.add(r.population).add(r.capacity).add(r.growth_per_year.raw());
    return h.digest();
}

} // namespace ucbid::sim
