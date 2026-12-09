// baker: the rock at the surface (GLiM) and the plates (PB2002).
//
// Rock: GLiM's grid is half a degree (about 55 km at the equator), coarser than the anchor's cells, so
// a cell takes the pixel its centre is in. Along the coasts a land cell's centre can fall in a pixel
// GLiM left empty (it maps the land, and its pixels are the sea's where the sea has most of them): such
// a cell takes the commonest class among the nearest pixels that have one, and is marked inferred.
//
// Plates: each cell takes the plate its centre is on. Boundaries: PB2002 digitised every boundary as
// steps of some tens of kilometres, each with its class (ridge, transform, subduction zone...), the
// plates' relative velocity there and, at sea, the sea floor's age. Each step marks the cells it passes
// through; then the distance from every cell to the nearest step is found across the grid, centre to
// centre (a shortest-path search, so it is a path's length, a few per cent over the straight line).
// For the nearest spreading ridge the path goes only through the sea, as the sea floor spread from it.
#include "baker/geology.hpp"

#include "baker/json.hpp"
#include "baker/parallel.hpp"
#include "baker/shapes.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <map>
#include <optional>
#include <queue>

namespace ucbid::baker {

namespace {

constexpr double kDeg = 3.14159265358979323846 / 180.0;

struct Unit {
    double x = 0, y = 0, z = 0;
};

Unit unit_of(planet::LatLng ll) {
    return {std::cos(ll.lat) * std::cos(ll.lng), std::cos(ll.lat) * std::sin(ll.lng), std::sin(ll.lat)};
}

double km_between(const Unit& a, const Unit& b) {
    const double dx = a.x - b.x, dy = a.y - b.y, dz = a.z - b.z;
    const double chord = std::sqrt(dx * dx + dy * dy + dz * dz);
    return 2 * std::asin(std::min(1.0, chord / 2)) * planet::kEarthRadiusKm;
}

// Cells to their places in the canonical order, by binary search.
class Lookup {
public:
    explicit Lookup(const std::vector<planet::CellId>& cells) {
        sorted_.reserve(cells.size());
        for (usize i = 0; i < cells.size(); ++i) sorted_.emplace_back(cells[i], static_cast<u32>(i));
        std::sort(sorted_.begin(), sorted_.end());
    }
    std::optional<u32> operator()(planet::CellId c) const {
        const auto it = std::lower_bound(sorted_.begin(), sorted_.end(), std::pair<planet::CellId, u32>{c, 0});
        if (it == sorted_.end() || it->first != c) return std::nullopt;
        return it->second;
    }

private:
    std::vector<std::pair<planet::CellId, u32>> sorted_;
};

planet::BoundaryKind kind_of(const std::string& step_class) {
    using K = planet::BoundaryKind;
    if (step_class == "OSR") return K::SpreadingRidge;
    if (step_class == "OTF") return K::OceanicTransform;
    if (step_class == "OCB") return K::OceanicConvergent;
    if (step_class == "SUB") return K::Subduction;
    if (step_class == "CRB") return K::ContinentalRift;
    if (step_class == "CTF") return K::ContinentalTransform;
    if (step_class == "CCB") return K::ContinentalConvergent;
    return K::None;
}

std::vector<Pt> ring_of(const Json& coords) {
    std::vector<Pt> ring;
    ring.reserve(coords.size());
    for (const Json& p : coords.array()) ring.push_back({p[0].number(), p[1].number()});
    return ring;
}

void add_polygon(Shape& s, const Json& polygon) {
    for (const Json& r : polygon.array()) {
        std::vector<Pt> ring = ring_of(r);
        if (ring.size() < 3) continue;
        if (s.rings.empty()) {
            s.min_x = s.max_x = ring.front().x;
            s.min_y = s.max_y = ring.front().y;
        }
        for (const Pt& p : ring) {
            s.min_x = std::min(s.min_x, p.x);
            s.max_x = std::max(s.max_x, p.x);
            s.min_y = std::min(s.min_y, p.y);
            s.max_y = std::max(s.max_y, p.y);
        }
        s.rings.push_back(std::move(ring));
    }
}

// The shortest paths through the grid from the seeded cells, each cell taking its nearest seed's value.
// may_enter(i) says whether a path may reach cell i, may_leave(i) whether it may go on from it (the
// seeds are always reached, and always left).
template <class MayEnter, class MayLeave>
void spread(const std::vector<planet::CellId>& cells, const planet::Grid& grid, const Lookup& lookup,
            const std::vector<Unit>& centre, const std::vector<u16>& seed, const MayEnter& may_enter,
            const MayLeave& may_leave, std::vector<u16>& nearest, std::vector<u16>& km) {
    const usize n = cells.size();
    std::vector<double> dist(n, -1);
    nearest.assign(n, 0);
    km.assign(n, 65535);
    using Item = std::pair<double, u32>; // ties go to the lower index, so the answer is always the same
    std::priority_queue<Item, std::vector<Item>, std::greater<Item>> open;
    for (u32 i = 0; i < n; ++i)
        if (seed[i]) {
            dist[i] = 0;
            nearest[i] = seed[i];
            open.push({0.0, i});
        }
    std::vector<bool> done(n, false);
    while (!open.empty()) {
        const auto [d, i] = open.top();
        open.pop();
        if (done[i]) continue;
        done[i] = true;
        km[i] = static_cast<u16>(std::min(65534.0, std::round(d)));
        if (!seed[i] && !may_leave(i)) continue;
        for (planet::CellId nb : grid.neighbours(cells[i])) {
            const auto j = lookup(nb);
            if (!j || done[*j] || !may_enter(*j)) continue;
            const double dj = d + km_between(centre[i], centre[*j]);
            if (dist[*j] < 0 || dj < dist[*j] || (dj == dist[*j] && nearest[i] < nearest[*j])) {
                dist[*j] = dj;
                nearest[*j] = nearest[i];
                open.push({dj, *j});
            }
        }
    }
}

} // namespace

void AsciiGrid::locate(double lng, double lat, i64& col, i64& row) const {
    col = static_cast<i64>(std::floor((lng - west) / cell));
    row = static_cast<i64>(std::floor((south + cell * rows - lat) / cell));
}

i32 AsciiGrid::pixel(i64 col, i64 row) const {
    if (row < 0 || row >= static_cast<i64>(rows) || cols == 0) return nodata;
    col %= static_cast<i64>(cols);
    if (col < 0) col += cols;
    return values[static_cast<usize>(row) * cols + static_cast<usize>(col)];
}

i32 AsciiGrid::at(double lng, double lat) const {
    i64 c, r;
    locate(lng, lat, c, r);
    return pixel(c, r);
}

AsciiGrid read_ascii_grid(std::span<const u8> text) {
    AsciiGrid g;
    const std::string s(text.begin(), text.end());
    usize at = 0;
    auto word = [&]() -> std::string {
        while (at < s.size() && std::isspace(static_cast<unsigned char>(s[at]))) ++at;
        const usize start = at;
        while (at < s.size() && !std::isspace(static_cast<unsigned char>(s[at]))) ++at;
        return s.substr(start, at - start);
    };
    double xll = 0, yll = 0;
    bool centred = false;
    for (int k = 0; k < 6; ++k) {
        std::string key = word();
        const std::string value = word();
        for (char& c : key) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        const double v = std::strtod(value.c_str(), nullptr);
        if (key == "ncols") g.cols = static_cast<u32>(v);
        else if (key == "nrows") g.rows = static_cast<u32>(v);
        else if (key == "xllcorner") xll = v;
        else if (key == "yllcorner") yll = v;
        else if (key == "xllcenter") xll = v, centred = true;
        else if (key == "yllcenter") yll = v, centred = true;
        else if (key == "cellsize") g.cell = v;
        else if (key == "nodata_value") g.nodata = static_cast<i32>(v);
        else {
            g.error = "an unknown header line: " + key;
            return g;
        }
    }
    if (g.cols == 0 || g.rows == 0 || g.cell <= 0) {
        g.error = "the grid's header is incomplete";
        return g;
    }
    g.west = centred ? xll - g.cell / 2 : xll;
    g.south = centred ? yll - g.cell / 2 : yll;
    g.values.reserve(usize{g.cols} * g.rows);
    while (g.values.size() < usize{g.cols} * g.rows) {
        const std::string w = word();
        if (w.empty()) {
            g.error = "the grid ends early";
            return g;
        }
        g.values.push_back(static_cast<i32>(std::strtol(w.c_str(), nullptr, 10)));
    }
    return g;
}

void bake_rock(planet::Earth& e, const std::vector<planet::CellId>& cells, const planet::Grid& grid,
               const AsciiGrid& glim, const Log& log) {
    const usize n = cells.size();
    e.rock.assign(n, planet::glim::None);
    auto usable = [&](i32 v) { return v >= 1 && v < planet::glim::Count && v != planet::glim::NoData; };
    usize measured = 0, inferred = 0, missing = 0;
    for (usize i = 0; i < n; ++i) {
        if (!e.land[i]) continue;
        const planet::LatLng c = grid.centre_latlng(cells[i]);
        const double lng = c.lng / kDeg, lat = c.lat / kDeg;
        const i32 v = glim.at(lng, lat);
        if (usable(v)) {
            e.rock[i] = static_cast<u8>(v);
            ++measured;
            continue;
        }
        // the nearest ring of pixels with any class: its commonest (the lowest class on a tie)
        i64 col, row;
        glim.locate(lng, lat, col, row);
        u8 found = 0;
        for (i64 radius = 1; radius <= 3 && !found; ++radius) {
            int count[planet::glim::Count] = {};
            for (i64 dr = -radius; dr <= radius; ++dr)
                for (i64 dc = -radius; dc <= radius; ++dc) {
                    if (std::max(std::llabs(dr), std::llabs(dc)) != radius) continue;
                    const i32 p = glim.pixel(col + dc, row + dr);
                    if (usable(p)) ++count[p];
                }
            int best = 0;
            for (int k = 1; k < planet::glim::Count; ++k)
                if (count[k] > count[best]) best = k;
            if (best) found = static_cast<u8>(best);
        }
        if (found) {
            e.rock[i] = static_cast<u8>(found | planet::glim::kInferred);
            ++inferred;
        } else {
            ++missing;
        }
    }
    log("GLiM: " + std::to_string(measured) + " land cells measured, " + std::to_string(inferred) +
        " inferred from the nearest pixels, " + std::to_string(missing) + " with no class within three pixels");
}

bool bake_plates(planet::Earth& e, const std::vector<planet::CellId>& cells, const planet::Grid& grid,
                 std::span<const u8> plates_json, std::span<const u8> steps_json, unsigned threads, const Log& log,
                 std::string& error) {
    std::string why;
    const auto plates = Json::parse(plates_json, &why);
    if (!plates) {
        error = "the plates' GeoJSON: " + why;
        return false;
    }
    const auto steps = Json::parse(steps_json, &why);
    if (!steps) {
        error = "the boundary steps' GeoJSON: " + why;
        return false;
    }

    // ------------------------------------------------------------ the plates, sorted by code
    std::map<std::string, std::string> names;
    for (const Json& f : (*plates)["features"].array()) {
        const std::string code = f["properties"]["Code"].string();
        if (code.empty()) continue;
        names[code] = f["properties"]["PlateName"].string();
    }
    if (names.empty() || names.size() > 255) {
        error = "the plates' GeoJSON holds " + std::to_string(names.size()) + " plates";
        return false;
    }
    e.plates = {{"", ""}};
    std::map<std::string, u8> plate_by_code;
    for (const auto& [code, name] : names) {
        plate_by_code[code] = static_cast<u8>(e.plates.size());
        e.plates.push_back({code, name});
    }
    // a plate split at the antimeridian comes as two features with one code: each its own shape here
    std::vector<Shape> shapes;
    std::vector<u8> plate_of_shape;
    for (const Json& f : (*plates)["features"].array()) {
        const std::string code = f["properties"]["Code"].string();
        const Json& g = f["geometry"];
        Shape s;
        if (g["type"].string() == "Polygon") add_polygon(s, g["coordinates"]);
        else if (g["type"].string() == "MultiPolygon")
            for (const Json& poly : g["coordinates"].array()) add_polygon(s, poly);
        if (code.empty() || s.rings.empty()) continue;
        shapes.push_back(std::move(s));
        plate_of_shape.push_back(plate_by_code[code]);
    }

    const usize n = cells.size();
    std::vector<Unit> centre(n);
    e.latitude.assign(n, 0);
    e.plate.assign(n, 0);
    {
        const PolygonIndex index(shapes);
        constexpr usize kChunk = 4096;
        parallel_for((n + kChunk - 1) / kChunk, threads, [&](usize chunk, unsigned) {
            for (usize i = chunk * kChunk; i < std::min(n, (chunk + 1) * kChunk); ++i) {
                const planet::LatLng c = grid.centre_latlng(cells[i]);
                centre[i] = unit_of(c);
                e.latitude[i] = static_cast<i8>(std::lround(c.lat / kDeg));
                const int k = index.find(c.lng / kDeg, c.lat / kDeg);
                if (k >= 0) e.plate[i] = plate_of_shape[static_cast<usize>(k)];
            }
        });
    }
    const Lookup lookup(cells);
    // the few centres on no plate (slivers between the polygons) take a neighbour's, round by round
    usize orphans = 0;
    for (u8 p : e.plate) orphans += p == 0;
    const usize first_orphans = orphans;
    for (int round = 0; round < 32 && orphans; ++round) {
        std::vector<u8> next = e.plate;
        for (usize i = 0; i < n; ++i) {
            if (e.plate[i]) continue;
            for (planet::CellId nb : grid.neighbours(cells[i]))
                if (const auto j = lookup(nb); j && e.plate[*j]) {
                    next[i] = std::max(next[i], e.plate[*j]); // the same answer whatever the neighbours' order
                }
        }
        e.plate.swap(next);
        orphans = 0;
        for (u8 p : e.plate) orphans += p == 0;
    }
    log("PB2002: " + std::to_string(e.plates.size() - 1) + " plates; " + std::to_string(first_orphans) +
        " cells' centres on no plate's polygon took a neighbour's" +
        (orphans ? " (" + std::to_string(orphans) + " still on none)" : std::string()));

    // ------------------------------------------------------------ the boundary steps, in the file's order
    e.boundaries = {{}};
    std::vector<u16> seed_all(n, 0), seed_ridge(n, 0);
    usize ridges = 0;
    for (const Json& f : (*steps)["features"].array()) {
        if (e.boundaries.size() >= 65535) {
            error = "too many boundary steps";
            return false;
        }
        const Json& p = f["properties"];
        planet::EarthBoundary b;
        const std::string bound = p["PLATEBOUND"].string();
        const usize dash = bound.find_first_of("-/\\");
        if (dash != std::string::npos) {
            const auto a = plate_by_code.find(bound.substr(0, dash));
            const auto z = plate_by_code.find(bound.substr(dash + 1));
            if (a != plate_by_code.end()) b.plate_a = a->second;
            if (z != plate_by_code.end()) b.plate_b = z->second;
        }
        b.kind = kind_of(p["STEPCLASS"].string());
        b.velocity = static_cast<u16>(std::clamp<i64>(std::llround(p["VELOCITYLE"].number() * 10), 0, 65535));
        b.age = p.has("SEAFLOORAG") ? static_cast<i16>(std::clamp<i64>(std::llround(p["SEAFLOORAG"].number() * 10), -1, 32767))
                                    : i16{-1};
        const u16 id = static_cast<u16>(e.boundaries.size());
        e.boundaries.push_back(b);
        if (b.kind == planet::BoundaryKind::SpreadingRidge) ++ridges;

        // the cells the step passes through, its points joined every kilometre or so
        const Json& coords = f["geometry"]["coordinates"];
        for (usize k = 0; k < coords.size(); ++k) {
            const Pt a{coords[k][0].number(), coords[k][1].number()};
            const Pt z = k + 1 < coords.size() ? Pt{coords[k + 1][0].number(), coords[k + 1][1].number()} : a;
            const double span = std::max(std::fabs(z.x - a.x), std::fabs(z.y - a.y));
            const int pieces = std::max(1, static_cast<int>(std::ceil(span / 0.01)));
            for (int q = 0; q < pieces; ++q) {
                const double t = static_cast<double>(q) / pieces;
                const planet::CellId c =
                    grid.cell_at({(a.y + (z.y - a.y) * t) * kDeg, (a.x + (z.x - a.x) * t) * kDeg}, e.resolution);
                const auto i = lookup(c);
                if (!i) continue;
                if (!seed_all[*i]) seed_all[*i] = id;
                if (b.kind == planet::BoundaryKind::SpreadingRidge && !seed_ridge[*i]) seed_ridge[*i] = id;
            }
        }
    }
    usize seeded = 0;
    for (u16 s : seed_all) seeded += s != 0;
    log("PB2002: " + std::to_string(e.boundaries.size() - 1) + " boundary steps (" + std::to_string(ridges) +
        " on spreading ridges) through " + std::to_string(seeded) + " cells");

    spread(cells, grid, lookup, centre, seed_all, [](u32) { return true; }, [](u32) { return true; }, e.edge, e.edge_km);
    log("PB2002: every cell's distance to the nearest boundary");
    // Islands on oceanic crust (Hawaii, the Azores, Mauritius...): a piece of land of no more than 600
    // cells (about 150,000 km²) whose sea, within three cells of its shore, is mostly deeper than 2,000 m.
    e.island.assign(n, 0);
    std::vector<u8> seen(n, 0);
    usize islands = 0, island_cells = 0;
    std::vector<u32> piece, ring, next;
    std::vector<u32> touched;
    std::vector<u8> mark(n, 0);
    for (u32 start = 0; start < n; ++start) {
        if (!e.land[start] || seen[start]) continue;
        piece.assign(1, start);
        seen[start] = 1;
        for (usize k = 0; k < piece.size() && piece.size() <= 600; ++k)
            for (planet::CellId nb : grid.neighbours(cells[piece[k]]))
                if (const auto j = lookup(nb); j && e.land[*j] && !seen[*j]) {
                    seen[*j] = 1;
                    piece.push_back(*j);
                }
        if (piece.size() > 600) {
            // a continent or a large island: mark the rest of it seen without looking further
            for (usize k = 0; k < piece.size(); ++k)
                for (planet::CellId nb : grid.neighbours(cells[piece[k]]))
                    if (const auto j = lookup(nb); j && e.land[*j] && !seen[*j]) {
                        seen[*j] = 1;
                        piece.push_back(*j);
                    }
            continue;
        }
        usize sea_cells = 0, deep = 0;
        touched.clear();
        ring = piece;
        for (u32 i : piece) mark[i] = 1, touched.push_back(i);
        for (int step = 0; step < 3; ++step) {
            next.clear();
            for (u32 i : ring)
                for (planet::CellId nb : grid.neighbours(cells[i]))
                    if (const auto j = lookup(nb); j && !mark[*j] && !e.land[*j]) {
                        mark[*j] = 1;
                        touched.push_back(*j);
                        next.push_back(*j);
                        ++sea_cells;
                        deep += e.elevation[*j] < -2000;
                    }
            ring.swap(next);
        }
        for (u32 i : touched) mark[i] = 0;
        if (sea_cells > 0 && deep * 2 >= sea_cells) {
            ++islands;
            island_cells += piece.size();
            for (u32 i : piece) e.island[i] = 1;
        }
    }
    log("islands on oceanic crust: " + std::to_string(islands) + ", " + std::to_string(island_cells) + " cells");

    // through the sea, and onto the shores it reaches, but not on across the land, except an island of
    // oceanic crust, which the sea floor carried there
    const auto sea = [&](u32 i) { return (!e.land[i] && e.elevation[i] < 0) || e.island[i]; };
    spread(cells, grid, lookup, centre, seed_ridge, [](u32) { return true; }, sea, e.ridge, e.ridge_km);
    usize reached = 0;
    for (u16 r : e.ridge) reached += r != 0;
    log("PB2002: " + std::to_string(reached) + " cells reached from a spreading ridge through the sea");

    return true;
}

} // namespace ucbid::baker
