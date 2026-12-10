#include "sim/world.hpp"

#include "sim/dividend.hpp"
#include "sim/relief.hpp"

#include "core/random.hpp"

#include <algorithm>

namespace ucbid::sim {

namespace {
std::string au_text(i64 micro_au) { // "1.023094 AU"
    std::string frac = std::to_string(micro_au % 1'000'000);
    while (frac.size() < 6) frac.insert(frac.begin(), '0');
    return std::to_string(micro_au / 1'000'000) + "." + frac + " AU";
}
} // namespace

namespace {
// In a step longer than this, the local hazards' events before its last century are only counted: the
// region has had time to recover from them (it closes most of its gap to what it can carry in that
// time), so only the last century's are taken from its people.
constexpr i64 kRecoverYears = 100;
constexpr usize kDisastersKept = 64;

std::string region_name(i32 r) { return "region " + std::to_string(r); }

std::string lost_text(i64 n) {
    if (n >= 10'000'000) return std::to_string(n / 1'000'000) + " million";
    if (n >= 1'000'000) return std::to_string(n / 1'000'000) + "." + std::to_string(n % 1'000'000 / 100'000) + " million";
    return group_thousands(n);
}

std::string capitalised(std::string s) {
    if (!s.empty() && s[0] >= 'a' && s[0] <= 'z') s[0] = static_cast<char>(s[0] - 'a' + 'A');
    return s;
}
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
        g.profile = region_profile(seed, r);
        g.development_start = g.profile.development;
        g.tfr_milli = tfr_at(g.profile.development, 0);
        g.life_tenths = life_expectancy_for(g.profile.development);
    }
    w.sea_ = sea_scenario(seed);
    w.research_started_.fill(-1);
    w.research_ready_.fill(-1);
    // whether the elevator's cable can be made at all: an open question (§22), so the seed decides; a
    // little better than even
    w.cable_possible_ = Rng(seed.child("cable")).between(0, 99) < 55;
    w.sea_noted_mm_ = w.sea_.start_mm / 500 * 500;
    for (Region& g : w.regions_) {
        g.sea_permille = sea_lost_permille(g.profile, w.sea_.start_mm);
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
    for (const Region& r : regions_) total += r.population + r.relief;
    return total;
}

void World::step(GameSeconds dt, std::vector<Event>& events, JobSystem* jobs) {
    if (dt <= 0 || ending_ != Ending::None) return;
    dt = std::min(dt, horizon_ - time_); // the game ends at the horizon, not past it
    if (dt <= 0) return;
    const Fixed years = Fixed::ratio(dt, kYear);
    const Seed step_seed = seed_.child("step").child(steps_);
    std::vector<std::vector<Event>> found(regions_.size());
    std::vector<std::array<i64, kHazards>> hazard_lost(regions_.size());
    std::vector<std::vector<Disaster>> struck(regions_.size());
    const Fixed recent = min(years, Fixed::from_int(kRecoverYears));
    const bool warned = researched(civic::Effect::Warnings); // warnings everywhere take a fifth off

    auto one = [&](usize i) {
        Region& g = regions_[i];
        // its demography (sim/demography.hpp): development rises, fertility follows it down and comes
        // back towards replacement, lives lengthen; the people grow or shrink towards where they settle
        g.profile.development = development_after(g.development_start, time_ + dt);
        g.tfr_milli = tfr_at(g.profile.development, time_ + dt);
        g.life_tenths = life_expectancy_for(g.profile.development);
        const i64 was = g.population;
        g.population = people_after(was, g.capacity, g.growth_per_year, g.tfr_milli, years);
        g.cohorts.advance(time_, time_ + dt, was, g.population);

        // the local hazards (sim/hazards.hpp): those before the step's last century only counted
        Rng rng(step_seed.child(static_cast<u64>(i)));
        auto& lost = hazard_lost[i];
        lost.fill(0);
        if (years > recent)
            for (const Struck& s : strike_local(g.profile, g.population, years - recent, rng))
                lost[static_cast<usize>(s.hazard)] += warned ? s.deaths * 4 / 5 : s.deaths;
        for (Struck s : strike_local(g.profile, g.population, recent, rng)) {
            if (warned) {
                s.saved += s.largest / 5;
                s.largest -= s.largest / 5;
                s.deaths -= s.deaths / 5;
            }
            const i64 people = std::min(s.deaths, g.population);
            g.cohorts.take(people, g.population); // of every age
            g.population -= people;
            lost[static_cast<usize>(s.hazard)] += people;
            if (s.largest < 1000) continue; // the small ones are counted, not told
            struck[i].push_back({time_ + dt, s.hazard, static_cast<i32>(i), people, s.saved});
            Event e;
            e.time = time_ + dt;
            // critical past a fiftieth of the region; a warning past a five-hundredth (and 50,000)
            e.kind = s.largest * 50 >= g.population + people   ? EventKind::Critical
                     : s.largest >= std::max<i64>(50'000, (g.population + people) / 500) ? EventKind::Warning
                                                                                       : EventKind::Notice;
            e.region = static_cast<i32>(i);
            e.text = capitalised(hazard_single(s.hazard)) + " in " + region_name(static_cast<i32>(i)) + ": " + lost_text(s.largest) + " lost";
            if (s.saved >= 100) e.text += "; the warnings saved about " + lost_text(s.saved / 100 * 100);
            if (s.events > 1 && people > s.largest) e.text += " (" + lost_text(people) + " in all this time)";
            found[i].push_back(std::move(e));
        }
    };
    if (jobs) jobs->parallel_for(regions_.size(), one);
    else
        for (usize i = 0; i < regions_.size(); ++i) one(i);

    for (auto& list : found)
        for (auto& e : list) events.push_back(std::move(e));
    for (const auto& lost : hazard_lost)
        for (usize h = 0; h < kHazards; ++h) {
            hazard_lost_[h] += lost[h];
            lost_[static_cast<usize>(Loss::Disasters)] += lost[h];
        }
    for (const auto& list : struck)
        for (const Disaster& d : list) note_disaster(d);
    for (Region& g : regions_) g.relief_cohorts.advance(time_, time_ + dt, g.relief, g.relief);
    reckon_relief(time_, time_ + dt, events);
    reckon_training(dt);
    site_.cohorts.advance(time_, time_ + dt, site_.residents, site_.residents);
    advance_works(time_ + dt, events);
    const GameSeconds from = time_;
    time_ += dt;
    ++steps_;
    reckon_sea(events);
    reckon_research(from, events);
    reckon_threats(from, events);
    reckon_programme(from, events);
    reckon_horizon(from, events);
    if (ending_ == Ending::None) reckon_meeting(events);
}

i64 World::deep_food_w() const {
    return sim::deep_food_w(researched(civic::Effect::BetterLeds), researched(civic::Effect::Electrosynthetic));
}

bool World::researched(civic::Effect e) const {
    for (usize i = 0; i < civic::kTopics; ++i)
        if (civic::topics()[i].effect == e && research_ready(static_cast<u8>(i))) {
            return e != civic::Effect::Cable || cable_possible_;
        }
    return false;
}

i64 World::researchers() const { return civic::researchers(total_population() + site_.residents, trust_.committee[civic::kResearch]); }

bool World::research_open(u8 topic, GameSeconds at) const {
    if (topic >= civic::kTopics) return false;
    for (u8 n : civic::topics()[topic].needs)
        if (n != civic::kNone && (research_ready_[n] < 0 || research_ready_[n] > at)) return false;
    return true;
}

u8 World::research_at(GameSeconds t) const {
    auto open = [&](u8 i) { return research_done_[i] < civic::topics()[i].cost_ry * 1000 && research_open(i, t); };
    if (research_pick_ != civic::kNone && open(research_pick_)) return research_pick_;
    for (u8 i = 0; i < civic::kTopics; ++i)
        if (open(i)) return i;
    return civic::kNone;
}

u8 World::research_now() const { return research_at(time_); }

bool World::choose_research(u8 topic) {
    if (topic >= civic::kTopics || ending_ != Ending::None) return false;
    if (research_done_[topic] >= civic::topics()[topic].cost_ry * 1000) return false;
    research_pick_ = topic;
    return true;
}

void World::reckon_research(GameSeconds from, std::vector<Event>& events) {
    const i64 per_year = researchers() * 1000; // thousandths of a researcher-year, a year
    GameSeconds t = from;
    // the work: topic after topic, the researchers moving on as each one's work is done
    while (t < time_ && per_year > 0) {
        const u8 i = research_at(t);
        if (i == civic::kNone) break;
        const civic::Topic& tp = civic::topics()[i];
        if (research_started_[i] < 0) research_started_[i] = t;
        const i64 need = tp.cost_ry * 1000 - research_done_[i];
        const GameSeconds takes = mul_div(need, kYear, per_year) + 1;
        if (t + takes <= time_) {
            research_done_[i] = tp.cost_ry * 1000;
            t += takes;
            research_ready_[i] = std::max(t, research_started_[i] + tp.least_years * kYear);
            if (research_pick_ == i) research_pick_ = civic::kNone;
        } else {
            research_done_[i] += mul_div(per_year, time_ - t, kYear);
            t = time_;
        }
    }
    // what became ready in the step
    for (usize i = 0; i < civic::kTopics; ++i) {
        const GameSeconds r = research_ready_[i];
        if (r < 0 || r <= from || r > time_) continue;
        const civic::Topic& tp = civic::topics()[i];
        std::string text = "Research: " + std::string(tp.name) + " is ready (" + civic::grounding_name(tp.grounding) + "): " + std::string(tp.what);
        if (tp.effect == civic::Effect::Cable && !cable_possible_)
            text = "Research: the space elevator's cable cannot be made in bulk. The nanotubes' strength does not survive "
                   "their length; the line ends here";
        events.push_back({r, EventKind::Notice, -1, std::move(text)});
    }
}

i32 World::next_deposit(civic::Material metal) const {
    const std::vector<Deposit> all = deposits();
    i32 best = -1;
    i64 best_left = 0;
    for (usize d = 0; d < all.size(); ++d) {
        if (all[d].metal != metal) continue;
        bool worked = false;
        for (const Mine& m : mines_) worked = worked || m.deposit == static_cast<i32>(d);
        if (worked) continue;
        const i64 left = all[d].ore_t - (d < mined_.size() ? mined_[d] : 0);
        if (left <= 0) continue;
        const i64 metal_left = mul_div(left, all[d].grade_ppm, 1'000'000);
        if (metal_left > best_left) best_left = metal_left, best = static_cast<i32>(d);
    }
    return best;
}

void World::open_mine(u32 proposal, GameSeconds now, std::vector<Event>& events) {
    // the metal with the fewest mines, in the order of kMinedMetals
    civic::Material metal = kMinedMetals[0];
    usize fewest = SIZE_MAX;
    for (civic::Material m : kMinedMetals) {
        usize n = 0;
        for (const Mine& x : mines_) n += x.metal == m;
        if (n < fewest) fewest = n, metal = m;
    }
    Mine m;
    m.proposal = proposal;
    m.metal = metal;
    m.deposit = next_deposit(metal);
    if (mined_.size() < deposits().size()) mined_.resize(deposits().size(), 0);
    mines_.push_back(m);
    const std::string what(civic::material_info(metal).name);
    if (m.deposit >= 0) {
        const Deposit d = deposits()[static_cast<usize>(m.deposit)];
        events.push_back({now, EventKind::Notice, -1,
                          "The mine opens on a " + std::string(d.kind) + " deposit " + std::to_string(d.distance_km) + " km away, for " + what +
                              ": " + group_thousands(contained_t(d) / 1000) + " thousand t of it in the ground"});
    } else {
        events.push_back({now, EventKind::Notice, -1, "The mine works the common rock for " + what + ": there is no richer ore of it near"});
    }
}

i64 World::mines_w() const {
    i64 w = 0;
    const std::vector<Deposit> all = mines_.empty() ? std::vector<Deposit>{} : deposits();
    for (const Mine& m : mines_) {
        const i64 grade = m.deposit >= 0 ? all[static_cast<usize>(m.deposit)].grade_ppm : crustal_ppm(m.metal);
        w += mine_power_w(grade, m.metal);
    }
    return w;
}

void World::work_mines(GameSeconds from, GameSeconds to, i64 share, std::vector<Event>& events) {
    if (mines_.empty() || to <= from || share <= 0) return;
    const std::vector<Deposit> all = deposits();
    if (mined_.size() < all.size()) mined_.resize(all.size(), 0);
    auto flow = [&](i64 rate, i64 unit, i64& rem) { // rate * dt / unit, the rest carried
        U128 n = mul_u64(static_cast<u64>(rate), static_cast<u64>(to - from));
        n.lo += static_cast<u64>(rem);
        if (n.lo < static_cast<u64>(rem)) ++n.hi;
        u64 r = 0;
        const u64 q = div_u128(n, static_cast<u64>(unit), &r);
        rem = static_cast<i64>(r);
        return static_cast<i64>(q);
    };
    for (Mine& m : mines_) {
        i64 ore = flow(mul_div(kMineOreTpy, share, 1000), kYear, m.ore_rem);
        while (ore > 0) {
            const i64 grade = m.deposit >= 0 ? all[static_cast<usize>(m.deposit)].grade_ppm : crustal_ppm(m.metal);
            i64 take_ore = ore;
            if (m.deposit >= 0) take_ore = std::min(ore, all[static_cast<usize>(m.deposit)].ore_t - mined_[static_cast<usize>(m.deposit)]);
            const U128 got = mul_u64(static_cast<u64>(take_ore), static_cast<u64>(grade * kMineRecoveryPct));
            U128 sum = got;
            sum.lo += static_cast<u64>(m.metal_rem);
            if (sum.lo < static_cast<u64>(m.metal_rem)) ++sum.hi;
            u64 r = 0;
            const i64 metal = static_cast<i64>(div_u128(sum, 100'000'000, &r));
            m.metal_rem = static_cast<i64>(r);
            site_.yard[civic::index(m.metal)] += metal;
            site_.yard[civic::index(civic::Material::Aggregate)] += (take_ore - metal) * kWasteToAggregatePct / 100;
            ore -= take_ore;
            if (m.deposit < 0) break;
            mined_[static_cast<usize>(m.deposit)] += take_ore;
            if (mined_[static_cast<usize>(m.deposit)] >= all[static_cast<usize>(m.deposit)].ore_t) {
                const Deposit& done = all[static_cast<usize>(m.deposit)];
                m.deposit = -1;
                m.deposit = next_deposit(m.metal);
                events.push_back({to, EventKind::Notice, -1,
                                  "The " + std::string(done.kind) + " deposit is worked out: the mine moves on to " +
                                      (m.deposit >= 0 ? "another, " + std::to_string(all[static_cast<usize>(m.deposit)].distance_km) + " km away"
                                                      : std::string("the common rock, a far poorer ore"))});
            }
        }
    }
}

civic::Tonnes World::upkeep_tpy() const {
    // a work's renewals begin once its first life is over: from then, its renewal bill over its life, a year
    civic::Tonnes t{};
    const i64 fresh = upkeep_new_permille(works_count(civic::Work::Recycling) > 0, researched(civic::Effect::Recycling));
    for (const civic::Proposal& p : proposals_) {
        if (p.stage != civic::Stage::InService || p.kind == civic::Work::Pit) continue;
        const i32 life = service_life_years(p.kind);
        if (life <= 0 || time_ < p.finished + life * kYear) continue;
        for (usize m = 0; m < civic::kMaterialCount; ++m) t[m] += p.at.bill[m] * kRenewalPct / 100 * fresh / 1000 / life;
    }
    return t;
}

i64 World::condition_permille() const {
    const civic::Tonnes rate = upkeep_tpy();
    i64 owed = 0, yearly = 0;
    for (usize m = 0; m < civic::kMaterialCount; ++m) owed += upkeep_debt_[m], yearly += rate[m];
    if (owed <= 0) return 1000;
    if (yearly <= 0) return 1000;
    return std::max<i64>(0, 1000 - mul_div(owed, 1000, yearly * 10)); // nothing left at ten years owed
}

void World::keep_up(GameSeconds from, GameSeconds to, std::vector<Event>& events) {
    if (to <= from) return;
    // what fell due over [from, to]: each work's rate over the part of it after its first life, summed
    // exactly, so the totals do not depend on the steps
    const i64 fresh = upkeep_new_permille(works_count(civic::Work::Recycling) > 0, researched(civic::Effect::Recycling));
    std::array<U128, civic::kMaterialCount> due{};
    for (const civic::Proposal& p : proposals_) {
        if (p.stage != civic::Stage::InService || p.kind == civic::Work::Pit) continue;
        const i32 life = service_life_years(p.kind);
        if (life <= 0) continue;
        const GameSeconds begins = std::max(from, p.finished + life * kYear);
        if (begins >= to) continue;
        for (usize m = 0; m < civic::kMaterialCount; ++m) {
            const i64 rate = p.at.bill[m] * kRenewalPct / 100 * fresh / 1000 / life;
            if (rate <= 0) continue;
            const U128 add = mul_u64(static_cast<u64>(rate), static_cast<u64>(to - begins));
            const u64 lo = due[m].lo + add.lo;
            due[m].hi += add.hi + (lo < due[m].lo ? 1 : 0);
            due[m].lo = lo;
        }
    }
    civic::Tonnes rate{};
    for (usize m = 0; m < civic::kMaterialCount; ++m) rate[m] = (due[m].lo != 0 || due[m].hi != 0) ? 1 : 0;
    i64 short_now = 0;
    for (usize m = 0; m < civic::kMaterialCount; ++m) {
        if (rate[m] <= 0 && upkeep_debt_[m] <= 0) continue;
        U128 n = due[m];
        n.lo += static_cast<u64>(upkeep_carry_[m]);
        if (n.lo < static_cast<u64>(upkeep_carry_[m])) ++n.hi;
        u64 r = 0;
        const i64 want = static_cast<i64>(div_u128(n, static_cast<u64>(kYear), &r)) + upkeep_debt_[m];
        upkeep_carry_[m] = static_cast<i64>(r);
        // from the yard, then the old cities' stock; what neither has is owed
        const auto mat = static_cast<civic::Material>(m);
        i64& yard = site_.yard[m];
        const i64 from_yard = std::min(yard, want);
        yard -= from_yard;
        const i64 got = from_yard + draw_legacy(mat, want - from_yard);
        upkeep_debt_[m] = want - got;
        short_now += upkeep_debt_[m];
    }
    if (short_now > 0 && !upkeep_warned_) {
        upkeep_warned_ = true;
        site_.next_reckoning = to;
        events.push_back({to, EventKind::Warning, -1,
                          "The works' upkeep cannot all be found: " + group_thousands(short_now) +
                              " t owed, and the works wear as it grows. A mine would make it good"});
    } else if (short_now == 0) {
        upkeep_warned_ = false;
    }
}

void World::note_disaster(const Disaster& d) {
    disasters_.push_back(d);
    if (disasters_.size() > kDisastersKept) disasters_.erase(disasters_.begin());
}

void World::reckon_sea(std::vector<Event>& events) {
    const i64 rise = sea_rise_mm();
    for (Region& g : regions_) {
        const i64 now = sea_lost_permille(g.profile, rise);
        if (now <= g.sea_permille || now >= 1000) continue;
        g.capacity = mul_div(g.capacity, 1000 - now, 1000 - g.sea_permille); // the coast given up, its people moved inland
        g.sea_permille = now;
    }
    if (rise >= sea_noted_mm_ + 500) {
        sea_noted_mm_ = rise / 500 * 500;
        events.push_back({time_, EventKind::Notice, -1,
                          "The sea stands " + std::to_string(sea_noted_mm_ / 1000) + "." + std::to_string(sea_noted_mm_ % 1000 / 100) +
                              " m above 2000's level: more of the low coasts are given up, and their people move inland"});
    }
}

void World::reckon_threats(GameSeconds from, std::vector<Event>& events) {
    const GameSeconds to = time_, span = to - from;
    if (span <= 0) return;
    const GameSeconds window = std::min<GameSeconds>(span, kRecoverYears * kYear);
    Rng rng(seed_.child("threats").child(steps_));
    const i64 people = total_population();
    const i64 per_region = regions_.empty() ? 0 : people / static_cast<i64>(regions_.size());
    const auto& classes = global_classes();
    for (usize ci = 0; ci < classes.size(); ++ci) {
        const GlobalClass& c = classes[ci];
        // before the window: counted, the world recovered
        if (span > window) {
            const i64 n = poisson(rng, Fixed::ratio(mul_div(c.per_gyr, span - window, kYear), 1'000'000'000));
            i64 hit = 0;
            for (i64 k = 0; k < std::min<i64>(n, 64); ++k)
                if (rng.between(0, 99) >= c.deflect_pct && rng.between(0, 99) < std::max(c.hit_pct, c.world_hi_ppm > 0 ? 100 : 0)) ++hit;
            if (n > 64) hit += mul_div(n - 64, (100 - c.deflect_pct) * std::max(c.hit_pct, c.world_hi_ppm > 0 ? 100 : 0), 10'000);
            if (hit > 0) {
                const i64 each = mul_div(people, log_uniform_mean(std::max<i64>(c.world_lo_ppm, 1), std::max(c.world_hi_ppm, c.world_lo_ppm + 1)), 1'000'000) * (c.world_hi_ppm > 0) +
                                 mul_div(per_region, log_uniform_mean(std::max<i64>(c.region_lo_ppm, 1), std::max(c.region_hi_ppm, c.region_lo_ppm + 1)), 1'000'000) * (c.region_hi_ppm > 0);
                const i64 dead = each * hit;
                hazard_lost_[static_cast<usize>(c.hazard)] += dead;
                lost_[static_cast<usize>(Loss::Disasters)] += dead;
                if (c.world_lo_ppm >= 10'000)
                    events.push_back({to, EventKind::Notice, -1,
                                      "In the time passed: " + group_thousands(hit) + " × " + c.what + ", about " + lost_text(dead) +
                                          " lost in all; the surface recovered from each"});
            }
        }
        // in the window: each its own threat, detected and coming
        const i64 n = std::min<i64>(64, poisson(rng, Fixed::ratio(mul_div(c.per_gyr, window, kYear), 1'000'000'000)));
        for (i64 k = 0; k < n; ++k) {
            Threat t;
            t.hazard = c.hazard;
            t.cls = static_cast<u8>(ci);
            t.size = c.size;
            t.detected = to - window + rng.between(1, window);
            t.strikes = t.detected + rng.between(c.lead_lo_days, c.lead_hi_days) * kDay;
            const bool hits_people = rng.between(0, 99) < c.hit_pct;
            if (c.world_hi_ppm == 0 && !hits_people) continue; // it falls where no one lives
            if (hits_people && !regions_.empty()) {
                // where it strikes: a region, by its share of the land (as many as there are, alike)
                t.region = static_cast<i32>(rng.between(0, static_cast<i64>(regions_.size()) - 1));
                t.region_ppm = log_uniform(rng, std::max<i64>(c.region_lo_ppm, 1), std::max(c.region_hi_ppm, c.region_lo_ppm + 1));
            }
            if (c.world_hi_ppm > 0) t.world_ppm = log_uniform(rng, std::max<i64>(c.world_lo_ppm, 1), c.world_hi_ppm);
            const i32 deflect = c.deflect_pct > 0 && researched(civic::Effect::PlanetaryDefence) ? std::min(95, c.deflect_pct + 15) : c.deflect_pct;
            t.turned_away = deflect > 0 && t.strikes - t.detected >= 5 * kYear && rng.between(0, 99) < deflect;
            if (t.strikes > t.detected) {
                const i64 days = (t.strikes - t.detected) / kDay;
                const std::string when = days >= 730 ? group_thousands(days / 365) + " years"
                                         : days >= 60 ? group_thousands(days / 30) + " months"
                                                      : group_thousands(std::max<i64>(days, 1)) + " days";
                std::string text;
                if (t.hazard == Hazard::Pandemic)
                    text = "A new disease is spreading: " + std::string(c.what) + ", expected to peak in " + when;
                else if (t.hazard == Hazard::Eruption)
                    text = "Unrest under " + (t.region >= 0 ? region_name(t.region) : std::string("a volcano")) + ": " + c.what + " is coming, perhaps in " + when;
                else
                    text = "Found: " + std::string(c.what) + " on course to strike " + (t.region >= 0 ? region_name(t.region) : std::string("the Earth")) +
                           " in " + when + (c.deflect_pct > 0 && days >= 5 * 365 ? "; the effort to turn it aside begins" : "");
                const bool grave = t.world_ppm >= 10'000 || t.region_ppm >= 100'000;
                events.push_back({t.detected, grave ? EventKind::Warning : EventKind::Notice, t.region, std::move(text)});
            }
            threats_.push_back(t);
        }
    }
    std::stable_sort(threats_.begin(), threats_.end(), [](const Threat& a, const Threat& b) { return a.strikes < b.strikes; });
    usize done = 0;
    while (done < threats_.size() && threats_[done].strikes <= to) strike(threats_[done++], events);
    threats_.erase(threats_.begin(), threats_.begin() + static_cast<std::ptrdiff_t>(done));
}

void World::strike(const Threat& t, std::vector<Event>& events) {
    const GlobalClass& c = global_classes()[t.cls];
    if (t.turned_away) {
        events.push_back({t.strikes, EventKind::Notice, -1, capitalised(c.what) + ", turned aside years ago, passes the Earth by"});
        return;
    }
    i64 total = 0;
    const i64 before = total_population() + site_.residents;
    for (usize r = 0; r < regions_.size(); ++r) {
        Region& g = regions_[r];
        const RegionProfile& p = g.profile;
        // who suffers most of the world's share: the less developed (food stores, medicine), and, for a
        // disease, the crowded towns
        i64 mod = std::clamp<i64>((1000 - p.development) * 2, 100, 1300);
        if (t.hazard == Hazard::Pandemic) mod = mod * (700 + p.urban_pct * 5) / 1000;
        i64 ppm = mul_div(t.world_ppm, mod, 1000);
        if (t.hazard == Hazard::Pandemic && researched(civic::Effect::PandemicPrep)) ppm /= 2; // vaccines in a hundred days
        if (static_cast<i32>(r) == t.region) ppm += t.region_ppm;
        ppm = std::min<i64>(ppm, 1'000'000);
        // in the relief cities, as in a developed place
        if (g.relief > 0) {
            i64 rppm = mul_div(t.world_ppm, t.hazard == Hazard::Pandemic ? 700 : 100, 1000);
            if (t.hazard == Hazard::Pandemic && researched(civic::Effect::PandemicPrep)) rppm /= 2;
            const i64 rdead = mul_div(g.relief, std::min<i64>(rppm, 1'000'000), 1'000'000);
            g.relief_cohorts.take(rdead, g.relief);
            g.relief -= rdead;
            total += rdead;
        }
        const i64 dead = mul_div(g.population, ppm, 1'000'000);
        if (dead <= 0) continue;
        g.cohorts.take(dead, g.population);
        g.population -= dead;
        total += dead;
    }
    // the First Centre: below ground, it rides out what falls from the sky and the ash; and it shuts its
    // doors to a disease (its arrivals screened, its air its own), so none of it reaches its people
    hazard_lost_[static_cast<usize>(t.hazard)] += total;
    lost_[static_cast<usize>(Loss::Disasters)] += total;
    note_disaster({t.strikes, t.hazard, t.region, total, 0});
    std::string text = t.hazard == Hazard::Pandemic ? capitalised(c.what) + " peaks and passes"
                       : t.region >= 0             ? capitalised(c.what) + " strikes " + region_name(t.region)
                                                   : capitalised(c.what) + " strikes";
    text += ": " + lost_text(total) + " lost";
    if (t.hazard == Hazard::Impact && t.size >= 1000) text += "; the dust darkens the sky for years, and harvests fail";
    if (t.hazard == Hazard::Eruption && t.size >= 8) text += "; a volcanic winter follows";
    if (t.hazard == Hazard::Sky) text += "; the ozone is stripped, and the sunlight burns";
    const EventKind kind = total * 100 >= before ? EventKind::Critical : total >= 100'000 ? EventKind::Warning : EventKind::Notice;
    events.push_back({t.strikes, kind, t.region, std::move(text)});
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
    judge_motions(events);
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
    if (ending_ == Ending::None) table_motion(terms, m.support_pct, events);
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
    while (ending_ == Ending::None && stages_passed_ < end_stages().size() && stage_due(stages_passed_)) {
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
            // the relief cities are at the surface too
            const i64 r = g.relief - g.relief * st.surface_left_pct / 100;
            g.relief_cohorts.take(r, g.relief);
            g.relief -= r;
            gone += r;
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
    } else if (time_ >= horizon_ && ending_ == Ending::None) {
        if (kick_ums_ > 0 && aim_ == olap::Aim::Widen && stages_passed_ == 0) {
            // the Widened Orbit (§15.5): the surface still green at the horizon, and staying so
            end_with(Ending::WidenedOrbit,
                     "The horizon, and the planet still green: " + std::to_string(passes_) +
                         " asteroid passes have widened its orbit to " + au_text(orbit().a_micro_au) +
                         ", and its sunlight is what it was. The Widened Orbit: no one need be lost to the star",
                     events);
            return;
        }
        lost_[static_cast<usize>(Loss::Stayed)] += total_population();
        ending_ = sustained_people() > 0 ? Ending::LongWait : Ending::Lost;
    }
    if (ending_ != Ending::None && ended_at_ < 0) {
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

bool World::stage_due(u8 stage) const {
    // by the calendar while the orbit is as it was (so the Earth's games run as they always have); once
    // the asteroids have moved it, by the sunlight, against the star's at the stage's time
    if (kick_ums_ == 0) return time_ >= stage_years(stage) * kYear;
    return sunlight_ppm() >= sun_ppm_at(stage_years(stage) * kYear);
}

void World::end_with(Ending e, std::string text, std::vector<Event>& events) {
    ending_ = e;
    ended_at_ = time_;
    events.push_back({time_, EventKind::Critical, -1, std::move(text)});
    if (site_.sustained_at >= 0) snapshot(Moment::Ending);
}

bool World::set_aim(olap::Aim aim) {
    if (ending_ != Ending::None || passes_ > 0) return false; // the shape is settled at the first pass
    aim_ = aim;
    return true;
}

void World::reckon_programme(GameSeconds from, std::vector<Event>& events) {
    if (ending_ != Ending::None) return;
    // the passes due from every asteroid in service
    i64 due = 0;
    for (const civic::Proposal& p : proposals_)
        if (p.kind == civic::Work::Asteroid && p.stage == civic::Stage::InService) due += olap::passes_due(p.finished, from, time_);
    const olap::Pass pass = asteroid_pass();
    if (due > 0 && pass.useful_ums > 0) {
        i64 made = due;
        if (aim_ == olap::Aim::Widen) {
            // only as many as keep today's sunlight a hundred thousand years ahead
            const i64 want = olap::kick_for_sunlight(sun_ppm_at(time_ + olap::kLeadYears * kYear));
            const i64 lack = want - kick_ums_;
            made = lack <= 0 ? 0 : std::min(due, (lack + pass.useful_ums - 1) / pass.useful_ums);
        }
        if (made > 0) {
            Rng rng(seed_.child("passes").child(steps_));
            // a strike: the chance of at least one among them, n p for the small n p here
            const i64 chance = std::min<i64>(1'000'000'000, made * impact_ppb());
            if (static_cast<i64>(rng.below(1'000'000'000)) < chance) {
                i64 gone = site_.residents;
                site_.cohorts.take(site_.residents, site_.residents);
                site_.residents = 0;
                for (Region& g : regions_) {
                    gone += g.population + g.relief;
                    g.cohorts.take(g.population, g.population);
                    g.relief_cohorts.take(g.relief, g.relief);
                    g.population = g.relief = 0;
                }
                lost_[static_cast<usize>(Loss::Disasters)] += gone;
                end_with(Ending::Lost,
                         "A steered asteroid has struck the Earth on its " + group_thousands(passes_ + 1) +
                             "th pass: its guidance failed inside the Roche limit, and the crust has melted. " +
                             group_thousands(gone) + " lost; humanity has died out. The game is lost",
                         events);
                return;
            }
            passes_ += made;
            kick_ums_ += made * pass.useful_ums;
            // near misses: one in ten thousand passes, and the Resilience committee hears of each
            const i64 expect = made * olap::kNearMissPpm;
            const i64 near = expect / 1'000'000 + (static_cast<i64>(rng.below(1'000'000)) < expect % 1'000'000 ? 1 : 0);
            if (near > 0) {
                near_misses_ += near;
                trust_.add(civic::kResilience, -static_cast<i32>(std::min<i64>(near, 5)));
                events.push_back({time_, EventKind::Warning, -1,
                                  (near == 1 ? std::string("A near miss") : group_thousands(near) + " near misses") +
                                      ": a steered asteroid's guidance faltered at its closest, and the tides ran "
                                      "high on every coast. The Resilience committee asks how often"});
            }
            const olap::OrbitNow o = orbit();
            events.push_back({time_, EventKind::Notice, -1,
                              "The asteroids: " + group_thousands(made) + (made == 1 ? " pass" : " passes") + ", " +
                                  group_thousands(passes_) + " in all; the orbit " +
                                  (aim_ == olap::Aim::Widen ? au_text(o.a_micro_au)
                                                            : "out to " + au_text(o.far_micro_au) + " at its far end") +
                                  ", the sunlight " + brightness_text(sunlight_ppm()) + " of the start's"});
        }
    }
    // the oceans freeze as the sunlight falls (§15.1): the surface carries a fifth of what it did, and
    // the sea stations can be built on the ice
    if (!frozen_ && kick_ums_ > 0 && sunlight_ppm() < 600'000) {
        frozen_ = true;
        i64 gone = 0;
        for (Region& g : regions_) {
            g.capacity = g.capacity / 5;
            if (g.population > g.capacity) {
                const i64 n = g.population - g.capacity;
                g.cohorts.take(n, g.population);
                g.population -= n;
                gone += n;
            }
        }
        lost_[static_cast<usize>(Loss::Stages)] += gone;
        events.push_back({time_, EventKind::Critical, -1,
                          "The oceans freeze: the stretched orbit's sunlight, " + brightness_text(sunlight_ppm()) +
                              " of the start's over the year, no longer keeps them liquid. The surface bakes and freezes "
                              "in turn with the seasons, and carries a fifth of what it did" +
                              (gone > 0 ? "; " + group_thousands(gone) + " lost at the surface" : std::string())});
    }
    // Departure (§15.6): the far end at Jupiter, and the flywheels to turn the Earth's face for the pass;
    // or the kicks alone enough to leave
    if (aim_ == olap::Aim::Depart && kick_ums_ > 0) {
        const olap::OrbitNow o = orbit();
        const bool hall = works_count(civic::Work::FlywheelHall) > 0;
        if (o.unbound || (o.far_micro_au >= olap::kJupiterFarMicroAu && hall)) {
            const i64 alive = total_population() + site_.residents;
            end_with(Ending::Departure,
                     (o.unbound ? std::string("The kicks alone have done it: the Earth leaves the Sun straight out")
                                : "The Jupiter pass: at ten of its radii Jupiter turns the Earth's path and throws it out "
                                  "of the solar system, the flywheels turning its face as it goes; the Moon is lost to "
                                  "Jupiter") +
                         ". Departure: " + group_thousands(alive) + " people go with it, Jupiter " +
                         au_text(olap::jupiter_inward_micro_au(o)) + " nearer the Sun for paying",
                     events);
            return;
        }
        if (o.far_micro_au >= olap::kJupiterFarMicroAu && !jupiter_warned_) {
            jupiter_warned_ = true;
            events.push_back({time_, EventKind::Warning, -1,
                              "The orbit reaches Jupiter's: the window for the Jupiter pass is open, but there is no "
                              "flywheel hall to turn the Earth's face for it"});
        }
    }
}

bool World::set_planet(const gen::PlanetParams& params, std::string name) {
    if (site_chosen_ || !proposals_.empty() || ending_ != Ending::None || planet_) return false;
    planet_ = params;
    planet_name_ = std::move(name);
    const gen::PlanetClock clock = gen::planet_clock(params);
    for (usize i = 0; i < planet_stages_.size(); ++i) planet_stages_[i] = std::max<i64>(1, clock.stage_years[i]);
    sites_ = std::make_shared<const civic::SiteTable>();
    site_index_ = 0;
    horizon_ = horizon_choices().front(); // the default: the first stage of its end
    return true;
}

std::vector<GameSeconds> World::horizon_choices() const {
    if (!planet_) return horizon_presets();
    std::vector<GameSeconds> out;
    for (const i64 years : planet_stages_) {
        const GameSeconds t = std::clamp<i64>(years, 1'000'000, kLongestHorizon / kYear) * kYear;
        if (out.empty() || t > out.back()) out.push_back(t);
    }
    return out;
}

bool World::add_place(const civic::SiteInfo& site, u8 station) {
    if (!planet_ || site_chosen_ || !proposals_.empty() || sites_->sites.size() >= olap::GridFacts::kStations) return false;
    if (civic::station_site(*sites_, station) < sites_->sites.size()) return false; // a station has one site
    auto more = std::make_shared<civic::SiteTable>(*sites_);
    more->sites.push_back(site);
    more->stations.push_back(station);
    sites_ = std::move(more);
    return true;
}

const civic::SiteInfo& World::site_info() const {
    const civic::SiteTable& t = *sites_;
    if (t.sites.empty()) return civic::site_info(civic::kDefaultSite);
    return t.sites[site_index_ < t.sites.size() ? site_index_ : 0];
}

i64 World::stage_years(usize stage) const {
    if (planet_) return planet_stages_[std::min<usize>(stage, planet_stages_.size() - 1)];
    return end_stages()[std::min<usize>(stage, end_stages().size() - 1)].years;
}

bool World::choose_site(u8 site) {
    if (site >= sites_->sites.size() || site_chosen_ || !proposals_.empty() || ending_ != Ending::None) return false;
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
    s.where = site_info();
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
    if (kind != Work::Pit) p.at = civic::work_at(kind, site_info());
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
    case Work::Fusion: return researched(civic::Effect::Fusion);          // once the research has made one
    case Work::Mine: return deposits_known();                             // once a survey knows the ground
    // the far end-game (roadmap 16)
    case Work::Accelerator: return researched(civic::Effect::MassDrivers) && works_count(Work::Tunnel) > 0;
    case Work::FlywheelHall: return researched(civic::Effect::Flywheels) && works_count(Work::Tunnel) > 0;
    case Work::Asteroid: // the accelerators to reach it, the defence's art to steer it, reactors to push it
        return works_count(Work::Accelerator) > 0 && researched(civic::Effect::PlanetaryDefence) &&
               works_count(Work::Fission) + works_count(Work::Fusion) > 0;
    case Work::ColonyShip: return works_count(Work::Accelerator) > 0 && works_count(Work::Fusion) > 0;
    default: return true;
    }
}

u32 World::propose_work(Work kind) {
    if (kind == Work::RingLine || kind == Work::ReliefCity || !can_propose(kind)) return 0;
    site_chosen_ = true;
    file(new_proposal(kind));
    return proposals_.back().id;
}

u32 World::propose_relief(i32 region) {
    if (!can_propose_relief(region)) return 0;
    site_chosen_ = true;
    civic::Proposal p = new_proposal(Work::ReliefCity);
    p.region = region;
    file(std::move(p));
    return proposals_.back().id;
}

bool World::can_propose_relief(i32 region) const {
    if (ending_ != Ending::None || region < 0 || region >= static_cast<i32>(regions_.size())) return false;
    if (open_proposal(Work::ReliefCity)) return false;
    return relief_cities(region) < kReliefPerRegion;
}

i32 World::relief_cities(i32 region) const {
    i32 n = 0;
    for (const civic::Proposal& p : proposals_)
        if (p.kind == Work::ReliefCity && p.region == region && p.stage == Stage::InService) ++n;
    return n;
}

i64 World::engagement_units(i32 region) const {
    i64 n = 0;
    for (const civic::Proposal& p : proposals_)
        if (p.kind == Work::ReliefCity && p.region == region && p.stage == Stage::InService)
            n += units_after((time_ - p.finished) / kYear);
    return n;
}

i64 World::willing_permille(i32 region) const {
    if (region < 0 || region >= static_cast<i32>(regions_.size())) return 0;
    const Region& g = regions_[static_cast<usize>(region)];
    // the last ten years' disasters there, a share of its people
    i64 lost = 0;
    for (const Disaster& d : disasters_)
        if (d.region == region && d.time + 10 * kYear >= time_) lost += d.deaths;
    const i64 ppm = mul_div(lost, 1'000'000, std::max<i64>(g.population, 1));
    return sim::willing_permille(g.profile, g.sea_permille, ppm, trust_.committee[civic::kCulture], researched(civic::Effect::Warnings));
}

World::Labour World::labour() const {
    Labour l;
    auto working = [&](const Cohorts& c, i64 total) { return total > 0 ? ages_of(c.alive(total, time_)).working : 0; };
    for (const Region& g : regions_) l.workers += working(g.cohorts, g.population) + working(g.relief_cohorts, g.relief);
    l.workers += working(site_.cohorts, site_.residents);
    l.have = volunteers(l.workers);
    for (usize s = 0; s < kSkills; ++s) {
        l.trained[s] = trained_[s] / 1'000'000;
        l.have[s] += l.trained[s];
    }
    const Flows f = flows();
    l.need[static_cast<usize>(Skill::Excavation)] += civic::dig_crew(f.pace);
    l.need[static_cast<usize>(Skill::Construction)] += civic::kCampCrew;
    for (const civic::Proposal& p : proposals_) {
        if (p.kind == Work::Pit) continue;
        Skills c{};
        if (p.stage == Stage::Construction) c = build_crew(p.kind, p.at);
        else if (p.stage == Stage::InService) c = run_crew(p.kind);
        for (usize s = 0; s < kSkills; ++s) l.need[s] += c[s];
    }
    for (usize r = 0; r < regions_.size(); ++r)
        l.need[static_cast<usize>(Skill::Engagement)] += engagement_units(static_cast<i32>(r)) * kUnitPeople;
    return l;
}

Skills World::spare_for(u32 id) const {
    const Labour l = labour();
    Skills spare{};
    const civic::Proposal* p = proposal(id);
    for (usize s = 0; s < kSkills; ++s) spare[s] = std::max<i64>(l.have[s] - l.need[s], 0);
    if (p && p->stage == Stage::Construction) {
        const Skills own = build_crew(p->kind, p->at);
        for (usize s = 0; s < kSkills; ++s) spare[s] = std::max<i64>(l.have[s] - (l.need[s] - own[s]), 0);
    }
    return spare;
}

bool World::set_orders(Orders o) {
    if (o >= Orders::Count || ending_ != Ending::None) return false;
    orders_ = o;
    return true;
}

void World::reckon_training(GameSeconds dt) {
    const i64 rate = works_count(Work::TrainingCentre) * kTrainedPerCentreYear;
    bool any = rate > 0;
    for (i64 t : trained_) any = any || t > 0; // (millionths)
    if (!any) return;
    Skills to{};
    if (rate > 0) {
        if (orders_ == Orders::Even) {
            for (usize s = 0; s < kSkills; ++s) to[s] = rate / static_cast<i64>(kSkills);
        } else {
            // the skill most short: the most needed for what there is
            const Labour l = labour();
            usize best = static_cast<usize>(Skill::Construction);
            i64 worst = -1;
            for (usize s = 0; s < kSkills; ++s) {
                const i64 ratio = mul_div(l.need[s], 1000, std::max<i64>(l.have[s], 1));
                if (ratio > worst) worst = ratio, best = s;
            }
            to[best] = rate;
        }
    }
    // kept in millionths of a person, so that the shortest steps lose none of it
    for (usize s = 0; s < kSkills; ++s) trained_[s] = trained_after(trained_[s], to[s] * 1'000'000, dt);
}

bool World::emergency_open() const {
    for (const Threat& t : threats_)
        if (!t.turned_away && t.strikes > time_ && t.detected <= time_ && t.world_ppm >= kExtinctionClassPpm) return true;
    return false;
}

u32 World::propose_emergency(Work kind, i32 region) {
    if (!emergency_open()) return 0;
    if (kind == Work::ReliefCity ? !can_propose_relief(region) : (kind == Work::RingLine || !can_propose(kind))) return 0;
    site_chosen_ = true;
    civic::Proposal p = new_proposal(kind);
    p.region = kind == Work::ReliefCity ? region : -1;
    p.emergency = true;
    p.stage = Stage::Scheduled;
    p.outcome = civic::Recommendation::Approve;
    p.assessed = p.decided = time_;
    p.starts = time_ + kEmergencyStart;
    proposals_.push_back(std::move(p));
    for (u8 c = 0; c < civic::kCommittees; ++c) trust_.add(c, -kTrustEmergency);
    ++emergency_uses_;
    return proposals_.back().id;
}

bool World::honoured(const Motion& m) const {
    auto proposed_since = [&](std::initializer_list<Work> kinds, i32 region) {
        for (const civic::Proposal& p : proposals_)
            for (Work k : kinds)
                if (p.kind == k && p.proposed >= m.tabled && (region < 0 || p.region == region)) return true;
        return false;
    };
    auto researching = [&](const char* id) {
        const u8 t = civic::topic_by_id(id);
        return t != civic::kNone && (research_pick_ == t || research_now() == t || research_ready(t));
    };
    switch (m.kind) {
    case MotionKind::Relief: return proposed_since({Work::ReliefCity}, m.region) || relief_cities(m.region) > 0;
    case MotionKind::Defence: return researching("planetary_defence");
    case MotionKind::Vaccines: return researching("pandemic_prep");
    case MotionKind::Power: return proposed_since({Work::Geothermal, Work::Fission, Work::Fusion}, -1);
    case MotionKind::Upkeep: return proposed_since({Work::Mine}, -1);
    default: return false;
    }
}

void World::judge_motions(std::vector<Event>& events) {
    for (Motion& m : motions_) {
        if (m.state != MotionState::Open) continue;
        const bool done = honoured(m);
        m.state = done ? MotionState::Honoured : MotionState::Ignored;
        trust_.meeting = std::clamp(trust_.meeting + (done ? kMotionHonoured : -kMotionIgnored), 0, civic::kTrustMost);
        events.push_back({time_, done ? EventKind::Notice : EventKind::Warning, -1,
                          std::string("The shareholders' motion ") + motion_text(m) + (done ? ": honoured, and the meeting marks it" : ": ignored, and the meeting marks it")});
    }
    if (emergency_uses_ > 0) {
        trust_.meeting = std::clamp(trust_.meeting - kTrustEmergencyMeeting * emergency_uses_, 0, civic::kTrustMost);
        events.push_back({time_, EventKind::Warning, -1,
                          "The General Meeting reviews the AI's emergency powers, used " + std::to_string(emergency_uses_) +
                              (emergency_uses_ == 1 ? " time" : " times") + " this term, and takes its price in trust"});
        emergency_uses_ = 0;
    }
}

void World::table_motion(u32 term, i32 mood, std::vector<Event>& events) {
    Motion m;
    m.meeting = term;
    m.tabled = time_;
    bool any = false;
    // relief: the region hardest hit lately, with no relief city of its own
    {
        i64 worst = 0;
        for (usize r = 0; r < regions_.size(); ++r) {
            const Region& g = regions_[r];
            if (relief_cities(static_cast<i32>(r)) > 0) continue;
            i64 lost = 0;
            for (const Disaster& d : disasters_)
                if (d.region == static_cast<i32>(r) && d.time + 10 * kYear >= time_) lost += d.deaths;
            const i64 ppm = mul_div(lost, 1'000'000, std::max<i64>(g.population, 1));
            const i64 score = std::max(ppm >= 1000 ? ppm : 0, g.sea_permille >= 50 ? g.sea_permille * 100 : 0);
            if (score > worst) worst = score, m.region = static_cast<i32>(r);
        }
        if (worst > 0) m.kind = MotionKind::Relief, any = true;
    }
    if (!any) {
        bool impact = false, pandemic = false;
        for (const Threat& t : threats_) {
            impact = impact || (t.hazard == Hazard::Impact && !t.turned_away);
            pandemic = pandemic || t.hazard == Hazard::Pandemic;
        }
        for (const Disaster& d : disasters_)
            pandemic = pandemic || (d.hazard == Hazard::Pandemic && d.time + 10 * kYear >= time_ && d.deaths > 0);
        const i64 fuel = flows().fuel_tpy;
        const bool own = works_count(Work::Geothermal) + works_count(Work::Fission) + works_count(Work::Fusion) > 0;
        if (impact && !researched(civic::Effect::PlanetaryDefence)) m.kind = MotionKind::Defence, any = true;
        else if (pandemic && !researched(civic::Effect::PandemicPrep)) m.kind = MotionKind::Vaccines, any = true;
        else if (!own && fuel > 0 && legacy_total(Material::Uranium) / fuel < 50) m.kind = MotionKind::Power, any = true;
        else if (condition_permille() < 900) m.kind = MotionKind::Upkeep, any = true;
    }
    if (!any || honoured(m)) return;
    // not the same motion again within five meetings
    for (const Motion& o : motions_)
        if (o.kind == m.kind && o.region == m.region && o.meeting + 5 > term) return;
    Rng r(seed_.child("motion").child(term));
    m.support_pct = static_cast<i32>(std::clamp<i64>(100 - mood / 2 + r.between(-15, 15), 0, 100));
    m.state = m.support_pct >= 50 ? MotionState::Open : MotionState::Lost;
    events.push_back({time_, m.state == MotionState::Open ? EventKind::Warning : EventKind::Notice, -1,
                      "A shareholders' motion at the General Meeting, " + motion_text(m) + ": " + std::to_string(m.support_pct) +
                          (m.state == MotionState::Open ? "% for it, carried. The AI must answer it by the next meeting"
                                                        : "% for it, lost")});
    motions_.push_back(m);
    if (motions_.size() > 64) motions_.erase(motions_.begin());
}

i64 World::relief_people() const {
    i64 n = 0;
    for (const Region& g : regions_) n += g.relief;
    return n;
}

void World::reckon_relief(GameSeconds from, GameSeconds to, std::vector<Event>& events) {
    for (usize r = 0; r < regions_.size(); ++r) {
        const i32 cities = relief_cities(static_cast<i32>(r));
        if (cities == 0) continue;
        Region& g = regions_[r];
        const i64 units = engagement_units(static_cast<i32>(r));
        const i64 room = cities * kReliefCapacity - g.relief;
        const i64 n = movers(units, willing_permille(static_cast<i32>(r)), g.population, room, to - from, g.relief_rem);
        if (n <= 0) continue;
        if (g.relieved == 0)
            events.push_back({to, EventKind::Notice, static_cast<i32>(r),
                              "The first of " + region_name(static_cast<i32>(r)) + "'s people accept the invitation to its relief city"});
        g.relief_cohorts.add(g.cohorts.take(n, g.population));
        g.population -= n;
        g.relief += n;
        g.relieved += n;
    }
}

u8 World::home_station() const {
    const civic::SiteTable& t = *sites_;
    return t.stations.empty() ? civic::site_station(civic::kDefaultSite) : t.stations[site_index_ < t.stations.size() ? site_index_ : 0];
}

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
    // a sea station waits for the oceans to freeze or to go (§15.1): water expands as it freezes, and
    // would wreck anything built in it before
    const u8 to = from == a.from ? a.to : a.from;
    if (civic::station_site(*sites_, to) >= sites_->sites.size() && !frozen_ && stages_passed_ < 3) return false;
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
    f.fission = works_count(Work::Fission);
    f.fusion = works_count(Work::Fusion);
    f.supply_w = grid_w();
    f.free_w = f.geothermal * civic::kGeothermalW + f.fusion * civic::kFusionW;
    f.fission_w = site_.fuel_spent ? 0 : f.fission * civic::kFissionW;
    f.own_w = f.free_w + f.fission_w;
    f.camp_w = civic::kCampCrew * civic::kWattsPerPerson;
    f.residents = site_.residents;
    f.life_w = life_w(site_.residents);
    f.sun_fed = sun_fed();
    f.food_w = food_w(site_.residents, f.sun_fed, deep_food_w());
    for (const civic::Proposal& p : proposals_)
        if (pit_in_construction(p)) {
            f.pace_asked = p.work.pace_tpy;
            f.pace = p.pace_now;
        }
    f.dig_w = civic::dig_power_w(f.pace);
    f.crew = civic::kCampCrew + civic::dig_crew(f.pace);
    // the mines (N10): after the camp and the people, before the dig
    {
        const i64 full = mines_w();
        const i64 room = std::max<i64>(f.supply_w - f.camp_w - f.life_w, 0);
        f.mines_share = full <= 0 ? 1000 : std::min<i64>(1000, mul_div(room, 1000, full));
        f.mines_w = mul_div(full, f.mines_share, 1000);
    }
    f.condition = condition_permille();
    f.demand_w = std::min(f.camp_w + f.life_w + f.mines_w, f.supply_w) + f.dig_w;
    f.heat_w = f.demand_w + (f.crew + f.residents) * civic::kHeatPerPerson;
    const civic::SiteInfo& where = site_info();
    f.air_w = civic::camp_cooling_w(where) +
              civic::pit_cooling_w(where, site_.pit_radius_m) * (civic::kRoofStages - f.roofs) / civic::kRoofStages;
    f.sea_w = f.sea_loops * civic::kSeaLoopW;
    f.to_air_w = std::min(f.heat_w, f.air_w);
    f.to_sea_w = std::min(f.heat_w - f.to_air_w, f.sea_w);
    f.to_rock_w = f.heat_w - f.to_air_w - f.to_sea_w;
    f.rock_leak_w = mul_div(site_.rock_heat_gj, 1'000'000'000, civic::kRockLeakYears * kYear);
    {
        const i64 above_free = std::max<i64>(f.demand_w - f.free_w, 0);
        const i64 by_fission = std::min(above_free, f.fission_w);
        f.fuel_tpy = site_.fuel_spent ? 0 : fuel_rate(above_free - by_fission, by_fission) / (i64{100} * 1'000'000'000);
    }
    f.jars_tpy = (f.crew + f.residents) * 120 / 1000;
    f.printing_tpy = f.printers * civic::kPrinterTonnesPerYear;
    f.farms_tpy = f.residents * civic::kCompostKgPerPerson / 1000;
    f.placing_tpy = f.placings * civic::kPlacingTonnesPerYear;
    f.keeps = keeps();
    return f;
}

i64 World::grid_w() const {
    // the First Centre's own: the geothermal plants (step 14) and the fusion plants (N6), with no uranium
    const i64 own = works_count(Work::Geothermal) * civic::kGeothermalW + works_count(Work::Fusion) * civic::kFusionW;
    if (site_.fuel_spent) return own;
    return own + works_count(Work::Fission) * civic::kFissionW + site_info().grid_w +
           works_count(Work::GridTie) * civic::kGridTieW;
}

i64 World::fuel_rate(i64 legacy_w, i64 fission_w) const {
    // hundredths of a tonne a GW-year, times the watts: the old grid's reactors burn 200 t a GW-year;
    // the First Centre's own the same, or 3.3 t once they breed
    const i64 own = researched(civic::Effect::FastReactors) ? civic::kBreederTonnesPerGWYearTenths * 10
                                                            : civic::kUraniumTonnesPerGWYear * 100;
    return legacy_w * civic::kUraniumTonnesPerGWYear * 100 + fission_w * own;
}

i64 World::base_w_per_person() const {
    return civic::kWattsPerPerson + civic::water_w_per_person(site_info()) + civic::kAirWPerPerson;
}

i64 World::sun_fed() const {
    return sim::sun_fed(works_count(Work::Terraces), site_.pit_radius_m, site_info().lat_udeg);
}

i64 World::life_w(i64 people) const {
    return people * base_w_per_person() + food_w(people, sun_fed(), deep_food_w());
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
    // the works' condition (N7): worn works give less
    const i64 cond = condition_permille();
    if (cond < 1000) {
        k.homes = mul_div(k.homes, cond, 1000);
        k.water = mul_div(k.water, cond, 1000);
        k.air = mul_div(k.air, cond, 1000);
        k.food = mul_div(k.food, cond, 1000);
    }
    k.power = people_for_power(std::max<i64>(grid_w() - civic::kCampCrew * civic::kWattsPerPerson, 0), base_w_per_person(), sun_fed(),
                               deep_food_w());
    return k;
}

i64 World::pace_power_allows(const civic::Proposal& p) const {
    if (grid_w() == 0) return 0;
    // the people's homes, water and air first, the dig after
    const i64 spare = grid_w() - civic::kCampCrew * civic::kWattsPerPerson - life_w(site_.residents) - mines_w();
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

    // the mines and the works' upkeep (N10, N7)
    work_mines(from, to, f.mines_share, events);
    keep_up(from, to, events);

    // power, and its fuel
    site_.energy_mwh += carried(f.demand_w, 3'600'000'000, kEnergy);
    // the plants with no fuel first (geothermal, fusion), then the First Centre's reactors, then the old grid
    const i64 above_free = std::max<i64>(f.demand_w - f.free_w, 0);
    const i64 fission_drawn_w = std::min(above_free, f.fission_w);
    const i64 legacy_drawn_w = above_free - fission_drawn_w;
    const bool sea = researched(civic::Effect::SeawaterUranium);
    if (site_.fuel_spent && sea) { // the sea's uranium lights the reactors again
        site_.fuel_spent = false;
        site_.next_reckoning = to;
        events.push_back({to, EventKind::Notice, -1, "Uranium from the sea: the reactors are fuelled again, and the old grid with them"});
    }
    if (above_free > 0 && !site_.fuel_spent) {
        const i64 fuel = carried(fuel_rate(legacy_drawn_w, fission_drawn_w), i64{100} * 1'000'000'000 * kYear, kFuel);
        const i64 from_stock = draw_legacy(Material::Uranium, fuel);
        site_.fuel_t += sea ? fuel : from_stock;
        if (sea && from_stock < fuel) site_.sea_uranium_t += fuel - from_stock; // what the stock lacked, from the sea
        if (legacy_total(Material::Uranium) == 0 && !sea) {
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
        // from the relief cities first, the fullest first (the night's N11), then the First Centre's region
        Region* from_relief = nullptr;
        for (Region& g : regions_)
            if (g.relief > 0 && (!from_relief || g.relief > from_relief->relief)) from_relief = &g;
        const i64 there = from_relief ? from_relief->relief : home.population;
        const i64 come = std::min({can - site_.residents, civic::kArrivalParty, there});
        if (come > 0) {
            if (site_.moved_in == 0)
                events.push_back({now, EventKind::Notice, -1, "The first people move into the First Centre's terraces"});
            if (from_relief) {
                site_.cohorts.add(from_relief->relief_cohorts.take(come, from_relief->relief));
                from_relief->relief -= come;
            } else {
                site_.cohorts.add(home.cohorts.take(come, home.population));
                home.population -= come;
            }
            site_.residents += come;
            site_.moved_in += come;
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
    if (room > 0 && (home.population > 0 || relief_people() > 0)) site_.next_reckoning = std::max(site_.next_arrival, now + 1);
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
                    // short of a skill, it takes longer (the night's N12)
                    const Skills need = build_crew(p.kind, p.at);
                    const Skills spare = spare_for(p.id);
                    const GameSeconds longer = stretched(p.at.build_time, need, spare);
                    std::string short_of;
                    for (usize s = 0; s < kSkills; ++s)
                        if (need[s] > spare[s]) short_of += (short_of.empty() ? "" : ", ") + std::string(skill_name(static_cast<Skill>(s)));
                    if (longer > p.at.build_time) {
                        say(now, EventKind::Warning,
                            name + ": the work begins short of " + short_of + " crews, and will take " +
                                std::to_string(longer * 10 / kYear / 10) + "." + std::to_string(longer * 10 / kYear % 10) +
                                " years, not " + std::to_string(p.at.build_time * 10 / kYear / 10) + "." +
                                std::to_string(p.at.build_time * 10 / kYear % 10));
                        p.at.build_time = longer;
                    } else {
                        say(now, EventKind::Notice, name + ": the work begins");
                    }
                    p.promised = now + p.at.build_time;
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
                           civic::station_name(*sites_, p.line.from) + " to " + civic::station_name(*sites_, p.line.to);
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
                if (p.kind == Work::Mine) open_mine(p.id, now, events); // takes up its deposit
                if (p.kind == Work::ColonyShip) { // 10,000 leave, from the most crowded region
                    Region* most = nullptr;
                    for (Region& g : regions_)
                        if (!most || g.population > most->population) most = &g;
                    const i64 go = most ? std::min<i64>(10'000, most->population) : 0;
                    if (go > 0) {
                        most->cohorts.take(go, most->population);
                        most->population -= go;
                        colonists_ += go;
                        trust_.add(civic::kCulture, -2); // the rest are left behind, and they know it
                        say(now, EventKind::Notice,
                            "A colony ship leaves for another star with " + group_thousands(go) + " aboard, " +
                                group_thousands(colonists_) + " gone in all; whether any arrive, no one here will know");
                    }
                }
                if (p.kind == Work::ReliefCity)
                    say(now, EventKind::Notice,
                        "A relief city opens on high ground in " + region_name(p.region) +
                            ": its relief centre begins training the community engagement units who will invite the region's people");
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
        const RegionProfile& p = r.profile;
        h.add(u64{static_cast<u8>(p.climate)}).add(u64{static_cast<u8>(p.seismic)}).add(p.coast_pct).add(p.low_pct).add(p.river_pct);
        h.add(p.development).add(p.urban_pct).add(r.sea_permille);
        h.add(r.development_start).add(r.tfr_milli).add(r.life_tenths);
        for (i64 b : r.cohorts.born) h.add(b);
        h.add(r.relief).add(r.relief_rem).add(r.relieved);
        for (i64 b : r.relief_cohorts.born) h.add(b);
    }
    for (i64 b : site_.cohorts.born) h.add(b);
    for (i64 t : trained_) h.add(t);
    h.add(static_cast<i64>(emergency_uses_)).add(static_cast<u64>(motions_.size()));
    for (const Motion& m : motions_)
        h.add(u64{m.meeting}).add(m.tabled).add(u64{static_cast<u8>(m.kind)}).add(static_cast<i64>(m.region)).add(static_cast<i64>(m.support_pct)).add(u64{static_cast<u8>(m.state)});
    h.add(u64{static_cast<u8>(orders_)});
    // the works (step 7)
    h.add(pit_tonnes_).add(static_cast<u64>(standing_.size()));
    for (i32 s : standing_) h.add(static_cast<i64>(s));
    h.add(static_cast<u64>(proposals_.size()));
    for (const civic::Proposal& p : proposals_) {
        h.add(static_cast<i64>(p.region)).add(u64{p.emergency});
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
        // (waiting for nothing is hashed as 19, Work::Count's value before the far end-game's works)
        h.add(p.at.build_time).add(p.at.spoil_t).add(u64{p.waits_for == Work::Count ? u8{19} : static_cast<u8>(p.waits_for)}).add(p.promised);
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
    if (planet_) { // a random planet (roadmap 15): only then, so the Earth's hashes stay as they were
        const gen::PlanetParams& p = *planet_;
        h.add(p.star_milli).add(p.star_age_myr).add(p.orbit_micro_au).add(p.radius_km).add(p.water_permille);
        h.add(p.albedo_permille).add(p.greenhouse_permille).add(p.tectonics_permille).add(std::string_view(planet_name_));
        for (usize k = 0; k < sites_->sites.size(); ++k) h.add(std::string_view(civic::place_to_text(sites_->sites[k], sites_->stations[k])));
    }
    h.add(site_.moved_out).add(site_.farmed_t).add(site_.hungry_t).add(site_.next_arrival).add(site_.next_reckoning);
    h.add(site_.sustained_at);
    h.add(site_.line_spoil_t).add(site_.round_at).add(site_.sea_uranium_t);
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
    // the hazards (the night's N2)
    for (i64 n : hazard_lost_) h.add(n);
    h.add(static_cast<u64>(threats_.size()));
    for (const Threat& t : threats_)
        h.add(u64{static_cast<u8>(t.hazard)}).add(u64{t.cls}).add(t.region).add(t.size).add(t.detected).add(t.strikes).add(t.world_ppm).add(t.region_ppm).add(t.turned_away);
    h.add(static_cast<u64>(disasters_.size()));
    for (const Disaster& d : disasters_) h.add(d.time).add(u64{static_cast<u8>(d.hazard)}).add(d.region).add(d.deaths).add(d.saved);
    h.add(sea_.committed_mm).add(sea_.timescale_years).add(sea_.start_mm).add(sea_noted_mm_);
    // research (the night's N5)
    for (usize i = 0; i < civic::kTopics; ++i) h.add(research_done_[i]).add(research_started_[i]).add(research_ready_[i]);
    h.add(u64{research_pick_}).add(cable_possible_);
    // mines and upkeep (the night's N7 and N10)
    h.add(static_cast<u64>(mined_.size()));
    for (i64 t : mined_) h.add(t);
    h.add(static_cast<u64>(mines_.size()));
    for (const Mine& m : mines_) h.add(u64{m.proposal}).add(m.deposit).add(u64{static_cast<u8>(m.metal)}).add(m.ore_rem).add(m.metal_rem);
    for (usize m = 0; m < civic::kMaterialCount; ++m) h.add(upkeep_debt_[m]).add(upkeep_carry_[m]);
    h.add(upkeep_warned_);
    // the far end-game (roadmap 16): only once begun, so the games before it keep their hashes
    if (aim_ != olap::Aim::Widen || kick_ums_ || passes_ || near_misses_ || colonists_ || frozen_ || jupiter_warned_)
        h.add(u64{static_cast<u8>(aim_)}).add(kick_ums_).add(passes_).add(near_misses_).add(colonists_).add(u64{frozen_}).add(u64{jupiter_warned_});
    return h.digest();
}

} // namespace ucbid::sim
