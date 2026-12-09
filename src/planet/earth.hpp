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
//     Earth);
//   - the latitude of its centre, to the nearest whole degree (the grid's geometry, frozen by the baker so
//     that what is generated from it, the surface's temperature first, is the same on every system);
//   - the rock at the surface (GLiM's sixteen classes), measured where GLiM's grid has a value at the
//     centre, inferred from the nearest value within a few pixels where it hasn't (coasts), none at sea;
//   - the tectonic plate its centre is on, the nearest step of a plate boundary and how far away it is,
//     and the nearest step of a spreading ridge and how far away it is through the sea (PB2002);
//   - whether it is on an island of oceanic crust (a small piece of land in deep water: Hawaii, the
//     Azores), worked out by the baker from the heights round it.
//
// Then the tables: continents, countries, regions, plates, boundary steps, and every source with its version, licence and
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

// GLiM v1.0's lithological classes (Hartmann & Moosdorf 2012), as numbered in its grid.
namespace glim {
enum : u8 {
    None = 0,
    UnconsolidatedSediments = 1, // su
    BasicVolcanics = 2,          // vb
    SiliciclasticSediments = 3,  // ss
    BasicPlutonics = 4,          // pb
    MixedSediments = 5,          // sm
    CarbonateSediments = 6,      // sc
    AcidVolcanics = 7,           // va
    Metamorphics = 8,            // mt
    AcidPlutonics = 9,           // pa
    IntermediateVolcanics = 10,  // vi
    WaterBodies = 11,            // wb
    Pyroclastics = 12,           // py
    IntermediatePlutonics = 13,  // pi
    Evaporites = 14,             // ev
    NoData = 15,                 // nd
    IceAndGlaciers = 16,         // ig
    Count = 17
};
constexpr u8 kClassMask = 0x1F;
constexpr u8 kInferred = 0x40; // set when the class came from a nearby pixel, not the cell's own
} // namespace glim

// PB2002's classes of plate-boundary step (Bird 2003, table 2).
enum class BoundaryKind : u8 {
    None,
    SpreadingRidge,        // OSR: oceanic spreading ridge
    OceanicTransform,      // OTF: oceanic transform fault
    OceanicConvergent,     // OCB: oceanic convergent boundary
    Subduction,            // SUB: subduction zone
    ContinentalRift,       // CRB: continental rift boundary
    ContinentalTransform,  // CTF: continental transform fault
    ContinentalConvergent, // CCB: continental convergent boundary
    Count
};
const char* boundary_name(BoundaryKind kind); // "a spreading ridge", ...

struct EarthPlate {
    std::string code; // PB2002's, e.g. "AF"
    std::string name; // "Africa"
};

// One step of a plate boundary, as PB2002 digitised it (each some tens of kilometres long).
struct EarthBoundary {
    u8 plate_a = 0, plate_b = 0; // into Earth::plates
    BoundaryKind kind = BoundaryKind::None;
    u16 velocity = 0; // the plates' relative velocity there, in tenths of a millimetre a year
    i16 age = -1;     // the sea floor's age there, in tenths of a million years; -1 if not known
};

// The anchor's contents. Index 0 of continents, countries, regions, plates and boundaries is "none".
struct Earth {
    static constexpr u32 kFormat = 2;
    int resolution = 5;
    std::string notice; // the credits, as shown in the game
    std::vector<EarthSource> sources;
    std::vector<std::string> continents;
    std::vector<EarthCountry> countries;
    std::vector<EarthRegion> regions;
    std::vector<EarthPlate> plates;
    std::vector<EarthBoundary> boundaries;

    // One value per cell, in canonical order (see above).
    std::vector<i16> elevation; // metres, mean
    std::vector<i16> lowest;    // metres
    std::vector<i16> highest;   // metres
    std::vector<u8> land;       // 1 if the cell's centre is on land
    std::vector<u16> country;   // 0: none
    std::vector<u16> region;    // 0: none
    std::vector<i8> latitude;   // whole degrees, north positive
    std::vector<u8> rock;       // a glim class, with glim::kInferred if it was inferred
    std::vector<u8> plate;      // 0: none
    std::vector<u16> edge;      // the nearest boundary step; 0: none
    std::vector<u16> edge_km;   // how far, in kilometres, from centre to centre through the cells
    std::vector<u16> ridge;     // the nearest spreading-ridge step through the sea; 0: none reached
    std::vector<u16> ridge_km;  // how far, in kilometres, through the sea (65535: none reached)
    std::vector<u8> island;     // 1 on an island of oceanic crust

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
