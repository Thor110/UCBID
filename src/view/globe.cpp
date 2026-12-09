#include "view/globe.hpp"

#include <algorithm>

namespace ucbid::view {

GlobeView::GlobeView(const planet::Grid& grid, std::shared_ptr<const PlanetLook> look)
    : grid_(grid), look_(std::move(look)) {
    for (int r = 0; r <= grid_.max_resolution(); ++r)
        // H3's cells vary in size by about two across the sphere, and children reach a little outside
        // their parents: two and a half average edges is safely round any cell and its children.
        radius_.push_back(grid_.typical_edge_km(r) * 2.5 / kEarthRadiusKm);
}

const CellShape& GlobeView::shape(planet::CellId id) {
    auto it = cache_.find(id);
    if (it != cache_.end()) return it->second;
    CellShape s;
    s.id = id;
    s.resolution = grid_.resolution(id);
    const planet::LatLng c = grid_.centre_latlng(id);
    s.centre = unit_from(c.lat, c.lng);
    for (const planet::LatLng& p : grid_.corners(id)) s.corners.push_back(unit_from(p.lat, p.lng));
    s.colour = look_->colour(s.centre, s.resolution);
    for (const V3& corner : s.corners) {
        const Rgb k = look_->colour(corner, s.resolution);
        s.corner_colours.push_back({0.4f * s.colour.r + 0.6f * k.r, 0.4f * s.colour.g + 0.6f * k.g,
                                    0.4f * s.colour.b + 0.6f * k.b});
    }
    return cache_.emplace(id, std::move(s)).first->second;
}

void GlobeView::collect(const Frame& frame, const GlobeDetail& detail, std::vector<const CellShape*>& under,
                        std::vector<const CellShape*>& cells) {
    under.clear();
    cells.clear();
    // Shapes are cheap to make again; the cache is emptied only here, between frames, because the lists
    // hold pointers into it (which growing the map leaves valid).
    if (cache_.size() > 400000) cache_.clear();
    const double d = length(frame.eye);
    const double horizon_cos = 1.0 / d; // the cosine of the angle from the eye's direction to the horizon
    for (planet::CellId base : grid_.base_cells()) visit(base, frame, detail, horizon_cos, under, cells);
}

void GlobeView::visit(planet::CellId id, const Frame& frame, const GlobeDetail& detail, double horizon_cos,
                      std::vector<const CellShape*>& under, std::vector<const CellShape*>& cells) {
    const int res = shape(id).resolution;
    const V3 centre = shape(id).centre;
    const double r = radius_[static_cast<usize>(res)];

    // beyond the horizon? (the angle from the eye's direction to the cell, less its radius)
    const V3 eye_dir = normalise(frame.eye);
    const double ang = std::acos(clampd(dot(centre, eye_dir), -1, 1));
    if (ang - r > std::acos(clampd(horizon_cos, -1, 1))) return;
    // outside the view's sides?
    if (!frame.sees(centre, 2 * std::sin(r / 2) + 1e-6)) return;

    // how big it looks: its typical edge over its distance
    const V3 to_eye = frame.eye - centre;
    const double dist = std::max(length(to_eye), frame.near);
    // seen at a slant towards the horizon a cell is foreshortened: it looks smaller by about the root
    // of the cosine (one of its two directions shrinks)
    const double slant = std::max(dot(centre, to_eye) / dist, 0.05);
    const double px = (r / 2.5) * frame.focal / dist * std::sqrt(slant);
    const bool split = res < detail.max_resolution && (res < detail.min_resolution || px > detail.cell_px);
    if (!split) {
        const CellShape& s = shape(id);
        bool facing = frame.faces(s.centre);
        for (usize i = 0; !facing && i < s.corners.size(); ++i) facing = frame.faces(s.corners[i]);
        if (facing) cells.push_back(&s);
        return;
    }
    if (res >= detail.min_resolution) under.push_back(&shape(id));
    if (shape(id).children.empty()) {
        auto kids = grid_.children(id, res + 1);
        cache_[id].children = std::move(kids);
    }
    const std::vector<planet::CellId> kids = shape(id).children; // (a copy: the map grows below)
    for (planet::CellId k : kids) visit(k, frame, detail, horizon_cos, under, cells);
}

} // namespace ucbid::view
