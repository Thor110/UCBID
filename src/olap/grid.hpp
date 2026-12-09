// olap: the far end-game (DESIGN.md §15). Ported from Potentia's Pages/space/physics.js in roadmap
// step 16; for now, the facts of the OLAP grid that the tests hold the code to (§15.1, IDEAS §8.5).
#pragma once

namespace ucbid::olap {

// Nine great-circle rings meeting at 26 stations: 6 where four rings cross, 12 where two do, 8 where
// three do. Every pair of the 36 pairs of rings crosses twice: 72 crossings = 6x6 + 12x1 + 8x3.
struct GridFacts {
    static constexpr int kRings = 9;
    static constexpr int kStations = 26;
    static constexpr int kQuadStations = 6;
    static constexpr int kDualStations = 12;
    static constexpr int kTriStations = 8;
    static constexpr int kLandStationsDefault = 13; // in the default orientation (§6.1)
};

// The number of ring-pair crossings a station of n rings accounts for: n choose 2.
constexpr int crossings_at(int rings_meeting) { return rings_meeting * (rings_meeting - 1) / 2; }

// Checks the facts above against each other (used by the tests).
bool grid_facts_consistent();

} // namespace ucbid::olap
