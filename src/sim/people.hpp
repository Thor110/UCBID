// sim: the people as cohorts (DESIGN.md §11.1; roadmap step 10).
//
// A population is held as cohorts: the people born in the same five years, the periods the same for the
// whole world (the first began at the game's start, 2126). What is stored for a cohort is how many were
// born into it; how many are alive at any time is worked out from the life table, so it is the same
// however finely the time is stepped. The youngest cohort, still being born, is whatever the
// population's total leaves when the older ones are counted: so births are the growth and the deaths
// together, and the total still follows the region's own course (sim/world.hpp).
//
// People who move (between regions, into the First Centre and out of it) take a slice of every cohort,
// as do the people a disaster takes: no age is spared or favoured, for now. A step of more than the
// oldest cohort's 105 years leaves every cohort born within it, in equal numbers: the steady shape of a
// population that neither grows nor shrinks.
//
// The rest of a cohort's description (§11.1: occupation, household, health) is worked out from its
// ages and its place, not stored: the youngest are cared for, the young learn, the grown work, and the
// old have retired; a household is its adults and the children they care for.
//
// The life table: the survivors of 100,000 born, every five years of age, from the world's life tables
// of the early 2020s, carried a century on (a life expectancy at birth of about 78 years).
#pragma once

#include "core/seed.hpp"
#include "core/time.hpp"
#include "core/types.hpp"

#include <array>
#include <string>

namespace ucbid::sim {

constexpr GameSeconds kCohortYears = 5;
constexpr GameSeconds kCohortSpan = kCohortYears * kYear;
constexpr usize kCohorts = 21; // ages 0 to 4, 5 to 9, ..., 100 to 104

// The survivors at an age (in seconds), of 100,000 born, between the table's ages in a straight line;
// none from 110 years.
i64 survivors(GameSeconds age);

struct Cohorts {
    // How many were born into each cohort: [0] the one being born now (worked out, not kept), [1] the
    // one before it, and so on back.
    std::array<i64, kCohorts> born{};
    bool operator==(const Cohorts&) const = default;

    // The period a time falls in (0 from the start of 2126).
    static i64 period(GameSeconds t);
    // A cohort's mean age at time t: the youngest half of the time since its period began.
    static GameSeconds age(usize k, GameSeconds t);

    // How many are alive in each cohort at time t, out of `total`: the older from the life table, the
    // youngest what is left. If the older come to more than the total (people lost or gone), they are
    // cut in proportion.
    std::array<i64, kCohorts> alive(i64 total, GameSeconds t) const;

    // A new population of `total` at time t, its cohorts born in a shape from the seed: a young one where
    // the region grows fast, an older one where it does not.
    static Cohorts start(i64 total, GameSeconds t, Seed seed);

    // From `from` to `to`: the cohorts the time passes into begin, the youngest closed at what it holds,
    // and the oldest leave the table. `total_from` is the population at `from`; `total_to` at `to`.
    void advance(GameSeconds from, GameSeconds to, i64 total_from, i64 total_to);

    // `people` of a population of `total` leave it, a slice of every cohort; the slice is returned, to
    // be added to where they go (or dropped, for those a disaster takes).
    Cohorts take(i64 people, i64 total);
    void add(const Cohorts& slice);
};

// What a population does, by age (§11.1): its derived occupations.
struct Ages {
    i64 youngest = 0; // under 5: cared for at home and in the nurseries
    i64 learning = 0; // 5 to 19
    i64 working = 0;  // 20 to 64
    i64 retired = 0;  // 65 and over
    i64 total() const { return youngest + learning + working + retired; }
    // People to a household: its adults, and the children they care for (two adults to a family).
    i64 household_tenths() const;
    // The mean age, in tenths of a year.
    i64 mean_age_tenths = 0;
};
Ages ages_of(const std::array<i64, kCohorts>& alive);

// "0 to 4", "100 to 104"
std::string cohort_label(usize k);

} // namespace ucbid::sim
