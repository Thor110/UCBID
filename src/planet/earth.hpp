// planet: the Earth anchor (DESIGN.md §10.1): the real Earth, baked once from public datasets by the
// baker and loaded by the game.
//
// The anchor holds one value per cell at one resolution of the grid (5, about 252 km² a cell; 2,016,842
// cells), in the grid's canonical order: the base cells in turn, each one's descendants in the grid's
// own order. The order is the grid's topology, which is exact everywhere, so the cells themselves are
// never stored. Per cell:
//
//   - the ground's mean height above or below the sea, and the lowest and highest heights within the
//     cell, in whole metres (ETOPO 2022);
//   - whether its centre is on land, and the country and first-level region its centre is in (Natural
//     Earth).
//
// Then the tables: continents, countries, regions, and every source with its version, licence and
// SHA-256. A digest over everything is checked at load, so a damaged file is refused, never half-used.
//
// Sectors (§9.4: about 100 to 300 km, inside one region) are not stored: a sector is the part of one
// region inside one resolution-3 cell, worked out at load from the regions and the grid's topology.
#pragma once

#include "core/types.hpp"
#include "planet/grid.hpp"

#include <optional>
#include <span>
#include <string>
#include <vector>

namespace ucbid::planet {

struct EarthSource {
    std::string id;      // "etopo-2022-60s", "ne-admin-0", ...
    std::string title;   // as its publisher names it
    std::string version; // the publisher's version
    std::string file;    // the file the baker read, as downloaded
    std::string sha256;  // of that file
    std::string licence; // as docs/DATA-LICENCES.md records it
    std::string credit;  // the citation or credit asked for
};

struct EarthCountry {
    std::string code; // Natural Earth's ADM0_A3, e.g. "FRA"
    std::string name;
    u16 continent = 0; // into Earth::continents
};

struct EarthRegion {
    std::string code; // Natural Earth's adm1_code, e.g. "FRA-2000"
    std::string name;
    std::string kind; // "Region", "State", "Province", ...
    u16 country = 0;  // into Earth::countries
};

// The anchor's contents. Index 0 of continents, countries and regions is "none" (the open sea).
struct Earth {
    static constexpr u32 kFormat = 1;
    int resolution = 5;
    std::string notice; // the credits, as shown in the game
    std::vector<EarthSource> sources;
    std::vector<std::string> continents;
    std::vector<EarthCountry> countries;
    std::vector<EarthRegion> regions;

    // One value per cell, in canonical order (see above).
    std::vector<i16> elevation; // metres, mean
    std::vector<i16> lowest;    // metres
    std::vector<i16> highest;   // metres
    std::vector<u8> land;       // 1 if the cell's centre is on land
    std::vector<u16> country;   // 0: none
    std::vector<u16> region;    // 0: none

    usize size() const { return elevation.size(); }
    u64 digest() const; // over everything above, in a fixed order
};

// The grid's cells at a resolution, in canonical order.
std::vector<CellId> canonical_cells(const Grid& grid, int resolution);

std::vector<u8> encode_earth(const Earth& earth);

struct EarthLoad {
    std::optional<Earth> earth;
    std::string error;
};
// Checks the format, every count against the grid's, and the digest.
EarthLoad decode_earth(std::span<const u8> bytes, const Grid& grid);
EarthLoad load_earth(const std::string& path, const Grid& grid);

// The anchor joined to the grid: from any cell to its anchor cell, and the sectors.
class EarthMap {
public:
    EarthMap(const Grid& grid, Earth earth);

    const Earth& data() const { return earth_; }
    const Grid& grid() const { return grid_; }
    usize size() const { return cells_.size(); }
    CellId cell(u32 index) const { return cells_[index]; }

    // The anchor cell for any cell: itself or its ancestor at the anchor's resolution for finer and equal
    // cells; its centre child there for coarser ones. Nothing for an invalid cell.
    std::optional<u32> index_of(CellId any) const;

    // Sectors: the part of one region (or of the open sea, region 0) inside one resolution-3 cell,
    // numbered in canonical order of their first cell.
    static constexpr int kSectorResolution = 3;
    struct Sector {
        u16 region = 0;
        CellId block = kNoCell; // the resolution-3 cell
        u32 cells = 0;          // anchor cells in it
    };
    const std::vector<Sector>& sectors() const { return sectors_; }
    u32 sector_of(u32 index) const { return sector_of_[index]; }

private:
    const Grid& grid_;
    Earth earth_;
    std::vector<CellId> cells_;
    std::vector<std::pair<CellId, u32>> sorted_; // for lookup by cell, if cells_ is not in sorted order
    std::vector<Sector> sectors_;
    std::vector<u32> sector_of_;
};

} // namespace ucbid::planet
