// planet: the Earth anchor's file format (see earth.hpp).
//
// Little-endian throughout, written and read byte by byte, so it is the same file on every system.
//
//   "UCBIDEAR"  u32 format  u32 resolution  u64 cells
//   text notice
//   varint n, then n sources: id, title, version, file, sha256, licence, credit (text each)
//   varint n, then n continents: name
//   varint n, then n countries: code, name, varint continent
//   varint n, then n regions: code, name, kind, varint country
//   varint n, then n plates: code, name
//   varint n, then n boundary steps: varint plate a, varint plate b, varint kind, varint velocity,
//                                    zigzag age
//   fourteen columns, each: text name, varint length in bytes, then its bytes:
//     elevation  zigzag varints, each the difference from the cell before
//     lowest     varints, elevation - lowest
//     highest    varints, highest - elevation
//     land, country, region  runs: (varint value, varint length) until every cell is covered
//     latitude, rock, plate, edge  runs (latitude zigzagged)
//     edge_km    zigzag varints, each the difference from the cell before
//     ridge      runs
//     ridge_km   zigzag varints, each the difference from the cell before
//     island     runs
//   u64 digest (Earth::digest)
//
// Text is a varint length and UTF-8 bytes. Varints are LEB128: seven bits a byte, low bits first.
#include "planet/earth.hpp"

#include "core/hash.hpp"

#include <algorithm>
#include <fstream>
#include <iterator>
#include <type_traits>

namespace ucbid::planet {

namespace {

constexpr char kMagic[8] = {'U', 'C', 'B', 'I', 'D', 'E', 'A', 'R'};

class Writer {
public:
    std::vector<u8> out;
    void byte(u8 b) { out.push_back(b); }
    void u32le(u32 v) {
        for (int k = 0; k < 4; ++k) byte(static_cast<u8>(v >> (8 * k)));
    }
    void u64le(u64 v) {
        for (int k = 0; k < 8; ++k) byte(static_cast<u8>(v >> (8 * k)));
    }
    void varint(u64 v) {
        while (v >= 0x80) {
            byte(static_cast<u8>(v | 0x80));
            v >>= 7;
        }
        byte(static_cast<u8>(v));
    }
    void zigzag(i64 v) { varint((static_cast<u64>(v) << 1) ^ static_cast<u64>(v >> 63)); }
    void text(const std::string& s) {
        varint(s.size());
        out.insert(out.end(), s.begin(), s.end());
    }
    void column(const std::string& name, const std::vector<u8>& bytes) {
        text(name);
        varint(bytes.size());
        out.insert(out.end(), bytes.begin(), bytes.end());
    }
};

class Reader {
public:
    explicit Reader(std::span<const u8> in) : in_(in) {}
    bool failed() const { return failed_; }
    bool at_end() const { return pos_ == in_.size(); }

    u8 byte() {
        if (pos_ >= in_.size()) {
            failed_ = true;
            return 0;
        }
        return in_[pos_++];
    }
    u32 u32le() {
        u32 v = 0;
        for (int k = 0; k < 4; ++k) v |= u32{byte()} << (8 * k);
        return v;
    }
    u64 u64le() {
        u64 v = 0;
        for (int k = 0; k < 8; ++k) v |= u64{byte()} << (8 * k);
        return v;
    }
    u64 varint() {
        u64 v = 0;
        for (int shift = 0; shift < 64; shift += 7) {
            const u8 b = byte();
            v |= u64{static_cast<u8>(b & 0x7F)} << shift;
            if ((b & 0x80) == 0) return v;
        }
        failed_ = true;
        return 0;
    }
    i64 zigzag() {
        const u64 v = varint();
        return static_cast<i64>(v >> 1) ^ -static_cast<i64>(v & 1);
    }
    std::string text() {
        const u64 n = varint();
        if (n > in_.size() - pos_) {
            failed_ = true;
            return {};
        }
        std::string s(reinterpret_cast<const char*>(in_.data() + pos_), static_cast<usize>(n));
        pos_ += static_cast<usize>(n);
        return s;
    }
    std::span<const u8> bytes(u64 n) {
        if (n > in_.size() - pos_) {
            failed_ = true;
            return {};
        }
        auto s = in_.subspan(pos_, static_cast<usize>(n));
        pos_ += static_cast<usize>(n);
        return s;
    }

private:
    std::span<const u8> in_;
    usize pos_ = 0;
    bool failed_ = false;
};

template <class T>
std::vector<u8> runs(const std::vector<T>& v) {
    Writer w;
    usize i = 0;
    while (i < v.size()) {
        usize j = i + 1;
        while (j < v.size() && v[j] == v[i]) ++j;
        w.varint(static_cast<u64>(v[i]));
        w.varint(j - i);
        i = j;
    }
    return std::move(w.out);
}

template <class T>
bool unruns(std::span<const u8> bytes, usize n, u64 max_value, std::vector<T>& out) {
    Reader r(bytes);
    out.clear();
    out.reserve(n);
    while (out.size() < n) {
        const u64 value = r.varint(), length = r.varint();
        if (r.failed() || value > max_value || length == 0 || length > n - out.size()) return false;
        out.insert(out.end(), static_cast<usize>(length), static_cast<T>(value));
    }
    return r.at_end();
}

i16 to_i16(i64 v) { return static_cast<i16>(std::clamp<i64>(v, -32768, 32767)); }

} // namespace

const char* boundary_name(BoundaryKind kind) {
    switch (kind) {
    case BoundaryKind::SpreadingRidge: return "a spreading ridge";
    case BoundaryKind::OceanicTransform: return "an oceanic transform fault";
    case BoundaryKind::OceanicConvergent: return "an oceanic convergent boundary";
    case BoundaryKind::Subduction: return "a subduction zone";
    case BoundaryKind::ContinentalRift: return "a continental rift";
    case BoundaryKind::ContinentalTransform: return "a continental transform fault";
    case BoundaryKind::ContinentalConvergent: return "a continental collision";
    default: return "no boundary";
    }
}

u64 Earth::digest() const {
    Hasher h;
    h.add(u64{kFormat}).add(static_cast<i64>(resolution)).add(notice);
    h.add(u64{sources.size()});
    for (const EarthSource& s : sources)
        h.add(s.id).add(s.title).add(s.version).add(s.file).add(s.sha256).add(s.licence).add(s.credit);
    h.add(u64{continents.size()});
    for (const std::string& c : continents) h.add(c);
    h.add(u64{countries.size()});
    for (const EarthCountry& c : countries) h.add(c.code).add(c.name).add(u64{c.continent});
    h.add(u64{regions.size()});
    for (const EarthRegion& r : regions) h.add(r.code).add(r.name).add(r.kind).add(u64{r.country});
    h.add(u64{plates.size()});
    for (const EarthPlate& p : plates) h.add(p.code).add(p.name);
    h.add(u64{boundaries.size()});
    for (const EarthBoundary& b : boundaries)
        h.add((u64{b.plate_a} << 40) | (u64{b.plate_b} << 32) | (u64{static_cast<u8>(b.kind)} << 16) | u64{b.velocity})
            .add(static_cast<i64>(b.age));
    h.add(u64{size()});
    for (usize i = 0; i < size(); ++i) {
        // packed, one value per cell, so the digest is quick over two million cells
        const u64 heights = (u64{static_cast<u16>(elevation[i])} << 32) | (u64{static_cast<u16>(lowest[i])} << 16) |
                            u64{static_cast<u16>(highest[i])};
        const u64 places = (u64{land[i]} << 32) | (u64{country[i]} << 16) | u64{region[i]};
        const u64 ground = (u64{static_cast<u8>(latitude[i])} << 32) | (u64{island[i]} << 16) | (u64{rock[i]} << 8) |
                           u64{plate[i]};
        const u64 edges = (u64{edge[i]} << 48) | (u64{edge_km[i]} << 32) | (u64{ridge[i]} << 16) | u64{ridge_km[i]};
        h.add(heights).add(places).add(ground).add(edges);
    }
    return h.digest();
}

std::vector<CellId> canonical_cells(const Grid& grid, int resolution) {
    std::vector<CellId> out;
    out.reserve(static_cast<usize>(grid.cell_count(resolution)));
    for (CellId base : grid.base_cells()) {
        const auto kids = grid.children(base, resolution);
        out.insert(out.end(), kids.begin(), kids.end());
    }
    return out;
}

std::vector<u8> encode_earth(const Earth& e) {
    Writer w;
    for (char c : kMagic) w.byte(static_cast<u8>(c));
    w.u32le(Earth::kFormat);
    w.u32le(static_cast<u32>(e.resolution));
    w.u64le(e.size());
    w.text(e.notice);
    w.varint(e.sources.size());
    for (const EarthSource& s : e.sources) {
        w.text(s.id);
        w.text(s.title);
        w.text(s.version);
        w.text(s.file);
        w.text(s.sha256);
        w.text(s.licence);
        w.text(s.credit);
    }
    w.varint(e.continents.size());
    for (const std::string& c : e.continents) w.text(c);
    w.varint(e.countries.size());
    for (const EarthCountry& c : e.countries) {
        w.text(c.code);
        w.text(c.name);
        w.varint(c.continent);
    }
    w.varint(e.regions.size());
    for (const EarthRegion& r : e.regions) {
        w.text(r.code);
        w.text(r.name);
        w.text(r.kind);
        w.varint(r.country);
    }
    w.varint(e.plates.size());
    for (const EarthPlate& p : e.plates) {
        w.text(p.code);
        w.text(p.name);
    }
    w.varint(e.boundaries.size());
    for (const EarthBoundary& b : e.boundaries) {
        w.varint(b.plate_a);
        w.varint(b.plate_b);
        w.varint(static_cast<u8>(b.kind));
        w.varint(b.velocity);
        w.zigzag(b.age);
    }

    auto deltas = [](const auto& values) {
        Writer d;
        i64 before = 0;
        for (const auto v : values) {
            d.zigzag(static_cast<i64>(v) - before);
            before = static_cast<i64>(v);
        }
        return std::move(d.out);
    };
    Writer col;
    i64 prev = 0;
    for (i16 v : e.elevation) {
        col.zigzag(i64{v} - prev);
        prev = v;
    }
    w.column("elevation", col.out);
    col.out.clear();
    for (usize i = 0; i < e.size(); ++i) col.varint(static_cast<u64>(i64{e.elevation[i]} - e.lowest[i]));
    w.column("lowest", col.out);
    col.out.clear();
    for (usize i = 0; i < e.size(); ++i) col.varint(static_cast<u64>(i64{e.highest[i]} - e.elevation[i]));
    w.column("highest", col.out);
    w.column("land", runs(e.land));
    w.column("country", runs(e.country));
    w.column("region", runs(e.region));
    {
        std::vector<u8> zigzagged(e.latitude.size());
        for (usize i = 0; i < e.latitude.size(); ++i)
            zigzagged[i] = static_cast<u8>((static_cast<u8>(e.latitude[i]) << 1) ^ static_cast<u8>(e.latitude[i] >> 7));
        w.column("latitude", runs(zigzagged));
    }
    w.column("rock", runs(e.rock));
    w.column("plate", runs(e.plate));
    w.column("edge", runs(e.edge));
    w.column("edge_km", deltas(e.edge_km));
    w.column("ridge", runs(e.ridge));
    w.column("ridge_km", deltas(e.ridge_km));
    w.column("island", runs(e.island));
    w.u64le(e.digest());
    return std::move(w.out);
}

EarthLoad decode_earth(std::span<const u8> bytes, const Grid& grid) {
    EarthLoad out;
    auto fail = [&](const std::string& why) {
        out.earth.reset();
        out.error = why;
        return out;
    };
    Reader r(bytes);
    for (char c : kMagic)
        if (r.byte() != static_cast<u8>(c)) return fail("not an Earth anchor");
    Earth e;
    const u32 format = r.u32le();
    if (format != Earth::kFormat)
        return fail("the anchor is format " + std::to_string(format) + "; this build reads format " +
                    std::to_string(Earth::kFormat));
    e.resolution = static_cast<int>(r.u32le());
    if (e.resolution < 0 || e.resolution > grid.max_resolution()) return fail("the anchor's resolution is out of range");
    const u64 n = r.u64le();
    if (n != grid.cell_count(e.resolution)) return fail("the anchor's cell count does not match the grid");
    e.notice = r.text();
    const u64 nsources = r.varint();
    for (u64 i = 0; i < nsources && !r.failed(); ++i) {
        EarthSource s;
        s.id = r.text();
        s.title = r.text();
        s.version = r.text();
        s.file = r.text();
        s.sha256 = r.text();
        s.licence = r.text();
        s.credit = r.text();
        e.sources.push_back(std::move(s));
    }
    const u64 ncontinents = r.varint();
    for (u64 i = 0; i < ncontinents && !r.failed(); ++i) e.continents.push_back(r.text());
    const u64 ncountries = r.varint();
    for (u64 i = 0; i < ncountries && !r.failed(); ++i) {
        EarthCountry c;
        c.code = r.text();
        c.name = r.text();
        c.continent = static_cast<u16>(r.varint());
        if (c.continent >= ncontinents) return fail("a country's continent is out of range");
        e.countries.push_back(std::move(c));
    }
    const u64 nregions = r.varint();
    for (u64 i = 0; i < nregions && !r.failed(); ++i) {
        EarthRegion g;
        g.code = r.text();
        g.name = r.text();
        g.kind = r.text();
        g.country = static_cast<u16>(r.varint());
        if (g.country >= ncountries) return fail("a region's country is out of range");
        e.regions.push_back(std::move(g));
    }
    const u64 nplates = r.varint();
    for (u64 i = 0; i < nplates && !r.failed(); ++i) {
        EarthPlate p;
        p.code = r.text();
        p.name = r.text();
        e.plates.push_back(std::move(p));
    }
    const u64 nboundaries = r.varint();
    for (u64 i = 0; i < nboundaries && !r.failed(); ++i) {
        EarthBoundary b;
        const u64 a = r.varint(), z = r.varint(), kind = r.varint(), velocity = r.varint();
        const i64 age = r.zigzag();
        if (a >= nplates || z >= nplates || kind >= static_cast<u64>(BoundaryKind::Count) || velocity > 65535 ||
            age < -32768 || age > 32767)
            return fail("a boundary step is out of range");
        b.plate_a = static_cast<u8>(a);
        b.plate_b = static_cast<u8>(z);
        b.kind = static_cast<BoundaryKind>(kind);
        b.velocity = static_cast<u16>(velocity);
        b.age = static_cast<i16>(age);
        e.boundaries.push_back(b);
    }
    if (r.failed() || ncountries > 65535 || nregions > 65535 || nplates > 256 || nboundaries > 65535)
        return fail("the anchor's tables are damaged");

    auto column = [&](const char* name) -> std::span<const u8> {
        if (r.text() != name) {
            r.bytes(~u64{0}); // marks the reader failed
            return {};
        }
        return r.bytes(r.varint());
    };
    const usize cells = static_cast<usize>(n);
    {
        Reader c(column("elevation"));
        e.elevation.resize(cells);
        i64 prev = 0;
        for (usize i = 0; i < cells; ++i) {
            prev += c.zigzag();
            e.elevation[i] = to_i16(prev);
        }
        if (c.failed() || !c.at_end()) return fail("the elevation column is damaged");
    }
    {
        Reader c(column("lowest"));
        e.lowest.resize(cells);
        for (usize i = 0; i < cells; ++i) e.lowest[i] = to_i16(e.elevation[i] - static_cast<i64>(c.varint()));
        if (c.failed() || !c.at_end()) return fail("the lowest column is damaged");
    }
    {
        Reader c(column("highest"));
        e.highest.resize(cells);
        for (usize i = 0; i < cells; ++i) e.highest[i] = to_i16(e.elevation[i] + static_cast<i64>(c.varint()));
        if (c.failed() || !c.at_end()) return fail("the highest column is damaged");
    }
    if (!unruns(column("land"), cells, 1, e.land)) return fail("the land column is damaged");
    if (!unruns(column("country"), cells, ncountries - (ncountries ? 1 : 0), e.country))
        return fail("the country column is damaged");
    if (!unruns(column("region"), cells, nregions - (nregions ? 1 : 0), e.region))
        return fail("the region column is damaged");
    auto undeltas = [&](const char* name, i64 lo, i64 hi, auto& values) {
        Reader c(column(name));
        values.resize(cells);
        i64 v = 0;
        for (usize i = 0; i < cells; ++i) {
            v += c.zigzag();
            if (v < lo || v > hi) return false;
            values[i] = static_cast<std::remove_reference_t<decltype(values[i])>>(v);
        }
        return !c.failed() && c.at_end();
    };
    {
        std::vector<u8> zigzagged;
        if (!unruns(column("latitude"), cells, 180, zigzagged)) return fail("the latitude column is damaged");
        e.latitude.resize(cells);
        for (usize i = 0; i < cells; ++i)
            e.latitude[i] = static_cast<i8>((zigzagged[i] >> 1) ^ -(zigzagged[i] & 1));
    }
    if (!unruns(column("rock"), cells, 0xFF, e.rock)) return fail("the rock column is damaged");
    for (u8 k : e.rock)
        if ((k & glim::kClassMask) >= glim::Count || (k & ~(glim::kClassMask | glim::kInferred)) != 0)
            return fail("the rock column is damaged");
    if (!unruns(column("plate"), cells, nplates - (nplates ? 1 : 0), e.plate)) return fail("the plate column is damaged");
    if (!unruns(column("edge"), cells, nboundaries - (nboundaries ? 1 : 0), e.edge))
        return fail("the edge column is damaged");
    if (!undeltas("edge_km", 0, 65535, e.edge_km)) return fail("the edge_km column is damaged");
    if (!unruns(column("ridge"), cells, nboundaries - (nboundaries ? 1 : 0), e.ridge))
        return fail("the ridge column is damaged");
    if (!undeltas("ridge_km", 0, 65535, e.ridge_km)) return fail("the ridge_km column is damaged");
    if (!unruns(column("island"), cells, 1, e.island)) return fail("the island column is damaged");
    const u64 digest = r.u64le();
    if (r.failed() || !r.at_end()) return fail("the anchor is damaged or cut short");
    if (digest != e.digest()) return fail("the anchor's digest does not match its contents");
    out.earth = std::move(e);
    return out;
}

EarthLoad load_earth(const std::string& path, const Grid& grid) {
    std::ifstream f(path, std::ios::binary);
    if (!f) return {std::nullopt, "cannot open " + path};
    const std::vector<u8> bytes((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    EarthLoad l = decode_earth(bytes, grid);
    if (!l.earth) l.error = path + ": " + l.error;
    return l;
}

EarthMap::EarthMap(const Grid& grid, Earth earth)
    : grid_(grid), earth_(std::move(earth)), cells_(canonical_cells(grid, earth_.resolution)) {
    // H3's canonical order is its indices' own order, so the cells can be searched as they are; a sorted
    // copy is kept only for a grid whose order differs.
    if (!std::is_sorted(cells_.begin(), cells_.end())) {
        sorted_.reserve(cells_.size());
        for (usize i = 0; i < cells_.size(); ++i) sorted_.emplace_back(cells_[i], static_cast<u32>(i));
        std::sort(sorted_.begin(), sorted_.end());
    }

    // Sectors, numbered as they are first met in canonical order. A resolution-3 block's cells come
    // together in that order, and hold few regions, so a short list of the block's sectors suffices.
    sector_of_.resize(cells_.size());
    std::vector<std::pair<u16, u32>> open; // (region, sector) in the current block
    CellId open_block = kNoCell;
    for (usize i = 0; i < cells_.size(); ++i) {
        const CellId block = grid.parent(cells_[i], kSectorResolution);
        if (block != open_block) {
            open.clear();
            open_block = block;
        }
        const u16 region = earth_.region.empty() ? u16{0} : earth_.region[i];
        u32 sector = 0;
        bool found = false;
        for (const auto& [r, k] : open)
            if (r == region) {
                sector = k;
                found = true;
                break;
            }
        if (!found) {
            sector = static_cast<u32>(sectors_.size());
            sectors_.push_back({region, block, 0});
            open.emplace_back(region, sector);
        }
        ++sectors_[sector].cells;
        sector_of_[i] = sector;
    }
}

std::optional<u32> EarthMap::index_of(CellId any) const {
    if (!grid_.valid(any)) return std::nullopt;
    const int res = grid_.resolution(any);
    const CellId at = res >= earth_.resolution ? grid_.parent(any, earth_.resolution)
                                               : grid_.centre_child(any, earth_.resolution);
    if (sorted_.empty()) {
        const auto it = std::lower_bound(cells_.begin(), cells_.end(), at);
        if (it == cells_.end() || *it != at) return std::nullopt;
        return static_cast<u32>(it - cells_.begin());
    }
    const auto it = std::lower_bound(sorted_.begin(), sorted_.end(), std::pair<CellId, u32>{at, 0});
    if (it == sorted_.end() || it->first != at) return std::nullopt;
    return it->second;
}

} // namespace ucbid::planet
