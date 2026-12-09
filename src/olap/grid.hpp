// olap: the OLAP grid (DESIGN.md §6.1, §15.1; roadmap step 11), and later the far end-game (§15; ported
// from Potentia's Pages/space/physics.js in roadmap step 16).
//
// Nine great-circle rings, the nine planes of symmetry of a cube, meeting at 26 stations: 6 quad-stations
// where four rings cross (the cube's face centres), 12 dual-stations where two do (its edges' middles)
// and 8 tri-stations where three do (its corners). Each ring passes through 8 stations, so the rings are
// cut into 72 arcs, each from one station to the next along its ring; the maglev lines run along them.
//
// The grid is laid on the globe by an orientation: its first quad-station (the cube's +z) turned to a
// latitude and longitude, and the grid rolled about it, as Potentia's page does it: R = Rz(longitude) .
// Ry(90° - latitude) . Rz(roll). The default orientation (§6.1) puts 13 of the 26 on land. Everything
// here is whole numbers (core/trig.hpp): the stations' places are the same on every machine.
#pragma once

#include "core/trig.hpp"
#include "core/types.hpp"

#include <array>
#include <span>
#include <string>

namespace ucbid::olap {

// Nine great-circle rings meeting at 26 stations: 6 where four rings cross, 12 where two do, 8 where
// three do. Every pair of the 36 pairs of rings crosses twice: 72 crossings = 6x6 + 12x1 + 8x3.
struct GridFacts {
    static constexpr int kRings = 9;
    static constexpr int kStations = 26;
    static constexpr int kQuadStations = 6;
    static constexpr int kDualStations = 12;
    static constexpr int kTriStations = 8;
    static constexpr int kStationsPerRing = 8;
    static constexpr int kArcs = kRings * kStationsPerRing; // 72
    static constexpr int kLandStationsDefault = 13; // in the default orientation (§6.1)
};

// The number of ring-pair crossings a station of n rings accounts for: n choose 2.
constexpr int crossings_at(int rings_meeting) { return rings_meeting * (rings_meeting - 1) / 2; }

// Checks the facts above against each other, and against the grid built below (used by the tests).
bool grid_facts_consistent();

enum class StationKind : u8 { Quad, Dual, Tri };
const char* station_kind_name(StationKind k); // "quad"

struct Station {
    StationKind kind;
    std::array<i8, 3> cube; // its direction in the cube's frame: (0, 0, 1), (1, -1, 0), (1, 1, -1)...
    u16 rings = 0;          // the rings through it, a bit each
    int ring_count() const;
};
// The 26: the six quads first (+x, -x, +y, -y, +z, -z), then the twelve duals, then the eight tris.
std::span<const Station> stations();
constexpr usize kFirstQuad = 4; // the cube's +z: the one the orientation turns

struct Ring {
    std::array<i8, 3> normal;        // its plane's, in the cube's frame
    std::array<u8, 8> stations;      // in order round it (right-handed about the normal)
};
std::span<const Ring> rings();

struct Arc {
    u8 ring = 0;
    u8 from = 0, to = 0; // stations, in the ring's order
    i64 angle_nd = 0;    // 45°, or 35.26° or 54.74° (about 3,930 to 6,120 km on the Earth)
};
// The 72: ring 0's eight in order, then ring 1's, ...
std::span<const Arc> arcs();
// The arc between two stations next to each other on a ring, in either direction; arcs().size() if none.
usize arc_between(u8 a, u8 b);

struct Orientation {
    i64 lat_nd = 0, lng_nd = 0, roll_nd = 0; // where the first quad-station is turned to, and the roll
    bool operator==(const Orientation&) const = default;
};
// The orientation with the most stations on land (§6.1): 20.2034° S, 75.0782° E, rolled 21.4339°.
constexpr Orientation kDefaultOrientation{-20'203'400'000, 75'078'200'000, 21'433'900'000};

// The grid as laid on the globe.
class Layout {
public:
    explicit Layout(Orientation o = kDefaultOrientation);
    const Orientation& orientation() const { return orientation_; }
    Q3 station_dir(usize station) const { return dirs_[station]; }
    LatLngNd station_at(usize station) const { return places_[station]; }
    // The station nearest a place (micro-degrees, as civic::SiteInfo keeps them), and how far, in
    // nanodegrees of arc.
    usize nearest_station(i64 lat_udeg, i64 lng_udeg, i64* off_nd = nullptr) const;
    // A point along an arc, `along_nd` from its first station towards its second.
    Q3 along(const Arc& arc, i64 along_nd) const;

private:
    Orientation orientation_;
    Rotation rotation_;
    std::array<Q3, GridFacts::kStations> dirs_;
    std::array<LatLngNd, GridFacts::kStations> places_;
};

// "60.876° N, 26.416° E"
std::string place_text(LatLngNd ll, int decimals = 3);

// The Earth's mean radius, for lengths along the rings; and an arc's length on it, in metres.
constexpr i64 kEarthRadiusM = 6'371'000;
i64 arc_length_m(i64 angle_nd);

} // namespace ucbid::olap
