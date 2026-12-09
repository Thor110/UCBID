#include "gen/track.hpp"

#include <algorithm>
#include <cmath>

namespace ucbid::gen {

Track track_for(u8 arc_index, u8 from, const planet::EarthMap& earth, const olap::Layout& layout) {
    Track t;
    if (arc_index >= olap::arcs().size()) return t;
    const olap::Arc& arc = olap::arcs()[arc_index];
    if (from != arc.from && from != arc.to) return t;
    const bool reversed = from != arc.from;
    civic::LineFacts& f = t.facts;
    f.arc = arc_index;
    f.from = from;
    f.to = reversed ? arc.from : arc.to;
    f.length_m = olap::arc_length_m(arc.angle_nd);

    // the points: every 5 km or a little less, both ends included
    const i64 n = std::max<i64>(1, (f.length_m + kTrackStepM - 1) / kTrackStepM);
    const planet::Earth& e = earth.data();
    constexpr double kRad = 3.14159265358979323846 / 180e9; // nanodegrees to radians, for the cell lookup only
    t.points.reserve(static_cast<usize>(n + 1));
    for (i64 i = 0; i <= n; ++i) {
        TrackPoint p;
        p.along_m = f.length_m * i / n;
        const i64 angle = arc.angle_nd * i / n;
        p.at = lat_lng_of(layout.along(arc, reversed ? arc.angle_nd - angle : angle));
        const planet::CellId cell =
            earth.grid().cell_at({static_cast<double>(p.at.lat) * kRad, static_cast<double>(p.at.lng) * kRad}, 5);
        if (const auto k = earth.index_of(cell)) {
            p.ground_m = e.elevation[*k];
            p.land = e.land[*k] != 0;
        }
        t.points.push_back(p);
    }

    // the guideway: under the ground by its cover, no steeper than the grade, as high as both allow
    const usize m = t.points.size();
    std::vector<i64> level(m);
    for (usize i = 0; i < m; ++i) level[i] = i64{t.points[i].ground_m} - civic::kLineCoverM;
    for (usize i = 1; i < m; ++i) {
        const i64 rise = (t.points[i].along_m - t.points[i - 1].along_m) * civic::kLineGradePm / 1000;
        level[i] = std::min(level[i], level[i - 1] + rise);
    }
    for (usize i = m - 1; i-- > 0;) {
        const i64 rise = (t.points[i + 1].along_m - t.points[i].along_m) * civic::kLineGradePm / 1000;
        level[i] = std::min(level[i], level[i + 1] + rise);
    }
    f.deepest_m = f.highest_m = static_cast<i32>(level[0]);
    for (usize i = 0; i < m; ++i) {
        t.points[i].level_m = static_cast<i32>(level[i]);
        f.deepest_m = std::min(f.deepest_m, t.points[i].level_m);
        f.highest_m = std::max(f.highest_m, t.points[i].level_m);
        if (i > 0) {
            const i64 run = t.points[i].along_m - t.points[i - 1].along_m;
            const i64 climb = std::llabs(level[i] - level[i - 1]);
            if (run > 0) f.grade_pm = std::max(f.grade_pm, static_cast<i32>((climb * 1000 + run - 1) / run));
        }
    }

    // land and sea, a step at a time (each step as the point it ends at); the longest stretch of sea;
    // and the stations along each stretch of land
    i64 sea_run = 0, land_run = 0, land_from = 0;
    auto close_land = [&](i64 end) {
        if (land_run >= kStopRunM) {
            const i64 count = std::max<i64>(1, land_run / civic::kLineStopEveryM);
            for (i64 k = 0; k < count; ++k) t.stops_m.push_back(land_from + land_run * (2 * k + 1) / (2 * count));
        }
        land_run = 0;
        land_from = end;
    };
    for (usize i = 1; i < m; ++i) {
        const i64 step = t.points[i].along_m - t.points[i - 1].along_m;
        if (t.points[i].land) {
            f.land_m += step;
            if (land_run == 0) land_from = t.points[i - 1].along_m;
            land_run += step;
            sea_run = 0;
        } else {
            f.sea_m += step;
            sea_run += step;
            f.longest_sea_m = std::max(f.longest_sea_m, sea_run);
            if (land_run > 0) close_land(t.points[i].along_m);
        }
    }
    if (land_run > 0) close_land(f.length_m);
    f.stops = static_cast<i32>(t.stops_m.size());
    return t;
}

} // namespace ucbid::gen
