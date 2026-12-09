// view: how the planet looks (for drawing only; never part of the simulation).
//
// The Earth comes from its anchor (planet/earth.hpp, roadmap step 4): the ground's height and the sea's
// depth, and the land, coloured as a physical map is, from green lowlands through the uplands' browns
// to rock and snow, and from shallow seas to the deep ocean's blue. The climate's colours (deserts,
// forests, sea ice) come with the climate data (ERA5, DESIGN.md §10.1).
//
// When there is no anchor, or for a generated planet, a stand-in made from a seed: land and sea,
// mountains and ice, from layered noise over the sphere. Random planets proper, through the same
// pipeline as the Earth, are roadmap step 15.
#pragma once

#include "core/types.hpp"
#include "gen/geology.hpp"
#include "planet/earth.hpp"
#include "view/mathf.hpp"

#include <memory>
#include <utility>
#include <vector>

namespace ucbid::view {

struct Rgb {
    float r = 0, g = 0, b = 0; // 0 to 1
};

class PlanetLook {
public:
    virtual ~PlanetLook() = default;
    // Height in metres, above or below the sea, at a point of the unit sphere.
    virtual double height_m(V3 unit) const = 0;
    // The colour of the ground by day there, as seen at a resolution of the grid: coarse cells show
    // the average of the ground they cover.
    virtual Rgb colour(V3 unit, int resolution) const = 0;
    // A whole cell's colours at once, its centre and its corners: what the globe asks for. By default
    // the colour at each point; a look may do it faster.
    virtual void paint(planet::CellId id, int resolution, V3 centre, const std::vector<V3>& corners,
                       Rgb& centre_colour, std::vector<Rgb>& corner_colours) const;
};

class StandInPlanet final : public PlanetLook {
public:
    explicit StandInPlanet(u64 seed) : seed_(seed) {}
    double height_m(V3 unit) const override;
    Rgb colour(V3 unit, int resolution) const override;

private:
    u64 seed_;
    double noise(V3 p, u64 salt) const; // smooth value noise, -1 to 1
};

// The Earth, from its anchor.
class EarthLook final : public PlanetLook {
public:
    explicit EarthLook(const planet::EarthMap& earth);
    double height_m(V3 unit) const override;
    Rgb colour(V3 unit, int resolution) const override;
    void paint(planet::CellId id, int resolution, V3 centre, const std::vector<V3>& corners, Rgb& centre_colour,
               std::vector<Rgb>& corner_colours) const override;

    // The ground averaged over a cell's anchor cells (or the anchor cell's own, at the anchor's
    // resolution and finer).
    struct Ground {
        float elevation = 0; // metres
        float highest = 0;   // metres
        float land = 0;      // 0 to 1: the share of land
        bool ice = false;    // a continent of ice (Antarctica)
    };
    Ground ground(planet::CellId cell) const;

private:
    const planet::EarthMap& earth_;
    std::vector<std::vector<std::pair<planet::CellId, Ground>>> coarse_; // by resolution, sorted: the cells
                                                                         // coarser than the anchor's
    std::vector<u8> ice_country_;                         // by country: 1 for Antarctica
};

// The views beneath the surface (§9.6), from the geological columns (gen/geology.hpp, roadmap step 5):
//   - geology: the rock at the surface, in a geological map's colours; at sea, the sea floor's age, red at
//     the ridges where it is new to violet where it is oldest; ice white;
//   - heat: the heat flowing up through the ground, cool blues through greens and yellows to the reds of
//     the ridges, rifts and volcanoes;
//   - provenance (§10.3): whether the rock at the surface was measured, inferred or generated.
class GeologyLook final : public PlanetLook {
public:
    enum class Mode { Geology, Heat, Provenance };
    GeologyLook(std::shared_ptr<const gen::Geology> geology, Mode mode);
    double height_m(V3 unit) const override;
    Rgb colour(V3 unit, int resolution) const override;
    void paint(planet::CellId id, int resolution, V3 centre, const std::vector<V3>& corners, Rgb& centre_colour,
               std::vector<Rgb>& corner_colours) const override;

    Rgb cell_colour(u32 anchor_index) const;

private:
    std::shared_ptr<const gen::Geology> geology_;
    Mode mode_;
};

// The colour scales, for the legends.
Rgb heat_colour(double milliwatts);   // heat flow, mW/m²
Rgb age_colour(double million_years); // the sea floor's age
Rgb provenance_colour(gen::Provenance p);
Rgb rock_colour(gen::Rock rock);

} // namespace ucbid::view
