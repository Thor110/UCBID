// view: what the screens ask to be drawn behind them (DESIGN.md §18.4).
//
// The interface decides what is in view (the globe, its camera, the Sun, how bright) and the renderer
// draws it before the interface's own panels and text.
#pragma once

#include "core/types.hpp"
#include "view/camera.hpp"
#include "view/globe.hpp"
#include "view/pit.hpp"

#include <memory>
#include <optional>

namespace ucbid::view {

// What the globe shows (§9.6): the Earth as it looks, or one of the views beneath it.
enum class Layer : u8 { Surface, Geology, Heat, Provenance, Count };
const char* layer_name(Layer layer); // "Surface", "Geology"...

// A camera placed freely: from an eye, at a point, with a direction for up. The menus use it to keep
// the camera still against the Sun while the Earth turns beneath.
struct FreeView {
    V3 eye, target, up{0, 0, 1};
    double fov = 0.75;
};
Frame look_at(const FreeView& v, double width, double height);

struct Scene {
    bool globe = false;
    GlobeCamera camera;           // the player's camera...
    std::optional<FreeView> free; // ...unless a free one is given
    double sky_turn = 0;          // the stars' turn about the pole, radians: they keep still against the Sun
    V3 sun{1, 0, 0};       // towards the Sun, in the Earth's frame
    float fade = 1;        // 0 black to 1 full brightness (the opening, menus)
    bool grid_lines = false; // the cells' edges, close up
    bool stars = true;
    GlobeDetail detail;
    planet::CellId highlight = planet::kNoCell; // the cell under the cursor, outlined
    Layer layer = Layer::Surface;
    u64 planet_seed = 0; // which planet: the Earth when its anchor is loaded, otherwise a stand-in from this seed
    std::shared_ptr<const PitShape> pit; // the First Centre (roadmap step 6), when there is one to draw

    Frame frame(double width, double height) const { return free ? look_at(*free, width, height) : camera.frame(width, height); }
};

} // namespace ucbid::view
