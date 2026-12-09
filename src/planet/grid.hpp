// planet: the game's own grid interface (DESIGN.md §9.3, §16.3).
//
// The hexagonal grid is H3, used only behind this interface so it can be replaced without touching the
// rest. The simulation handles cell indices (64-bit integers) and integer coordinates only.
//
// The grid's geometry (a cell's centre and corners, the cell at a latitude and longitude) is worked out
// in floating point, as H3 does it, and floating point can differ in its last bits between systems. So
// it is for drawing, picking with the mouse, and the baker, which works it out once and stores the
// result (roadmap step 4); it never feeds a kept result of the simulation directly. The topology
// (parents, children, neighbours, counts) is exact everywhere.
#pragma once

#include "core/types.hpp"
#include "core/vec.hpp"

#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace ucbid::planet {

using CellId = u64; // an H3 index on Earth; any 64-bit identifier on another grid
constexpr CellId kNoCell = 0;

// Resolutions used by the game (H3's): 5 ≈ 252 km² (sector blocks), 7 ≈ 5.2 km² (districts),
// 9 ≈ 0.1 km² (blocks).
enum class Resolution : int { Sector = 5, District = 7, Block = 9 };

// Radians. For drawing and the baker only (see above).
struct LatLng {
    double lat = 0, lng = 0;
};

// The sphere the grid is drawn on: H3's (the authalic radius, a sphere with the Earth's area).
constexpr double kEarthRadiusKm = 6371.007180918475;
constexpr i64 kEarthRadiusMm = 6371007181;

class Grid {
public:
    virtual ~Grid() = default;

    // topology: exact
    virtual int max_resolution() const = 0;
    virtual bool valid(CellId cell) const = 0;
    virtual int resolution(CellId cell) const = 0;
    virtual bool is_pentagon(CellId cell) const = 0;
    virtual u64 cell_count(int resolution) const = 0;
    virtual std::vector<CellId> base_cells() const = 0; // the coarsest cells, which cover the planet
    virtual CellId parent(CellId cell, int resolution) const = 0;
    virtual std::vector<CellId> children(CellId cell, int resolution) const = 0;
    virtual CellId centre_child(CellId cell, int resolution) const = 0; // the child at the cell's middle
    virtual std::vector<CellId> neighbours(CellId cell) const = 0; // 6, or 5 round a pentagon
    virtual std::string to_string(CellId cell) const = 0;         // H3's form: "85283473fffffff"
    virtual std::optional<CellId> parse(const std::string& text) const = 0;

    // geometry: floating point (see above)
    virtual LatLng centre_latlng(CellId cell) const = 0;
    virtual std::vector<LatLng> corners(CellId cell) const = 0; // in order round the cell
    virtual CellId cell_at(LatLng where, int resolution) const = 0;
    virtual double typical_edge_km(int resolution) const = 0;

    // A cell's centre on the sphere, Earth-centred, in millimetres (rounded from the geometry above).
    Vec3i centre(CellId cell) const;
};

// The H3 grid of the Earth (H3 4.6.0).
std::unique_ptr<Grid> make_h3_grid();

// A point on the sphere in millimetres from latitude and longitude, and the latitude and longitude of
// a direction; for drawing and the baker.
Vec3i to_millimetres(LatLng where);
LatLng to_latlng(double x, double y, double z);

} // namespace ucbid::planet
