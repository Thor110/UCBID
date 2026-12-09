// baker: shapefiles and dBASE tables (ESRI's Shapefile Technical Description, 1998), and the point index.
#include "baker/shapes.hpp"

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstring>

namespace ucbid::baker {

namespace {

u32 be32(std::span<const u8> b, usize at) {
    return (u32{b[at]} << 24) | (u32{b[at + 1]} << 16) | (u32{b[at + 2]} << 8) | b[at + 3];
}
u32 le32(std::span<const u8> b, usize at) {
    return b[at] | (u32{b[at + 1]} << 8) | (u32{b[at + 2]} << 16) | (u32{b[at + 3]} << 24);
}
u32 le16(std::span<const u8> b, usize at) { return b[at] | (u32{b[at + 1]} << 8); }
double le_double(std::span<const u8> b, usize at) {
    u64 v = 0;
    for (int k = 7; k >= 0; --k) v = (v << 8) | b[at + static_cast<usize>(k)];
    return std::bit_cast<double>(v);
}

std::string trim(std::string s) {
    auto keep = [](char c) { return c != ' ' && c != '\0'; };
    while (!s.empty() && !keep(s.back())) s.pop_back();
    usize i = 0;
    while (i < s.size() && !keep(s[i])) ++i;
    return s.substr(i);
}

} // namespace

Shapes read_shp(std::span<const u8> b) {
    Shapes out;
    if (b.size() < 100 || be32(b, 0) != 9994u) {
        out.error = "not a shapefile";
        return out;
    }
    usize at = 100;
    while (at + 12 <= b.size()) {
        const usize content = static_cast<usize>(be32(b, at + 4)) * 2; // 16-bit words
        const usize rec = at + 8;
        if (rec + content > b.size()) {
            out.error = "a record runs past the end of the file";
            return out;
        }
        Shape s;
        const u32 type = le32(b, rec);
        if (type == 5 || type == 15 || type == 25) { // Polygon, PolygonZ, PolygonM: the same start
            s.min_x = le_double(b, rec + 4);
            s.min_y = le_double(b, rec + 12);
            s.max_x = le_double(b, rec + 20);
            s.max_y = le_double(b, rec + 28);
            const u32 parts = le32(b, rec + 36), points = le32(b, rec + 40);
            const usize pts_at = rec + 44 + 4 * usize{parts};
            if (pts_at + 16 * usize{points} > rec + content) {
                out.error = "a polygon's points run past its record";
                return out;
            }
            for (u32 p = 0; p < parts; ++p) {
                const u32 first = le32(b, rec + 44 + 4 * usize{p});
                const u32 end = p + 1 < parts ? le32(b, rec + 44 + 4 * usize{p + 1}) : points;
                if (first > end || end > points) {
                    out.error = "a polygon's parts are out of order";
                    return out;
                }
                std::vector<Pt> ring;
                ring.reserve(end - first);
                for (u32 i = first; i < end; ++i)
                    ring.push_back({le_double(b, pts_at + 16 * usize{i}), le_double(b, pts_at + 16 * usize{i} + 8)});
                s.rings.push_back(std::move(ring));
            }
        } else if (type != 0) {
            out.error = "shape type " + std::to_string(type) + " is not a polygon";
            return out;
        }
        out.shapes.push_back(std::move(s));
        at = rec + content;
    }
    return out;
}

Table::Table(std::span<const u8> b) : bytes_(b.begin(), b.end()) {
    if (b.size() < 33) {
        error_ = "too short to be a dBASE table";
        return;
    }
    rows_ = le32(b, 4);
    header_ = le16(b, 8);
    record_ = le16(b, 10);
    usize offset = 1; // each record starts with its deletion flag
    for (usize at = 32; at + 32 <= header_ && b[at] != 0x0D; at += 32) {
        Field f;
        f.name = trim(std::string(reinterpret_cast<const char*>(&b[at]), 11));
        f.offset = offset;
        f.length = b[at + 16];
        offset += f.length;
        fields_.push_back(std::move(f));
    }
    if (offset != record_ || header_ + rows_ * record_ > b.size()) error_ = "the table's records do not fit its header";
}

int Table::column(const std::string& field) const {
    for (usize i = 0; i < fields_.size(); ++i)
        if (fields_[i].name == field) return static_cast<int>(i);
    return -1;
}

std::string Table::get(usize row, const std::string& field) const {
    const int c = column(field);
    if (c < 0 || row >= rows_ || !error_.empty()) return {};
    const Field& f = fields_[static_cast<usize>(c)];
    const usize at = header_ + row * record_ + f.offset;
    return trim(std::string(reinterpret_cast<const char*>(&bytes_[at]), f.length));
}

PolygonIndex::PolygonIndex(const std::vector<Shape>& shapes) : squares_(360 * 180) {
    items_.reserve(shapes.size());
    for (usize s = 0; s < shapes.size(); ++s) {
        const Shape& shape = shapes[s];
        Item it{};
        it.min_x = shape.min_x;
        it.min_y = shape.min_y;
        it.max_x = shape.max_x;
        it.max_y = shape.max_y;
        for (const auto& ring : shape.rings)
            for (usize i = 0; ring.size() > 1 && i < ring.size(); ++i) {
                const Pt a = ring[i], c = ring[(i + 1) % ring.size()];
                if (a.y != c.y) it.edges.push_back({a.x, a.y, c.x, c.y});
            }
        // Bands of latitude, about 0.1 degree each, so a query reads few edges.
        const double span = std::max(1e-9, it.max_y - it.min_y);
        const usize bands = std::max<usize>(1, static_cast<usize>(std::ceil(span / 0.1)));
        it.band_height = span / static_cast<double>(bands);
        auto band_of = [&](double y) {
            const double b = std::floor((y - it.min_y) / it.band_height);
            return static_cast<usize>(std::clamp(b, 0.0, static_cast<double>(bands - 1)));
        };
        std::vector<u32> counts(bands + 1, 0);
        for (const Edge& e : it.edges)
            for (usize b = band_of(std::min(e.y0, e.y1)); b <= band_of(std::max(e.y0, e.y1)); ++b) ++counts[b + 1];
        for (usize b = 0; b < bands; ++b) counts[b + 1] += counts[b];
        it.band_start = counts;
        it.band_edges.resize(counts[bands]);
        std::vector<u32> fill(counts.begin(), counts.end() - 1);
        for (usize i = 0; i < it.edges.size(); ++i) {
            const Edge& e = it.edges[i];
            for (usize b = band_of(std::min(e.y0, e.y1)); b <= band_of(std::max(e.y0, e.y1)); ++b)
                it.band_edges[fill[b]++] = static_cast<u32>(i);
        }
        if (!it.edges.empty()) {
            const int x0 = std::clamp(static_cast<int>(std::floor(it.min_x)) + 180, 0, 359);
            const int x1 = std::clamp(static_cast<int>(std::floor(it.max_x)) + 180, 0, 359);
            const int y0 = std::clamp(static_cast<int>(std::floor(it.min_y)) + 90, 0, 179);
            const int y1 = std::clamp(static_cast<int>(std::floor(it.max_y)) + 90, 0, 179);
            for (int y = y0; y <= y1; ++y)
                for (int x = x0; x <= x1; ++x) squares_[static_cast<usize>(y * 360 + x)].push_back(static_cast<u32>(s));
        }
        items_.push_back(std::move(it));
    }
}

bool PolygonIndex::inside(const Item& it, double x, double y) const {
    if (x < it.min_x || x > it.max_x || y < it.min_y || y > it.max_y) return false;
    const usize bands = it.band_start.size() - 1;
    const double bf = std::floor((y - it.min_y) / it.band_height);
    const usize b = static_cast<usize>(std::clamp(bf, 0.0, static_cast<double>(bands - 1)));
    bool in = false;
    for (u32 k = it.band_start[b]; k < it.band_start[b + 1]; ++k) {
        const Edge& e = it.edges[it.band_edges[k]];
        if ((e.y0 > y) != (e.y1 > y)) {
            const double xi = e.x0 + (y - e.y0) * (e.x1 - e.x0) / (e.y1 - e.y0);
            if (xi > x) in = !in;
        }
    }
    return in;
}

int PolygonIndex::find(double lng, double lat) const {
    const int x = std::clamp(static_cast<int>(std::floor(lng)) + 180, 0, 359);
    const int y = std::clamp(static_cast<int>(std::floor(lat)) + 90, 0, 179);
    for (u32 s : squares_[static_cast<usize>(y * 360 + x)])
        if (inside(items_[s], lng, lat)) return static_cast<int>(s);
    return -1;
}

} // namespace ucbid::baker
