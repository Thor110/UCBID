// baker: the Earth anchor from ETOPO 2022 and Natural Earth.
//
// Elevation: every pixel of ETOPO's 60-arc-second grid (about 1.9 km at the equator; some 233 million
// pixels) is put in the anchor cell its centre falls in, and each cell keeps the mean, the lowest and
// the highest of its pixels. Sums are kept in whole centimetres, as integers, so the result does not
// depend on how the work is split between threads.
//
// Borders: each cell takes the land, country and first-level region its centre falls in, from Natural
// Earth's 1:10m polygons. A cell's country is its region's country when its centre is in a region, so
// the two always agree; otherwise the country polygon's, for the few places Natural Earth leaves
// without a region.
#include "baker/bake.hpp"

#include "baker/geology.hpp"
#include "baker/inflate.hpp"
#include "baker/parallel.hpp"
#include "baker/sha256.hpp"
#include "baker/shapes.hpp"
#include "baker/tiff.hpp"
#include "baker/zip.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <map>
#include <mutex>
#include <thread>
#include <unordered_map>

namespace ucbid::baker {

namespace {

constexpr double kDeg = 3.14159265358979323846 / 180.0;

// a / b rounded to the nearest whole number, halves away from zero; b > 0.
i64 div_round(i64 a, i64 b) {
    const i64 q = a / b, r = a % b;
    if (2 * r >= b) return q + 1;
    if (-2 * r > b) return q - 1;
    return q;
}

i16 clamp16(double v) { return static_cast<i16>(std::clamp(v, -32768.0, 32767.0)); }

struct NaturalEarth {
    std::string version;
    Shapes shapes;
    std::optional<Table> table;
};

std::optional<NaturalEarth> open_natural_earth(const std::vector<u8>& zip_bytes, const std::string& name, std::string& error) {
    Zip zip(zip_bytes);
    if (!zip.error().empty()) {
        error = name + ": " + zip.error();
        return std::nullopt;
    }
    NaturalEarth ne;
    std::string why;
    const auto version = zip.extract(".VERSION.txt", &why);
    const auto shp = zip.extract(".shp", &why);
    const auto dbf = zip.extract(".dbf", &why);
    if (!version || !shp || !dbf) {
        error = name + ": " + why;
        return std::nullopt;
    }
    ne.version.assign(version->begin(), version->end());
    while (!ne.version.empty() && (ne.version.back() == '\n' || ne.version.back() == '\r' || ne.version.back() == ' '))
        ne.version.pop_back();
    ne.shapes = read_shp(*shp);
    ne.table.emplace(*dbf);
    if (!ne.shapes.error.empty() || !ne.table->error().empty() || ne.table->rows() != ne.shapes.shapes.size()) {
        error = name + ": the shapes and their table do not match (" + ne.shapes.error + ne.table->error() + ")";
        return std::nullopt;
    }
    return ne;
}

} // namespace

bool licence_cleared(const std::string& text, const std::string& dataset) {
    usize at = 0;
    while (at < text.size()) {
        usize end = text.find('\n', at);
        if (end == std::string::npos) end = text.size();
        const std::string line = text.substr(at, end - at);
        if (line.rfind("| " + dataset, 0) == 0) {
            // The status is the fourth column: between the fourth bar and the fifth.
            usize col = 0;
            for (int bar = 0; bar < 3 && col != std::string::npos; ++bar) col = line.find('|', col + 1);
            const usize stop = col == std::string::npos ? std::string::npos : line.find('|', col + 1);
            if (stop == std::string::npos) return false;
            return line.substr(col, stop - col).find("**cleared**") != std::string::npos;
        }
        at = end + 1;
    }
    return false;
}

BakeResult bake(const BakeInputs& in, const planet::Grid& grid, const std::function<void(const std::string&)>& log) {
    BakeResult out;
    auto fail = [&](const std::string& why) {
        out.error = why;
        return out;
    };
    const auto started = std::chrono::steady_clock::now();
    auto stamp = [&] {
        const auto s = std::chrono::duration_cast<std::chrono::seconds>(std::chrono::steady_clock::now() - started).count();
        return "[" + std::to_string(s) + " s] ";
    };
    const unsigned threads = in.threads ? in.threads : std::max(1u, std::thread::hardware_concurrency());

    // ------------------------------------------------------------ licences, then the files
    const auto licences = read_file(in.licences);
    if (!licences) return fail("cannot read " + in.licences);
    const std::string licence_text(licences->begin(), licences->end());
    for (const char* dataset : {"NOAA ETOPO 2022", "Natural Earth", "GLiM v1.0", "PB2002"})
        if (!licence_cleared(licence_text, dataset))
            return fail(std::string(dataset) + " is not marked **cleared** in " + in.licences +
                        "; the baker uses only cleared sources");

    planet::Earth& e = out.earth;
    e.resolution = in.resolution;
    e.notice = "Elevation and sea-floor depth: NOAA NCEI, ETOPO 2022 Global Relief Model, doi:10.25921/fd45-gt74 "
               "(CC0; not for navigation). Borders: Made with Natural Earth (public domain). Rock at the surface: "
               "GLiM v1.0, Hartmann & Moosdorf (2012), doi:10.1594/PANGAEA.788537 (CC BY 3.0), its 0.5-degree grid "
               "taken onto the game's cells. Plates and their boundaries: PB2002, Bird (2003), doi:10.1029/2001GC000252, "
               "as converted by Hugo Ahlenius, Nordpil and Peter Bird (ODC-By 1.0).";

    struct File {
        std::string path;
        std::vector<u8> bytes;
        std::string sha256;
    };
    auto load = [&](const std::string& path, File& f) -> bool {
        auto bytes = read_file(path);
        if (!bytes) return false;
        f.path = path;
        f.bytes = std::move(*bytes);
        f.sha256 = sha256_hex(f.bytes);
        log(stamp() + path + ": " + std::to_string(f.bytes.size()) + " bytes, SHA-256 " + f.sha256);
        return true;
    };
    File etopo, admin0, admin1, land, glim, plates, steps;
    if (!load(in.etopo, etopo)) return fail("cannot read " + in.etopo);
    if (!load(in.admin0, admin0)) return fail("cannot read " + in.admin0);
    if (!load(in.admin1, admin1)) return fail("cannot read " + in.admin1);
    if (!load(in.land, land)) return fail("cannot read " + in.land);
    if (!load(in.glim, glim)) return fail("cannot read " + in.glim);
    if (!load(in.plates, plates)) return fail("cannot read " + in.plates);
    if (!load(in.steps, steps)) return fail("cannot read " + in.steps);
    auto base_name = [](const std::string& path) {
        const usize slash = path.find_last_of("/\\");
        return slash == std::string::npos ? path : path.substr(slash + 1);
    };

    std::string error;
    const auto ne0 = open_natural_earth(admin0.bytes, in.admin0, error);
    if (!ne0) return fail(error);
    const auto ne1 = open_natural_earth(admin1.bytes, in.admin1, error);
    if (!ne1) return fail(error);
    const auto neland = open_natural_earth(land.bytes, in.land, error);
    if (!neland) return fail(error);

    const std::string ne_credit = "Made with Natural Earth. Free vector and raster map data @ naturalearthdata.com.";
    e.sources.push_back({"etopo-2022-60s-surface", "ETOPO 2022 Global Relief Model, 60 arc-second, surface elevation",
                         "1 (2022)", base_name(in.etopo), etopo.sha256, "CC0 1.0 (US Government work)",
                         "NOAA National Centers for Environmental Information (2022). ETOPO 2022 60 Arc-Second Global "
                         "Relief Model. doi:10.25921/fd45-gt74. Not for navigation."});
    e.sources.push_back({"ne-10m-admin-0-countries", "Natural Earth 1:10m Admin 0 - Countries", ne0->version,
                         base_name(in.admin0), admin0.sha256, "public domain", ne_credit});
    e.sources.push_back({"ne-10m-admin-1-states-provinces", "Natural Earth 1:10m Admin 1 - States, Provinces",
                         ne1->version, base_name(in.admin1), admin1.sha256, "public domain", ne_credit});
    e.sources.push_back({"ne-10m-land", "Natural Earth 1:10m Land", neland->version, base_name(in.land), land.sha256,
                         "public domain", ne_credit});
    e.sources.push_back({"glim-1.0-0.5deg", "Global Lithological Map Database v1.0 (gridded to 0.5 degree)", "1.0 (2012)",
                         base_name(in.glim), glim.sha256, "CC BY 3.0",
                         "Hartmann, J. and Moosdorf, N. (2012): Global Lithological Map Database v1.0 (gridded to 0.5 "
                         "degree spatial resolution). PANGAEA, doi:10.1594/PANGAEA.788537. Hartmann, J. and Moosdorf, N. "
                         "(2012), The new global lithological map database GLiM, G-Cubed 13, Q12004, "
                         "doi:10.1029/2012GC004370. Changed: each game cell takes the class at its centre."});
    const std::string pb_credit = "Bird, P. (2003), An updated digital model of plate boundaries, G-Cubed 4(3), 1027, "
                                  "doi:10.1029/2001GC000252. Converted by Hugo Ahlenius, Nordpil and Peter Bird "
                                  "(github.com/fraxen/tectonicplates).";
    e.sources.push_back({"pb2002-plates", "PB2002 plates (GeoJSON)", "2003; conversion of 2014", base_name(in.plates),
                         plates.sha256, "ODC-By 1.0", pb_credit});
    e.sources.push_back({"pb2002-steps", "PB2002 boundary steps (GeoJSON)", "2003; conversion of 2014", base_name(in.steps),
                         steps.sha256, "ODC-By 1.0", pb_credit});

    // ------------------------------------------------------------ the tables
    const Table& t0 = *ne0->table;
    const Table& t1 = *ne1->table;
    for (const char* f : {"ADM0_A3", "NAME", "CONTINENT"})
        if (!t0.has(f)) return fail(in.admin0 + ": no " + f + " field");
    for (const char* f : {"adm1_code", "name", "type_en", "adm0_a3"})
        if (!t1.has(f)) return fail(in.admin1 + ": no " + f + " field");

    // Each table sorted by its code, so the numbering follows the data, not the files' order.
    std::map<std::string, int> continent_of;
    for (usize r = 0; r < t0.rows(); ++r) continent_of[t0.get(r, "CONTINENT")] = 0;
    e.continents = {""};
    for (auto& [name, index] : continent_of) {
        index = static_cast<int>(e.continents.size());
        e.continents.push_back(name);
    }
    std::vector<usize> order0(t0.rows());
    for (usize r = 0; r < order0.size(); ++r) order0[r] = r;
    std::sort(order0.begin(), order0.end(), [&](usize a, usize b) { return t0.get(a, "ADM0_A3") < t0.get(b, "ADM0_A3"); });
    e.countries = {{"", "", 0}};
    std::vector<u16> country_of_shape(t0.rows(), 0);
    std::map<std::string, u16> country_by_code;
    for (usize r : order0) {
        const u16 id = static_cast<u16>(e.countries.size());
        const std::string code = t0.get(r, "ADM0_A3");
        if (country_by_code.count(code)) return fail(in.admin0 + ": the code " + code + " is used twice");
        country_by_code[code] = id;
        country_of_shape[r] = id;
        e.countries.push_back({code, t0.get(r, "NAME"), static_cast<u16>(continent_of[t0.get(r, "CONTINENT")])});
    }
    std::vector<usize> order1(t1.rows());
    for (usize r = 0; r < order1.size(); ++r) order1[r] = r;
    std::sort(order1.begin(), order1.end(), [&](usize a, usize b) {
        const std::string ca = t1.get(a, "adm1_code"), cb = t1.get(b, "adm1_code");
        return ca != cb ? ca < cb : a < b;
    });
    e.regions = {{"", "", "", 0}};
    std::vector<u16> region_of_shape(t1.rows(), 0);
    usize unmatched = 0;
    for (usize r : order1) {
        const u16 id = static_cast<u16>(e.regions.size());
        const auto c = country_by_code.find(t1.get(r, "adm0_a3"));
        if (c == country_by_code.end()) ++unmatched;
        region_of_shape[r] = id;
        e.regions.push_back({t1.get(r, "adm1_code"), t1.get(r, "name"), t1.get(r, "type_en"),
                             c == country_by_code.end() ? u16{0} : c->second});
    }
    log(stamp() + std::to_string(e.continents.size() - 1) + " continents, " + std::to_string(e.countries.size() - 1) +
        " countries, " + std::to_string(e.regions.size() - 1) + " regions (" + std::to_string(unmatched) +
        " regions whose country code is not among the countries)");

    // ------------------------------------------------------------ the cells, and the borders at their centres
    const std::vector<planet::CellId> cells = planet::canonical_cells(grid, in.resolution);
    const usize n = cells.size();
    e.elevation.assign(n, 0);
    e.lowest.assign(n, 0);
    e.highest.assign(n, 0);
    e.land.assign(n, 0);
    e.country.assign(n, 0);
    e.region.assign(n, 0);
    {
        const PolygonIndex idx0(ne0->shapes.shapes), idx1(ne1->shapes.shapes), idxland(neland->shapes.shapes);
        log(stamp() + "polygons indexed; placing " + std::to_string(n) + " cells");
        constexpr usize kChunk = 4096;
        parallel_for((n + kChunk - 1) / kChunk, threads, [&](usize chunk, unsigned) {
            for (usize i = chunk * kChunk; i < std::min(n, (chunk + 1) * kChunk); ++i) {
                const planet::LatLng c = grid.centre_latlng(cells[i]);
                const double lat = c.lat / kDeg, lng = c.lng / kDeg;
                e.land[i] = idxland.find(lng, lat) >= 0 ? u8{1} : u8{0};
                const int r = idx1.find(lng, lat);
                if (r >= 0) {
                    e.region[i] = region_of_shape[static_cast<usize>(r)];
                    e.country[i] = e.regions[e.region[i]].country;
                }
                if (e.country[i] == 0) {
                    const int k = idx0.find(lng, lat);
                    if (k >= 0) e.country[i] = country_of_shape[static_cast<usize>(k)];
                }
            }
        });
    }
    log(stamp() + "borders placed");

    // ------------------------------------------------------------ elevation from every pixel
    GeoTiff tiff(std::move(etopo.bytes));
    if (!tiff.error().empty()) return fail(in.etopo + ": " + tiff.error());
    log(stamp() + "ETOPO: " + std::to_string(tiff.width()) + " x " + std::to_string(tiff.height()) + " pixels in " +
        std::to_string(tiff.blocks_across() * tiff.blocks_down()) + " blocks");
    std::unordered_map<planet::CellId, u32> ordinal;
    ordinal.reserve(n * 2);
    for (usize i = 0; i < n; ++i) ordinal.emplace(cells[i], static_cast<u32>(i));

    struct Sums {
        std::vector<i64> centimetres;
        std::vector<u32> count;
        std::vector<float> low, high;
    };
    std::vector<Sums> sums(threads);
    for (Sums& s : sums) {
        s.centimetres.assign(n, 0);
        s.count.assign(n, 0);
        s.low.assign(n, 1e9f);
        s.high.assign(n, -1e9f);
    }
    std::mutex failed_lock;
    std::string failed;
    std::atomic<usize> done{0};
    const usize blocks = usize{tiff.blocks_across()} * tiff.blocks_down();
    parallel_for(blocks, threads, [&](usize b, unsigned t) {
        std::string why;
        const std::vector<float> values = tiff.block(static_cast<u32>(b), &why);
        if (values.empty()) {
            std::lock_guard<std::mutex> g(failed_lock);
            if (failed.empty()) failed = why;
            return;
        }
        Sums& s = sums[t];
        const u32 bx = static_cast<u32>(b % tiff.blocks_across()), by = static_cast<u32>(b / tiff.blocks_across());
        const u32 w = tiff.block_width(), h = tiff.block_height();
        for (u32 row = 0; row < h; ++row) {
            const u32 y = by * h + row;
            if (y >= tiff.height()) break;
            const double lat = tiff.lat_of(y) * kDeg;
            planet::CellId last = planet::kNoCell;
            u32 at = 0;
            for (u32 col = 0; col < w; ++col) {
                const u32 x = bx * w + col;
                if (x >= tiff.width()) break;
                const float v = values[usize{row} * w + col];
                if (!std::isfinite(v) || (tiff.has_nodata() && v == static_cast<float>(tiff.nodata()))) continue;
                const planet::CellId c = grid.cell_at({lat, tiff.lng_of(x) * kDeg}, in.resolution);
                if (c != last) {
                    const auto it = ordinal.find(c);
                    if (it == ordinal.end()) continue;
                    last = c;
                    at = it->second;
                }
                s.centimetres[at] += std::llround(static_cast<double>(v) * 100.0);
                ++s.count[at];
                s.low[at] = std::min(s.low[at], v);
                s.high[at] = std::max(s.high[at], v);
            }
        }
        const usize d = ++done;
        if (d % 400 == 0) log(stamp() + "ETOPO: " + std::to_string(d) + " of " + std::to_string(blocks) + " blocks");
    });
    if (!failed.empty()) return fail(in.etopo + ": " + failed);

    usize empty = 0;
    for (usize i = 0; i < n; ++i) {
        i64 cm = 0;
        u64 count = 0;
        float low = 1e9f, high = -1e9f;
        for (const Sums& s : sums) {
            cm += s.centimetres[i];
            count += s.count[i];
            low = std::min(low, s.low[i]);
            high = std::max(high, s.high[i]);
        }
        if (count == 0) { // cannot happen at resolution 5 and 60″ (each cell has dozens of pixels)
            ++empty;
            continue;
        }
        e.elevation[i] = clamp16(static_cast<double>(div_round(cm, static_cast<i64>(count) * 100)));
        e.lowest[i] = clamp16(std::floor(static_cast<double>(low)));
        e.highest[i] = clamp16(std::ceil(static_cast<double>(high)));
        e.lowest[i] = std::min(e.lowest[i], e.elevation[i]);
        e.highest[i] = std::max(e.highest[i], e.elevation[i]);
    }
    if (empty) return fail(std::to_string(empty) + " cells received no elevation; is the resolution too fine for the grid?");
    log(stamp() + "elevation done");

    // ------------------------------------------------------------ the rock at the surface, and the plates
    {
        Zip zip(glim.bytes);
        std::string why;
        const auto asc = zip.error().empty() ? zip.extract(".asc", &why) : std::nullopt;
        if (!asc) return fail(in.glim + ": " + (zip.error().empty() ? why : zip.error()));
        const AsciiGrid grid_glim = read_ascii_grid(*asc);
        if (!grid_glim.error.empty()) return fail(in.glim + ": " + grid_glim.error);
        bake_rock(e, cells, grid, grid_glim, [&](const std::string& line) { log(stamp() + line); });
    }
    if (!bake_plates(e, cells, grid, plates.bytes, steps.bytes, threads, [&](const std::string& line) { log(stamp() + line); },
                     error))
        return fail(error);
    log(stamp() + "geology done");
    return out;
}

} // namespace ucbid::baker
