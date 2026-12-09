// view: which cells of the globe to draw, and at what detail (DESIGN.md §9.3, §16.3).
//
// From the 122 base cells of the grid, each cell in sight is split into its children while it would
// still look bigger on the screen than the detail asked for, so the detail follows the camera:
// coarse cells for the whole globe, fine ones close up, and fine near and coarse far when the camera
// is tilted towards the horizon. Hexagons don't nest exactly inside their parents (no hexagon grid
// can), so where a cell is split it is drawn underneath its children too, and no gap can open between
// a split cell and a neighbour that isn't.
#pragma once

#include "planet/grid.hpp"
#include "view/camera.hpp"
#include "view/look.hpp"

#include <chrono>
#include <memory>
#include <unordered_map>
#include <vector>

namespace ucbid::view {

struct CellShape {
    planet::CellId id = planet::kNoCell;
    int resolution = 0;
    V3 centre;               // on the unit sphere
    std::vector<V3> corners; // in order round the cell
    Rgb colour;              // by day, at the centre
    std::vector<Rgb> corner_colours; // by day, at each corner: blended with the centre's, so the ground
                                     // shades smoothly while the cells still show
    std::vector<planet::CellId> children; // filled when first split
};

struct GlobeDetail {
    double cell_px = 14;  // split a cell while it would look bigger than this on the screen
    int min_resolution = 2; // round enough for the whole globe
    int max_resolution = 9; // blocks (§9.4)
    // The time a frame may spend making new cells' shapes, in milliseconds; past it, cells not yet made
    // wait for the next frame and their parents are drawn meanwhile. 0: no limit.
    double new_shape_ms = 0;
};

class GlobeView {
public:
    GlobeView(const planet::Grid& grid, std::shared_ptr<const PlanetLook> look);

    // The cells to draw this frame: `under` first (split cells, beneath their children), then `cells`.
    void collect(const Frame& frame, const GlobeDetail& detail, std::vector<const CellShape*>& under,
                 std::vector<const CellShape*>& cells);

    CellShape& shape(planet::CellId id);
    const planet::Grid& grid() const { return grid_; }
    const PlanetLook& look() const { return *look_; }
    usize cached() const { return cache_.size(); }

private:
    const planet::Grid& grid_;
    std::shared_ptr<const PlanetLook> look_;
    std::unordered_map<planet::CellId, CellShape> cache_;
    std::vector<double> radius_; // a generous angular radius of a cell, by resolution

    std::chrono::steady_clock::time_point started_;
    u32 made_ = 0;
    double budget_ = 0;
    bool out_of_time_ = false;
    bool ready(const CellShape& s) const;

    void visit(planet::CellId id, const Frame& frame, const GlobeDetail& detail, double horizon_cos,
               std::vector<const CellShape*>& under, std::vector<const CellShape*>& cells);
};

} // namespace ucbid::view
