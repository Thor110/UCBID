// gen: geological columns (DESIGN.md §9.5, §10.2, §10.3, §13.1; roadmap step 5).
//
// Every cell has a column of rock beneath it, from the surface (the ice's, the ground's or the sea
// floor's) down through the crust to the mantle, and a temperature at every depth. The column is built
// from what the Earth anchor measured there and, for everything it didn't, drawn from seeds:
//
//   - the rock at the surface: GLiM's class (measured, or inferred from the nearest pixels); at sea, the
//     sea floor's sediment, from its depth and its age (inferred);
//   - the sea floor's age: from the nearest spreading ridge, its age and spreading rate (PB2002), and the
//     distance from it through the sea (inferred);
//   - the heat flow: at sea from that age, by the cooling of the oceanic plate (Stein & Stein 1992); on
//     land from the tectonic setting: how near a plate boundary is, and of what kind, and volcanic rock
//     at the surface (inferred);
//   - the crust's thickness: from the height of the ground (isostasy), thinned at rifts and towards the
//     deep ocean (generated: CRUST1.0 would measure it, but its licence is not yet settled);
//   - the strata below the surface unit, the ice's thickness, the soil: generated from seeds.
//
// The temperature follows from the heat flow down through the layers, each with its own conductivity
// and its own heat from decaying uranium, thorium and potassium. The deepest buildable level is where
// the rock reaches kBuildableC: limited by rock temperature, not by any fixed number (§9.5).
//
// All of it is whole-number arithmetic, so a column is the same on every system: it can feed the
// simulation. Each cell's seed comes from the world's master seed and the cell's address (§10.2), and
// the broad variations (the crust's thickness, the heat flow) from the seeds of its resolution-3 and
// resolution-4 ancestors, so they vary smoothly across a region and not cell by cell.
#pragma once

#include "core/seed.hpp"
#include "planet/earth.hpp"

#include <array>
#include <string>
#include <vector>

namespace ucbid::gen {

enum class Rock : u8 {
    Ice, Soil, Sand, Sandstone, Mudstone, Limestone, Evaporite, Tuff, Basalt, Andesite, Rhyolite, Granite,
    Diorite, Gabbro, Gneiss, Granulite, Ooze, Clay, PillowBasalt, Dolerite, Peridotite,
    Count
};

struct RockInfo {
    const char* name;  // "granite"
    const char* about; // "acid plutonic rock"
    u8 r, g, b;        // its colour on the geology view
    u16 density;       // kg/m³
    u16 conductivity;  // thermal, mW/(m·K)
    u16 heat;          // radiogenic heat production, nW/m³
    u16 strength;      // unconfined compressive strength, MPa: how hard it is to bore (0: dug, not bored)
};
const RockInfo& rock_info(Rock rock);

// §10.3. Measured: straight from a dataset. Inferred: modelled from measured values. Generated: from a
// seed.
enum class Provenance : u8 { Measured, Inferred, Generated };
const char* provenance_name(Provenance p); // "measured"

enum class Crust : u8 { Continental, Transitional, Oceanic };
const char* crust_name(Crust c); // "continental"

struct Layer {
    i32 top = 0, bottom = 0; // metres below the column's top
    Rock rock = Rock::Gneiss;
    Provenance provenance = Provenance::Generated;
};

// The rock at this temperature and hotter is past the deepest buildable level (§9.5): about what the
// deepest mines of the 2020s worked, with cooling.
constexpr i32 kBuildableC = 70;
constexpr i32 kProfileStep = 100; // metres between the temperature profile's points

struct Column {
    i32 top_m = 0;   // the column's top above (or below) the sea: the ice's surface, the ground's, the sea floor's
    i32 water_m = 0; // the sea above it (0 on land)
    Crust crust = Crust::Continental;
    i32 crust_m = 0;      // the crust's base (the Moho), metres below the top
    i32 age_myr10 = -1;   // the sea floor's age in tenths of a million years (-1 but on oceanic crust)
    i32 heat_flow = 0;    // at the top, mW/m²
    i32 surface_mc = 0;   // the top's mean temperature, thousandths of a degree C
    i32 buildable_m = 0;  // the deepest buildable level, metres below the top
    Provenance heat_provenance = Provenance::Inferred;
    Provenance crust_provenance = Provenance::Generated;
    std::vector<Layer> layers;     // from the top down, touching; the last is the mantle's
    std::vector<i32> profile_mc;   // the temperature every kProfileStep metres from the top, thousandths of a degree C

    i32 bottom_m() const { return layers.empty() ? 0 : layers.back().bottom; }
    const Layer* layer_at(i32 depth_m) const;
    i32 temperature_mc(i32 depth_m) const; // between the profile's points, in a straight line
};

// What the anchor says of a cell: the generator's inputs.
struct GroundFacts {
    i32 elevation = 0, lowest = 0, highest = 0; // metres
    bool land = false;
    bool ice_country = false; // Antarctica
    bool island = false;      // on an island of oceanic crust (the anchor's)
    u8 rock = 0;              // as the anchor has it: a glim class, maybe with glim::kInferred
    i32 latitude = 0;         // whole degrees
    planet::BoundaryKind edge = planet::BoundaryKind::None;
    i32 edge_km = 65535;
    i32 ridge_km = 65535;   // 65535: no ridge reached through the sea
    i32 ridge_velocity = 0; // tenths of a mm a year, the plates' relative velocity at that ridge
};

// The seeds a column is drawn from: the cell's own, and its resolution-4 and resolution-3 ancestors'.
struct ColumnSeeds {
    Seed cell, block, wide;
};

// The quick part of a column, for colouring the globe: no strata, no temperatures.
struct Summary {
    Crust crust = Crust::Continental;
    Rock surface = Rock::Soil;           // the first rock beneath any soil or ice
    Provenance surface_provenance = Provenance::Generated;
    bool ice = false;
    i32 age_myr10 = -1;
    i32 heat_flow = 0; // mW/m²
    i32 crust_m = 0;
};

Summary summarise(const GroundFacts& facts, const ColumnSeeds& seeds);
Column make_column(const GroundFacts& facts, const ColumnSeeds& seeds);

// The Earth's columns: the anchor joined to the world's master seed.
class Geology {
public:
    Geology(const planet::EarthMap& earth, Seed world);

    const planet::EarthMap& earth() const { return earth_; }
    GroundFacts facts(u32 index) const;
    ColumnSeeds seeds(u32 index) const;
    Summary summary(u32 index) const { return summarise(facts(index), seeds(index)); }
    Column column(u32 index) const { return make_column(facts(index), seeds(index)); }

private:
    const planet::EarthMap& earth_;
    Seed seed_;
    std::vector<u8> ice_country_;
};

} // namespace ucbid::gen
