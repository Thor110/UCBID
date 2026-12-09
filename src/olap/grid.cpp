#include "olap/grid.hpp"

namespace ucbid::olap {

bool grid_facts_consistent() {
    using G = GridFacts;
    const int stations = G::kQuadStations + G::kDualStations + G::kTriStations;
    const int pairs = G::kRings * (G::kRings - 1) / 2;
    const int crossings = G::kQuadStations * crossings_at(4) + G::kDualStations * crossings_at(2) +
                          G::kTriStations * crossings_at(3);
    return stations == G::kStations && crossings == pairs * 2;
}

} // namespace ucbid::olap
