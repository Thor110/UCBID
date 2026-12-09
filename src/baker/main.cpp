// ucbid-baker: the offline tool that turns public datasets into the Earth anchor (DESIGN.md §10.1).
//
//   ucbid-baker --sources DIR [--out data/earth.anchor] [--licences docs/DATA-LICENCES.md] [--threads N]
//
// DIR holds the source files as downloaded (docs/BUILDING.md, "Baking the Earth", lists them and where
// they come from). Each must be "cleared" in docs/DATA-LICENCES.md; each one's SHA-256 is recorded in
// the anchor. The same files always bake the same anchor, byte for byte.
#include "baker/bake.hpp"
#include "planet/earth.hpp"

#include <cstdio>
#include <cstring>
#include <fstream>
#include <string>

using namespace ucbid;

namespace {

int usage() {
    std::puts("usage: ucbid-baker --sources DIR [--out data/earth.anchor] [--licences docs/DATA-LICENCES.md]\n"
              "                   [--threads N]\n"
              "DIR holds, as downloaded:\n"
              "  ETOPO_2022_v1_60s_N90W180_surface.tif   (NOAA NCEI, ETOPO 2022)\n"
              "  ne_10m_admin_0_countries.zip            (Natural Earth 5.1.1)\n"
              "  ne_10m_admin_1_states_provinces.zip\n"
              "  ne_10m_land.zip\n"
              "  hartmann-moosdorf_2012.zip              (GLiM v1.0, 0.5-degree grid, from PANGAEA)\n"
              "  PB2002_plates.json, PB2002_steps.json   (PB2002 as GeoJSON, from fraxen/tectonicplates)\n"
              "See docs/BUILDING.md, \"Baking the Earth\".");
    return 2;
}

std::string group(u64 v) {
    std::string s = std::to_string(v);
    for (int i = static_cast<int>(s.size()) - 3; i > 0; i -= 3) s.insert(static_cast<usize>(i), ",");
    return s;
}

} // namespace

int main(int argc, char** argv) {
    std::string sources, out = "data/earth.anchor", licences = "docs/DATA-LICENCES.md";
    unsigned threads = 0;
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        const bool more = i + 1 < argc;
        if (a == "--sources" && more) sources = argv[++i];
        else if (a == "--out" && more) out = argv[++i];
        else if (a == "--licences" && more) licences = argv[++i];
        else if (a == "--threads" && more) threads = static_cast<unsigned>(std::strtoul(argv[++i], nullptr, 10));
        else return usage();
    }
    if (sources.empty()) return usage();

    baker::BakeInputs in;
    in.etopo = sources + "/ETOPO_2022_v1_60s_N90W180_surface.tif";
    in.admin0 = sources + "/ne_10m_admin_0_countries.zip";
    in.admin1 = sources + "/ne_10m_admin_1_states_provinces.zip";
    in.land = sources + "/ne_10m_land.zip";
    in.glim = sources + "/hartmann-moosdorf_2012.zip";
    in.plates = sources + "/PB2002_plates.json";
    in.steps = sources + "/PB2002_steps.json";
    in.licences = licences;
    in.threads = threads;

    const auto grid = planet::make_h3_grid();
    baker::BakeResult r = baker::bake(in, *grid, [](const std::string& line) {
        std::printf("%s\n", line.c_str());
        std::fflush(stdout);
    });
    if (!r.error.empty()) {
        std::fprintf(stderr, "ucbid-baker: %s\n", r.error.c_str());
        return 1;
    }
    const planet::Earth& e = r.earth;
    const std::vector<u8> bytes = planet::encode_earth(e);
    {
        std::ofstream f(out, std::ios::binary);
        if (!f || !f.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()))) {
            std::fprintf(stderr, "ucbid-baker: cannot write %s\n", out.c_str());
            return 1;
        }
    }

    // A summary, for the record.
    usize land = 0, top = 0, deep = 0;
    std::vector<u32> region_cells(e.regions.size(), 0), country_cells(e.countries.size(), 0);
    for (usize i = 0; i < e.size(); ++i) {
        land += e.land[i];
        if (e.highest[i] > e.highest[top]) top = i;
        if (e.lowest[i] < e.lowest[deep]) deep = i;
        ++region_cells[e.region[i]];
        ++country_cells[e.country[i]];
    }
    usize regions_without = 0, countries_without = 0;
    for (usize r2 = 1; r2 < region_cells.size(); ++r2) regions_without += region_cells[r2] == 0;
    for (usize c = 1; c < country_cells.size(); ++c) countries_without += country_cells[c] == 0;
    const planet::EarthMap map(*grid, e);
    auto where = [&](usize i) {
        const planet::LatLng c = grid->centre_latlng(map.cell(static_cast<u32>(i)));
        char buf[96];
        std::snprintf(buf, sizeof buf, "%.2f, %.2f (%s)", c.lat * 57.29577951308232, c.lng * 57.29577951308232,
                      grid->to_string(map.cell(static_cast<u32>(i))).c_str());
        return std::string(buf);
    };
    std::printf("wrote %s: %s bytes, %s cells at resolution %d, digest %016llx\n", out.c_str(), group(bytes.size()).c_str(),
                group(e.size()).c_str(), e.resolution, static_cast<unsigned long long>(e.digest()));
    std::printf("  land: %.2f%% of cells\n", 100.0 * static_cast<double>(land) / static_cast<double>(e.size()));
    std::printf("  highest point: %d m, in the cell at %s\n", e.highest[top], where(top).c_str());
    std::printf("  lowest point: %d m, in the cell at %s\n", e.lowest[deep], where(deep).c_str());
    std::printf("  countries: %zu (%zu too small to hold a cell's centre)\n", e.countries.size() - 1, countries_without);
    std::printf("  regions: %zu (%zu too small to hold a cell's centre)\n", e.regions.size() - 1, regions_without);
    std::printf("  sectors: %s\n", group(map.sectors().size()).c_str());
    usize rock_measured = 0, rock_inferred = 0;
    for (usize i = 0; i < e.size(); ++i)
        if (e.rock[i]) (e.rock[i] & planet::glim::kInferred ? rock_inferred : rock_measured)++;
    std::printf("  rock at the surface: %zu cells measured, %zu inferred\n", rock_measured, rock_inferred);
    std::printf("  plates: %zu; boundary steps: %zu\n", e.plates.size() - 1, e.boundaries.size() - 1);
    return 0;
}
