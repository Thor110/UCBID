// planet: the game's own grid interface (DESIGN.md §9.3, §16.3).
//
// The hexagonal grid is H3, used only behind this interface so it can be replaced without touching the
// rest. The simulation handles cell indices (64-bit integers) and integer coordinates only; turning
// latitude and longitude into cells is the baker's job, done once. H3 itself arrives with the globe
// (roadmap step 3); until then this is the contract the rest of the code is written against.
#pragma once

#include "core/types.hpp"
#include "core/vec.hpp"

#include <vector>

namespace ucbid::planet {

using CellId = u64; // an H3 index on Earth; any 64-bit identifier on another grid

// Resolutions used by the game (H3's): 5 ≈ 252 km² (sector blocks), 7 ≈ 5.2 km² (districts),
// 9 ≈ 0.1 km² (blocks).
enum class Resolution : int { Sector = 5, District = 7, Block = 9 };

class Grid {
public:
    virtual ~Grid() = default;
    virtual bool valid(CellId cell) const = 0;
    virtual int resolution(CellId cell) const = 0;
    virtual CellId parent(CellId cell, int resolution) const = 0;
    virtual std::vector<CellId> neighbours(CellId cell) const = 0;
    virtual Vec3i centre(CellId cell) const = 0; // Earth-centred, millimetres
};

} // namespace ucbid::planet
