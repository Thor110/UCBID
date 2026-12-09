// sim: how a region's people grow and shrink (DESIGN.md §11.1; the night's N3).
//
// The stand-in closed every region's gap to what it can carry at a rate of its own. Now the rate is
// the region's own demography: how many children a woman has (the total fertility rate) and how long
// people live (life expectancy at birth), both from its development, as the demographic transition
// has gone everywhere it has been seen (Lee 2003; the UN's World Population Prospects 2024): a
// development index of 0.45 means five or six children and a life of about 55 years; 0.70 about two
// and a half and 70; 0.90 and over, fewer than two and 80 or more.
//
// Development rises (every region closes a share of its distance to 0.950 each century), so fertility
// falls and lives lengthen as the game goes on. Fertility away from replacement (2.1) moves the
// population by about ln(TFR / 2.1) per generation of 29 years; and, over centuries, fertility comes back
// towards replacement (the offset halving every few centuries: no society has been seen to shrink for
// ever, nor to grow for ever). On top of that, room: a region with room to spare fills it, at its own
// pace, and one past what it can carry shrinks back to it.
//
// Together, logistic growth towards a level set by what the region can carry, scaled by how far its
// fertility is below replacement (a region at a TFR of 1.6 settles lower in its room than one at 2.1),
// solved exactly over a step whatever its length: N(t) = K N0 / (N0 + (K − N0) e^(−rt)).
#pragma once

#include "core/fixed.hpp"
#include "core/time.hpp"
#include "core/types.hpp"

namespace ucbid::sim {

constexpr i32 kReplacementTfr = 2100;    // children per woman, in thousandths
constexpr i64 kGenerationYears = 29;     // the mean age of mothers at birth
constexpr i32 kDevelopmentCeiling = 950; // what development rises towards
constexpr i64 kDevelopmentYears = 120;   // the e-folding of its rise
constexpr i64 kTransitionYears = 400;    // the e-folding of fertility's return towards replacement

// Children per woman (thousandths), from development: the transition's curve.
i32 tfr_for(i32 development);
// Life expectancy at birth (tenths of a year), from development.
i32 life_expectancy_for(i32 development);
// Development after so many seconds, from where it started.
i32 development_after(i32 start, GameSeconds since);
// Fertility after so many seconds from the start: the development's, drawn back towards replacement.
i32 tfr_at(i32 development, GameSeconds since_start);

// (ln_fixed is core's now: core/fixed.hpp.)

// What the people do over a step: the rate (per year) the transition alone gives, from fertility.
Fixed natural_rate(i32 tfr_milli);

// A region's people after `years` (a Fixed number of years): `room_rate` is how fast it fills its room
// (per year), `capacity` what it can carry, `tfr_milli` its fertility now. Never below zero.
i64 people_after(i64 people, i64 capacity, Fixed room_rate, i32 tfr_milli, Fixed years);

// The level a region settles at, in its room, at that fertility: all of it at replacement or above;
// less below it, at least three tenths.
i64 settles_at(i64 capacity, Fixed room_rate, i32 tfr_milli);

} // namespace ucbid::sim
