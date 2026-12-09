// gen: people drawn by address (DESIGN.md §11.1, §13.5; roadmap step 10).
//
// People are addressed, not stored. A place's population is held as cohorts (sim/people.hpp); close up,
// a person is drawn from them by the world's seed, the place and an index: the same address always
// gives the same person, with the same name, age, household, home and work. Only what changes about a
// person would be stored, against their address; nothing does yet.
//
// Names come from the naming traditions of the country the place is in (Natural Earth's country codes):
// common given names and family names of each tradition, in its own order (the family name first in
// Chinese, Japanese, Korean, Vietnamese and Hungarian), with the family name's feminine form where the
// language has one (Ivanov and Ivanova, Kowalski and Kowalska, Papadopoulos and Papadopoulou). They are
// spelled in the Latin alphabet, as the interface's font has no other for now.
#pragma once

#include "core/seed.hpp"
#include "core/types.hpp"

#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace ucbid::gen {

enum class Tradition : u8 {
    English, Nordic, Finnic, German, Dutch, French, Spanish, Portuguese, Italian, EastSlavic, WestSlavic,
    SouthSlavic, Greek, Hungarian, Romanian, Baltic, Arabic, Persian, Turkic, SouthAsian, Chinese, Japanese,
    Korean, Vietnamese, Thai, Malay, Filipino, WestAfrican, EastAfrican, SouthernAfrican, Ethiopian, Hebrew,
    Mongolian, Count
};
const char* tradition_name(Tradition t); // "English", ...
// The tradition of a country, by its ISO 3166 alpha-3 code ("FIN"); English where none is set down.
Tradition tradition_of(std::string_view country_code);

// The work a person of working age may be drawn to, and how many in a hundred do it.
struct Job {
    std::string what; // "on the terrace farms"
    i32 weight = 1;
};

struct Person {
    std::string given, family;
    std::string name; // in the tradition's order
    bool female = false;
    i32 age = 0;       // years
    i32 household = 1; // people, themselves among them
    std::string work;  // "at school", "retired", or one of the jobs
};

// The person at `index` of a place (`address`: its cell, say): their age from how many are alive in each
// five-year band (`alive`, youngest first), their household about `household_tenths` / 10, their work
// from `jobs` while of working age, and their name from `tradition`.
Person person_at(Seed seed, u64 address, u64 index, std::span<const i64> alive, i64 household_tenths,
                 std::span<const Job> jobs, Tradition tradition);

} // namespace ucbid::gen
