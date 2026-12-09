// civic: the research tree (DESIGN.md §11.8; the night's N5).
//
// Research opens new methods, each grounded and said to be so: established (done today, at scale),
// demonstrated (shown to work, not yet at scale) or speculative (physics, not yet engineering). Nothing
// in it breaks physics (Edward, 9 December 2026); fusion is in, because it is becoming real.
//
// A topic costs researcher-years (how much work it is) and takes at least so many years whatever is
// put into it (the experiments, the prototypes, the plants that must be built and run to learn from:
// no amount of people makes a fusion plant in a year). The researchers are the planet's: a share of the
// shareholders works on the AI's programme (half a researcher in a thousand people; the world had about
// 1.4 in a thousand in the 2020s, on everything), more as the Research & Learning committee trusts the
// AI. They work on one topic at a time, the player's choice or else the first open one in the tree's
// order; once a topic's work is done they move on, and it is ready when its least time has also passed.
//
// Effects are what the simulation reads: a cheaper diet, fewer dead in a pandemic, more asteroids
// turned aside. Some topics only open others (fusion's steps); some open what is still to be built
// (the end-game's); one, the space elevator's cable, may turn out impossible: the seed decides, as the
// design leaves it an open question (§22).
#pragma once

#include "core/types.hpp"

#include <array>
#include <span>
#include <string_view>

namespace ucbid::civic {

enum class Grounding : u8 { Established, Demonstrated, Speculative };
const char* grounding_name(Grounding g); // "established"

enum class Effect : u8 {
    None,              // opens others only
    MicrobialScale,    // microbial protein in every deep farm (the start's)
    BetterLeds,        // the deep farms' light to food from 1.5% to 2.5%
    Electrosynthetic,  // food without plants: 0.7 kW a person
    PandemicPrep,      // vaccines in a hundred days: a pandemic takes half as many
    Warnings,          // warnings everywhere: the local hazards take a fifth fewer
    PlanetaryDefence,  // more found asteroids turned aside
    SeawaterUranium,   // uranium from the sea, for the reactors
    FastReactors,      // breeders: a hundred times the energy from the same uranium
    Fusion,            // fusion power plants
    Storage,           // storage in the caverns: air and water under pressure
    Recycling,         // recovery to 99%
    FasterBoring,      // continuous boring and electric fleets
    Cable,             // the elevator's cable (the seed decides whether it can be made)
    MassDrivers,       // launch accelerators (§15.4)
    Neutrino,          // the alignment network's signals (§15.3)
    Flywheels,         // flywheel storage at scale (§15.2)
};

struct Topic {
    std::string_view id;     // "fusion_gain"
    std::string_view name;   // "Fusion: a plant's gain above one"
    std::string_view field;  // "Energy"
    Grounding grounding;
    i64 cost_ry;             // researcher-years
    i32 least_years;         // the least time it takes, whatever is put into it
    std::array<u8, 3> needs; // the topics it needs first (kNone where none)
    Effect effect;
    std::string_view what;   // what it opens, in a line
    std::string_view source; // where the figures come from
};

constexpr u8 kNone = 255;
std::span<const Topic> topics();
constexpr usize kTopics = 20;
// By id; kNone if there is none.
u8 topic_by_id(std::string_view id);

// Researchers on the AI's programme, for a world of so many shareholders and a committee's trust.
i64 researchers(i64 shareholders, i32 research_trust);

} // namespace ucbid::civic
