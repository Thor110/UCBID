// The people (roadmap step 10): cohorts, the dividend and the people drawn by address.
#include "test.hpp"

#include "gen/people.hpp"
#include "sim/dividend.hpp"
#include "sim/people.hpp"
#include "sim/world.hpp"

#include <numeric>

using namespace ucbid;
using namespace ucbid::sim;

namespace {
i64 sum(const std::array<i64, kCohorts>& a) { return std::accumulate(a.begin(), a.end(), i64{0}); }
} // namespace

TEST("people", "the life table falls from 100,000 to none") {
    CHECK_EQ(survivors(0), i64{100000});
    i64 last = survivors(0);
    for (i64 y = 1; y <= 110; ++y) {
        const i64 n = survivors(y * kYear);
        CHECK(n <= last);
        last = n;
    }
    CHECK_EQ(survivors(110 * kYear), i64{0});
    CHECK_EQ(survivors(200 * kYear), i64{0});
}

TEST("people", "every region's cohorts add up to its people, however it is stepped") {
    World w = World::create(Seed{5}, 16);
    std::vector<Event> events;
    for (int i = 0; i < 300; ++i) {
        w.step(i % 3 == 0 ? kYear * 7 : kYear / 3, events);
        for (const Region& r : w.regions()) {
            const auto a = r.cohorts.alive(r.population, w.time());
            CHECK_EQ(sum(a), r.population);
            for (i64 n : a) CHECK(n >= 0);
        }
    }
}

TEST("people", "within a period, the stepping does not matter") {
    const Cohorts start = Cohorts::start(2'000'000, 0, Seed{9});
    const GameSeconds from = kCohortSpan * 3 + kYear / 2, to = kCohortSpan * 4 - kYear / 2;
    auto total = [&](GameSeconds t) { return 2'000'000 + (t - from) / kDay * 10; };
    Cohorts one = start, many = start;
    one.advance(from, to, total(from), total(to));
    for (GameSeconds t = from; t < to;) {
        const GameSeconds next = std::min(to, t + kDay * 17);
        many.advance(t, next, total(t), total(next));
        t = next;
    }
    CHECK(one == many);
    CHECK(one.alive(total(to), to) == many.alive(total(to), to));
}

TEST("people", "a jump past the oldest leaves the steady shape") {
    Cohorts c = Cohorts::start(1'000'000, 0, Seed{4});
    c.advance(0, kYear * 200, 1'000'000, 1'000'000);
    for (usize k = 1; k < kCohorts; ++k) CHECK_EQ(c.born[k], c.born[0]);
    const auto a = c.alive(1'000'000, kYear * 200);
    CHECK_EQ(sum(a), i64{1'000'000});
    for (usize k = 2; k < kCohorts; ++k) CHECK(a[k] <= a[k - 1]);
    const Ages ages = ages_of(a);
    CHECK(ages.mean_age_tenths > 300 && ages.mean_age_tenths < 450);
    CHECK(ages.household_tenths() >= 10 && ages.household_tenths() <= 40);
}

TEST("people", "people who move take a slice of every age, and none are made or lost") {
    Cohorts c = Cohorts::start(500'000, kYear * 12, Seed{2});
    const Cohorts before = c;
    const Cohorts slice = c.take(123'456, 500'000);
    c.add(slice);
    CHECK(c == before);
    World w = World::create(Seed{3}, 8);
    CHECK(w.transfer(0, 1, 50'000));
    for (const Region& r : w.regions()) CHECK_EQ(sum(r.cohorts.alive(r.population, w.time())), r.population);
}

TEST("people", "the cohorts are part of the world's state") {
    World a = World::create(Seed{6}, 8), b = World::create(Seed{6}, 8);
    std::vector<Event> events;
    a.step(kYear * 30, events);
    b.step(kYear * 30, events);
    CHECK_EQ(a.state_hash(), b.state_hash());
    CHECK(a.regions()[0].cohorts == b.regions()[0].cohorts);
}

TEST("people", "the dividend's measures are each 0 to 100, and the planet's is its people's") {
    World w = World::create(Seed{8}, 12);
    for (usize r = 0; r < w.regions().size(); ++r) {
        const Dividend d = region_dividend(w, r);
        for (i32 s : d.score) CHECK(s >= 0 && s <= 100);
        CHECK_EQ(d.people, w.regions()[r].population);
    }
    const Dividend p = planet_dividend(w);
    CHECK_EQ(p.people, w.total_population());
    CHECK(p.total() >= 0 && p.total() <= 100);
    CHECK_EQ(centre_dividend(w).people, i64{0}); // no one in the First Centre yet
    Weights only_survival{};
    only_survival[static_cast<usize>(Measure::Survival)] = 1;
    CHECK_EQ(p.total(only_survival), p.score[static_cast<usize>(Measure::Survival)]);
    CHECK(std::string(measure_name(Measure::Wild)).size() > 0);
}

TEST("people", "a person is the same each time they are drawn") {
    const std::array<i64, kCohorts> alive{100, 100, 100, 100, 200, 200, 200, 200, 150, 150, 100, 80, 60, 40, 20, 10};
    const std::vector<gen::Job> jobs{{"on the terrace farms", 3}, {"teaching", 1}};
    for (u64 i = 0; i < 50; ++i) {
        const gen::Person a = gen::person_at(Seed{1}, 77, i, alive, 25, jobs, gen::Tradition::Finnic);
        const gen::Person b = gen::person_at(Seed{1}, 77, i, alive, 25, jobs, gen::Tradition::Finnic);
        CHECK_EQ(a.name, b.name);
        CHECK_EQ(a.age, b.age);
        CHECK_EQ(a.work, b.work);
        CHECK(a.age >= 0 && a.age < 80);
        CHECK(a.household >= 1 && a.household <= 8);
        if (a.age >= 20 && a.age < 65) CHECK(a.work == "on the terrace farms" || a.work == "teaching");
    }
    // only one band alive: every age falls in it
    std::array<i64, kCohorts> one{};
    one[7] = 1000;
    for (u64 i = 0; i < 20; ++i) {
        const gen::Person p = gen::person_at(Seed{1}, 3, i, one, 20, jobs, gen::Tradition::English);
        CHECK(p.age >= 35 && p.age < 40);
    }
}

TEST("people", "names follow their tradition's order and forms") {
    CHECK(gen::tradition_of("FIN") == gen::Tradition::Finnic);
    CHECK(gen::tradition_of("JPN") == gen::Tradition::Japanese);
    CHECK(gen::tradition_of("RUS") == gen::Tradition::EastSlavic);
    CHECK(gen::tradition_of("ZZZ") == gen::Tradition::English);
    const std::array<i64, kCohorts> alive{0, 0, 0, 0, 100};
    int greek_men_os = 0;
    for (u64 i = 0; i < 400; ++i) {
        const gen::Person r = gen::person_at(Seed{2}, 5, i, alive, 20, {}, gen::Tradition::EastSlavic);
        auto ends = [&](std::string_view e) {
            return r.family.size() >= e.size() && r.family.compare(r.family.size() - e.size(), e.size(), e) == 0;
        };
        if (r.female) CHECK(!ends("ov") && !ends("ev") && !ends("sky"));
        const gen::Person g = gen::person_at(Seed{2}, 5, i, alive, 20, {}, gen::Tradition::Greek);
        const bool os = g.family.size() > 2 && g.family.compare(g.family.size() - 2, 2, "os") == 0;
        if (g.female) CHECK(!os);
        else greek_men_os += os;
        const gen::Person j = gen::person_at(Seed{2}, 5, i, alive, 20, {}, gen::Tradition::Japanese);
        CHECK_EQ(j.name, j.family + " " + j.given);
        const gen::Person e = gen::person_at(Seed{2}, 5, i, alive, 20, {}, gen::Tradition::English);
        CHECK_EQ(e.name, e.given + " " + e.family);
    }
    CHECK(greek_men_os > 0);
}
