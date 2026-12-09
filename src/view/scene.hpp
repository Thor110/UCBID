// view: what the screens ask to be drawn behind them (DESIGN.md §18.4).
//
// The interface decides what is in view (the globe, its camera, the Sun, how bright) and the renderer
// draws it before the interface's own panels and text.
#pragma once

#include "core/types.hpp"
#include "view/camera.hpp"
#include "view/globe.hpp"

namespace ucbid::view {

struct Scene {
    bool globe = false;
    GlobeCamera camera;
    V3 sun{1, 0, 0};       // towards the Sun, in the Earth's frame
    float fade = 1;        // 0 black to 1 full brightness (the opening, menus)
    bool grid_lines = false; // the cells' edges, close up
    bool stars = true;
    GlobeDetail detail;
    planet::CellId highlight = planet::kNoCell; // the cell under the cursor, outlined
    u64 planet_seed = 0; // which planet: until the baker brings the Earth (step 4), a stand-in from this seed
};

} // namespace ucbid::view
