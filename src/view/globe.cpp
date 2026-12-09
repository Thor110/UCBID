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

CellShape& GlobeView::shape(planet::CellId id) {
    auto it = cache_.find(id);
    if (it != cache_.end()) return it->second;
    CellShape s;
    s.id = id;
    s.resolution = grid_.resolution(id);
    const planet::LatLng c = grid_.centre_latlng(id);
    s.centre = unit_from(c.lat, c.lng);
    for (const planet::LatLng& p : grid_.corners(id)) s.corners.push_back(unit_from(p.lat, p.lng));
    look_->paint(id, s.resolution, s.centre, s.corners, s.colour, s.corner_colours);
    for (Rgb& k : s.corner_colours)
        k = {0.4f * s.colour.r + 0.6f * k.r, 0.4f * s.colour.g + 0.6f * k.g, 0.4f * s.colour.b + 0.6f * k.b};
    // the time spent making shapes this frame, looked at now and then
    if (budget_ > 0 && (++made_ & 15) == 0 &&
        std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - started_).count() > budget_)
        out_of_time_ = true;
    return cache_.emplace(id, std::move(s)).first->second;
}

void GlobeView::collect(const Frame& frame, const GlobeDetail& detail, std::vector<const CellShape*>& under,
                        std::vector<const CellShape*>& cells) {
    under.clear();
    cells.clear();
    // Shapes are cheap to make again; the cache is emptied only here, between frames, because the lists
    // hold pointers into it (which growing the map leaves valid).
    if (cache_.size() > 400000) cache_.clear();
    started_ = std::chrono::steady_clock::now();
    made_ = 0;
    out_of_time_ = false;
    budget_ = detail.new_shape_ms;
    const double d = length(frame.eye);
    const double horizon_cos = 1.0 / d; // the cosine of the angle from the eye's direction to the horizon
    for (planet::CellId base : grid_.base_cells()) visit(base, frame, detail, horizon_cos, under, cells);
}

bool GlobeView::ready(const CellShape& s) const {
    if (s.children.empty()) return false;
    for (planet::CellId k : s.children)
        if (cache_.find(k) == cache_.end()) return false;
    return true;
}

void GlobeView::visit(planet::CellId id, const Frame& frame, const GlobeDetail& detail, double horizon_cos,
                      std::vector<const CellShape*>& under, std::vector<const CellShape*>& cells) {
    // (a reference into the cache stays good as the cache grows below: its nodes never move)
    CellShape& s = shape(id);
    const int res = s.resolution;
    const double r = radius_[static_cast<usize>(res)];

    // beyond the horizon? (the angle from the eye's direction to the cell, less its radius)
    const V3 eye_dir = normalise(frame.eye);
    const double ang = std::acos(clampd(dot(s.centre, eye_dir), -1, 1));
    if (ang - r > std::acos(clampd(horizon_cos, -1, 1))) return;
    // outside the view's sides?
    if (!frame.sees(s.centre, 2 * std::sin(r / 2) + 1e-6)) return;

    // how big it looks: its typical edge over its distance
    const V3 to_eye = frame.eye - s.centre;
    const double dist = std::max(length(to_eye), frame.near);
    // seen at a slant towards the horizon a cell is foreshortened: it looks smaller by about the root
    // of the cosine (one of its two directions shrinks)
    const double slant = std::max(dot(s.centre, to_eye) / dist, 0.05);
    const double px = (r / 2.5) * frame.focal / dist * std::sqrt(slant);
    bool split = res < detail.max_resolution && (res < detail.min_resolution || px > detail.cell_px);
    // Out of time for new shapes this frame: a cell whose children aren't all made yet is drawn whole,
    // and split in a later frame. The detail fills in over a few frames; no frame waits for it.
    if (split && res >= detail.min_resolution && out_of_time_ && !ready(s)) split = false;
    if (!split) {
        bool facing = frame.faces(s.centre);
        for (usize i = 0; !facing && i < s.corners.size(); ++i) facing = frame.faces(s.corners[i]);
        if (facing) cells.push_back(&s);
        return;
    }
    if (res >= detail.min_resolution) under.push_back(&s);
    if (s.children.empty()) s.children = grid_.children(id, res + 1);
    for (planet::CellId k : s.children) visit(k, frame, detail, horizon_cos, under, cells);
}

} // namespace ucbid::view
