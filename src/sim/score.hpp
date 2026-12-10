// sim: the scoreboard (DESIGN.md §5; roadmap step 13).
//
// Whatever the ending, the game closes on a scoreboard of the whole reign; before then, the same
// figures stand as the scoreboard so far (L). Worked out from the world, not stored:
//
//   - lives saved: the people in habitats that keep themselves, and their share of all alive;
//   - lives lost, and to what (sim/horizon.hpp's Loss);
//   - time survived: how far towards the horizon;
//   - resources used: the rock dug, what was recovered and composted, and the old cities' stock drawn
//     and left;
//   - the population over the game (from the stone's snapshots), the grid's completeness, the Sun.
//   The AI's trust comes with the General Meeting (step 14).
#pragma once

#include "sim/world.hpp"

#include <array>
#include <vector>

namespace ucbid::sim {

struct Score {
    Ending ending = Ending::None;
    GameSeconds time = 0, horizon = 0;
    i64 alive = 0, saved = 0;
    i64 saved_ppm = 0; // of those alive, in millionths
    std::array<i64, kLosses> lost{};
    i64 lost_total = 0;
    i64 dug_t = 0;          // the pit and the ring lines' bores
    i64 recovered_t = 0;    // by the recycling centre, and composted
    i64 legacy_drawn_t = 0, legacy_left_t = 0;
    i32 arcs = 0;           // of the OLAP grid's 72, in service
    i64 sun_ppm = 1'000'000;
    u8 stages = 0;
    // the AI's trust (step 14): the General Meeting's, the committees' mean, the mandate, the meetings
    // held and how many AIs have served
    i32 trust = 50, committee_trust = 50;
    civic::Mandate mandate = civic::Mandate::Standard;
    u32 meetings = 0, ais = 1;
    // the far end-game (roadmap 16): the asteroid passes made, the orbit, the sunlight it gives, and the
    // people gone to the stars (their own line: saved only if a ship is known to arrive, which no one
    // here will know)
    i64 passes = 0;
    i64 orbit_micro_au = 1'000'000, far_micro_au = 1'000'000;
    i64 sunlight_ppm = 1'000'000;
    i64 colonists = 0;
    struct Point {
        GameSeconds time = 0;
        i64 population = 0;
    };
    std::vector<Point> curve; // the start, every snapshot, and now
};

Score score(const World& world);

} // namespace ucbid::sim
