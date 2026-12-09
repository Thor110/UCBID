// sim: relief cities, invitations and the community engagement units (DESIGN.md §11.10; the night's N11).
//
// While the underground is built, most of humanity lives at the surface, much of it on the coasts. The
// best strategy is to head for high ground: a relief city (a work like any other, put to the committees,
// three years to build) holds a million people on high, safe ground in a region.
//
//   - People are invited, never ordered. Each relief city has a relief centre, which trains the region's
//     community engagement units from its own people: 40 units a year, up to 400 a city. A unit reaches
//     20,000 people a year (meetings, visits, the region's own media), warns them honestly of what is
//     coming, and invites them.
//   - Whether they come depends on the place: of those reached, a share accepts each year. It is higher
//     the more the place struggles (its development), the more it is at risk (its low coast, the sea
//     already lost, the disasters of the last ten years), and the more the people trust the AI's word
//     (Culture & Learning's trust); honest warnings (the research) make it a quarter more. At most a
//     tenth of a region moves in a year.
//   - In a relief city people are off the coasts and the flood plains: the local disasters do not reach
//     them; the world's (an impact's winter, a pandemic) reach them as they would a developed place.
//   - Relief cities are temporary by design: the First Centre takes its new residents from the relief
//     cities first, the fullest first, and then from its own region.
//   - Those still at the surface at the horizon, in a relief city or not, count as having stayed.
#pragma once

#include "sim/hazards.hpp"

namespace ucbid::sim {

constexpr i64 kReliefCapacity = 1'000'000;  // people a relief city holds
constexpr i64 kUnitsPerCityYear = 40;
constexpr i64 kMostUnitsPerCity = 400;
constexpr i64 kReachPerUnitYear = 20'000;   // people a unit reaches a year
constexpr i64 kUnitPeople = 12;             // a unit's people
constexpr i32 kReliefPerRegion = 3;         // relief cities a region can have

// The units a relief city has trained, `years` after it opened (whole years).
i64 units_after(i64 years);
// Of those reached, the share who accept in a year, in thousandths.
i64 willing_permille(const RegionProfile& p, i64 sea_permille, i64 recent_loss_ppm, i32 trust, bool honest);
// People moving to a region's relief cities in `dt` seconds: their reach times the share who accept,
// at most a tenth of the region a year and the room there is; `rem` carries what is below a person.
i64 movers(i64 units, i64 willing, i64 population, i64 room, GameSeconds dt, i64& rem);

} // namespace ucbid::sim
