#include "sim/people.hpp"

#include "core/fixed.hpp"
#include "core/random.hpp"

#include <algorithm>

namespace ucbid::sim {

namespace {

// Survivors of 100,000 born, at ages 0, 5, ..., 105.
constexpr i64 kLife[] = {100'000, 97'600, 97'300, 97'100, 96'700, 96'200, 95'600, 94'900, 94'000, 92'800, 91'100,
                         88'700, 85'300, 80'700, 74'300, 65'700, 54'200, 40'000, 24'500, 11'200, 3'400, 600, 0};
constexpr i64 kLifeSteps = static_cast<i64>(sizeof kLife / sizeof kLife[0]) - 1; // to 110: the last 0 twice

// What the older cohorts hold at time t (all but the youngest).
i64 older_alive(const std::array<i64, kCohorts>& born, GameSeconds t) {
    i64 sum = 0;
    for (usize k = 1; k < kCohorts; ++k) sum += mul_div(born[k], survivors(Cohorts::age(k, t)), kLife[0]);
    return sum;
}

} // namespace

i64 survivors(GameSeconds age) {
    if (age <= 0) return kLife[0];
    const i64 step = age / kCohortSpan;
    if (step >= kLifeSteps) return 0;
    const i64 into = age % kCohortSpan;
    const i64 a = kLife[step], b = kLife[step + 1];
    return a - mul_div(a - b, into, kCohortSpan);
}

i64 Cohorts::period(GameSeconds t) { return t >= 0 ? t / kCohortSpan : -((-t + kCohortSpan - 1) / kCohortSpan); }

GameSeconds Cohorts::age(usize k, GameSeconds t) {
    const GameSeconds start = (period(t) - static_cast<i64>(k)) * kCohortSpan;
    if (k == 0) return (t - start) / 2;
    return t - start - kCohortSpan / 2;
}

std::array<i64, kCohorts> Cohorts::alive(i64 total, GameSeconds t) const {
    std::array<i64, kCohorts> out{};
    i64 older = 0;
    for (usize k = 1; k < kCohorts; ++k) {
        out[k] = mul_div(born[k], survivors(age(k, t)), kLife[0]);
        older += out[k];
    }
    if (older > total) {
        // more than there are: the older cut in proportion (the stored cohorts are cut at the next step)
        i64 kept = 0;
        for (usize k = 1; k < kCohorts; ++k) kept += out[k] = mul_div(out[k], std::max<i64>(total, 0), older);
        older = kept;
    }
    out[0] = std::max<i64>(total - older, 0);
    return out;
}

Cohorts Cohorts::start(i64 total, GameSeconds t, Seed seed) {
    Rng rng(seed);
    const i64 tilt = rng.between(0, 40); // births a cohort fewer, in thousandths of the newest's
    std::array<i64, kCohorts> weight{};
    i64 sum = 0;
    for (usize k = 0; k < kCohorts; ++k) {
        weight[k] = 1000 - tilt * static_cast<i64>(k);
        sum += weight[k] * survivors(age(k, t));
    }
    Cohorts c;
    if (sum <= 0 || total <= 0) return c;
    for (usize k = 0; k < kCohorts; ++k) c.born[k] = mul_div(weight[k] * kLife[0], total, sum);
    return c;
}

void Cohorts::advance(GameSeconds from, GameSeconds to, i64 total_from, i64 total_to) {
    const i64 n = period(to) - period(from);
    if (n > 0) {
        // the youngest closes at what it holds: as many born as leave that many alive at its age now
        const i64 youngest = std::max<i64>(total_from - older_alive(born, from), 0);
        born[0] = mul_div(youngest, kLife[0], std::max<i64>(survivors(age(0, from)), 1));
        const usize shift = static_cast<usize>(std::min<i64>(n, static_cast<i64>(kCohorts)));
        for (usize k = kCohorts; k-- > 0;) born[k] = k >= shift ? born[k - shift] : 0;
        // the cohorts begun within the step, in equal numbers, to make up the total
        i64 room = total_to;
        for (usize k = shift; k < kCohorts; ++k) room -= mul_div(born[k], survivors(age(k, to)), kLife[0]);
        i64 each = 0; // survivors of one born into each, together
        for (usize k = 0; k < shift; ++k) each += survivors(age(k, to));
        const i64 b = room > 0 && each > 0 ? mul_div(room, kLife[0], each) : 0;
        for (usize k = 0; k < shift; ++k) born[k] = b;
    }
    // people gone or lost beyond what the older hold: the older cut in proportion
    const i64 older = older_alive(born, to);
    if (older > total_to) {
        const i64 keep = std::max<i64>(total_to, 0);
        for (usize k = 1; k < kCohorts; ++k) born[k] = mul_div(born[k], keep, older);
    }
}

Cohorts Cohorts::take(i64 people, i64 total) {
    Cohorts slice;
    if (people <= 0 || total <= 0) return slice;
    people = std::min(people, total);
    for (usize k = 0; k < kCohorts; ++k) {
        slice.born[k] = mul_div(born[k], people, total);
        born[k] -= slice.born[k];
    }
    return slice;
}

void Cohorts::add(const Cohorts& slice) {
    for (usize k = 0; k < kCohorts; ++k) born[k] += slice.born[k];
}

Ages ages_of(const std::array<i64, kCohorts>& alive) {
    Ages a;
    i64 years_tenths = 0;
    for (usize k = 0; k < kCohorts; ++k) {
        const i64 n = alive[k];
        if (k == 0) a.youngest += n;
        else if (k < 4) a.learning += n;
        else if (k < 13) a.working += n;
        else a.retired += n;
        years_tenths += n * static_cast<i64>(k * 50 + 25);
    }
    const i64 total = a.total();
    a.mean_age_tenths = total > 0 ? years_tenths / total : 0;
    return a;
}

i64 Ages::household_tenths() const {
    const i64 adults = working + retired;
    if (adults <= 0) return 0;
    // two adults to a family, and the children with them; the old more often alone
    return std::clamp<i64>((total() * 18 + adults / 2) / adults, 10, 80);
}

std::string cohort_label(usize k) {
    if (k + 1 >= kCohorts) return std::to_string(k * kCohortYears) + "+";
    return std::to_string(k * kCohortYears) + " to " + std::to_string(k * kCohortYears + kCohortYears - 1);
}

} // namespace ucbid::sim
