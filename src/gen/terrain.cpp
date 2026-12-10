#include "gen/terrain.hpp"

#include "core/fixed.hpp"
#include "core/hash.hpp"
#include "core/random.hpp"
#include "core/trig.hpp"
#include "gen/people.hpp"
#include "olap/grid.hpp"

#include <algorithm>
#include <array>
#include <tuple>
#include <functional>
#include <queue>

namespace ucbid::gen {

namespace {

using planet::BoundaryKind;
namespace glim = planet::glim;

constexpr u32 kNone = 0xFFFFFFFFu;

// H3's average hexagon edge, metres, by resolution: the centres of neighbours are √3 times it apart.
constexpr std::array<i64, 8> kEdgeM{1'281'256, 483'057, 182'513, 68'979, 26'072, 9'854, 3'725, 1'406};

struct Cells {
    std::vector<planet::CellId> id;
    std::vector<std::array<u32, 6>> next; // neighbours' indices; kNone past a pentagon's five
    std::vector<std::array<i64, 3>> pos;  // centre, metres on a sphere of the planet's radius
    i64 spacing_km = 15;                  // between neighbouring centres
    usize size() const { return id.size(); }
};

Cells cells_of(const planet::Grid& grid, int res, i64 radius_km) {
    Cells c;
    c.id = planet::canonical_cells(grid, res);
    std::vector<std::pair<planet::CellId, u32>> sorted;
    const bool in_order = std::is_sorted(c.id.begin(), c.id.end());
    if (!in_order) {
        sorted.reserve(c.id.size());
        for (usize i = 0; i < c.id.size(); ++i) sorted.emplace_back(c.id[i], static_cast<u32>(i));
        std::sort(sorted.begin(), sorted.end());
    }
    auto index = [&](planet::CellId cell) -> u32 {
        if (in_order) {
            const auto it = std::lower_bound(c.id.begin(), c.id.end(), cell);
            return it != c.id.end() && *it == cell ? static_cast<u32>(it - c.id.begin()) : kNone;
        }
        const auto it = std::lower_bound(sorted.begin(), sorted.end(), std::make_pair(cell, u32{0}));
        return it != sorted.end() && it->first == cell ? it->second : kNone;
    };
    c.next.resize(c.id.size());
    c.pos.resize(c.id.size());
    for (usize i = 0; i < c.id.size(); ++i) {
        std::array<u32, 6> n;
        n.fill(kNone);
        const auto around = grid.neighbours(c.id[i]);
        for (usize k = 0; k < around.size() && k < 6; ++k) n[k] = index(around[k]);
        c.next[i] = n;
        const Vec3i v = grid.centre(c.id[i]); // millimetres on the Earth's sphere
        c.pos[i] = {v.x / 1000 * radius_km / 6371, v.y / 1000 * radius_km / 6371, v.z / 1000 * radius_km / 6371};
    }
    c.spacing_km = std::max<i64>(1, kEdgeM[static_cast<usize>(std::clamp(res, 0, 7))] * 1732 / 1000 * radius_km / 6371 / 1000);
    return c;
}

// A whole number in [0, n) for a cell, from a seed: the same whenever it is asked.
u64 cell_hash(Seed s, usize i) { return hash_combine(s.value, u64{i}); }
i64 cell_signed(Seed s, usize i, i64 amplitude) {
    return static_cast<i64>(cell_hash(s, i) % static_cast<u64>(2 * amplitude + 1)) - amplitude;
}

// A step's cost for growing over the cells: uneven at three scales (the grid's coarser cells, then the
// cell), and differently for each grower, so fronts spread unevenly and the shapes come out ragged,
// not round.
u32 rough_cost(const planet::Grid& grid, const Cells& c, Seed s, u32 who, u32 cell, int res) {
    const u64 a = hash_combine(s.value ^ who, grid.parent(c.id[cell], std::max(0, res - 3)));
    const u64 b = hash_combine(s.value ^ (u64{who} << 20), grid.parent(c.id[cell], std::max(0, res - 2)));
    return static_cast<u32>(2 + a % 24 + b % 10 + hash_combine(s.value, cell) % 4);
}

// Grows regions from seeds over the cells, each step costing so much (Dijkstra's way): the cells'
// owners. `allowed` limits where they may go; `stop_at` stops once so many cells are taken.
std::vector<u32> grow(const Cells& c, const std::vector<std::pair<u32, u32>>& seeds, // (cell, owner)
                      const std::function<u32(u32 owner, u32 cell)>& cost,
                      const std::function<bool(u32 owner, u32 cell)>& allowed, usize stop_at) {
    std::vector<u32> owner(c.size(), kNone);
    using Item = std::pair<u64, u32>; // (cost << 32 | cell, owner)
    std::priority_queue<Item, std::vector<Item>, std::greater<Item>> q;
    for (auto [cell, who] : seeds)
        if (cell != kNone && allowed(who, cell)) q.push({u64{cell}, who});
    usize taken = 0;
    while (!q.empty() && taken < stop_at) {
        const auto [key, who] = q.top();
        q.pop();
        const u32 cell = static_cast<u32>(key & 0xFFFFFFFFu);
        if (owner[cell] != kNone) continue;
        owner[cell] = who;
        ++taken;
        const u64 at = key >> 32;
        for (u32 n : c.next[cell])
            if (n != kNone && owner[n] == kNone && allowed(who, n)) q.push({((at + cost(who, n)) << 32) | n, who});
    }
    return owner;
}

// Hops from a set of cells, through allowed ones, with the source each came from.
void spread(const Cells& c, const std::vector<u32>& sources, const std::vector<u32>& source_ids,
            const std::function<bool(u32)>& allowed, std::vector<u32>& hops, std::vector<u32>& from) {
    hops.assign(c.size(), kNone);
    from.assign(c.size(), kNone);
    std::vector<u32> frontier;
    for (usize k = 0; k < sources.size(); ++k) {
        hops[sources[k]] = 0;
        from[sources[k]] = source_ids[k];
        frontier.push_back(sources[k]);
    }
    for (u32 h = 1; !frontier.empty(); ++h) {
        std::vector<u32> next;
        for (u32 cell : frontier)
            for (u32 n : c.next[cell])
                if (n != kNone && hops[n] == kNone && allowed(n)) {
                    hops[n] = h;
                    from[n] = from[cell];
                    next.push_back(n);
                }
        frontier = std::move(next);
    }
}

// A name of two or three syllables, from a seed.
std::string made_name(Seed seed) {
    static constexpr std::array<const char*, 20> kOnset{"T", "K", "S", "V", "M", "R", "L", "N", "Th", "D",
                                                        "Br", "G", "Z", "P", "H", "F", "C", "Tr", "St", "W"};
    static constexpr std::array<const char*, 9> kVowel{"a", "e", "i", "o", "u", "ae", "ia", "ei", "ou"};
    static constexpr std::array<const char*, 9> kCoda{"", "n", "r", "s", "th", "l", "m", "nd", "rn"};
    Rng rng(seed);
    const u64 syllables = 2 + rng.below(2);
    std::string name;
    for (u64 k = 0; k < syllables; ++k) {
        std::string onset = (k == 0 || rng.below(4) != 0) ? kOnset[rng.below(kOnset.size())] : "";
        if (k > 0 && !onset.empty()) onset[0] = static_cast<char>(onset[0] - 'A' + 'a');
        name += onset.empty() && k == 0 ? "A" : onset;
        name += kVowel[rng.below(kVowel.size())];
        if (k + 1 == syllables || rng.below(3) == 0) name += kCoda[rng.below(kCoda.size())];
    }
    return name;
}

// A plate's motion: turning about a pole.
struct Motion {
    std::array<i64, 3> pole; // unit, millionths
    i64 rate_urad = 0;       // microradians a million years: 7,848 is 50 mm a year at the Earth's radius
};

// Its velocity at a point (metres from the centre), mm a year: ω × r.
std::array<i64, 3> velocity(const Motion& m, const std::array<i64, 3>& r) {
    const auto& p = m.pole;
    const std::array<i64, 3> x{p[1] * r[2] - p[2] * r[1], p[2] * r[0] - p[0] * r[2], p[0] * r[1] - p[1] * r[0]};
    // x is in millionths of a metre's worth; m × µrad/Myr = 10⁻¹² m/yr = 10⁻⁹ mm/yr
    return {x[0] / 1'000'000 * m.rate_urad / 1'000'000'000, x[1] / 1'000'000 * m.rate_urad / 1'000'000'000,
            x[2] / 1'000'000 * m.rate_urad / 1'000'000'000};
}

i64 dot(const std::array<i64, 3>& a, const std::array<i64, 3>& b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }

// A falloff from 1000 at the source to 0 at `width` km, squared.
i64 falloff(i64 d_km, i64 width_km) {
    if (d_km >= width_km) return 0;
    const i64 f = 1000 - d_km * 1000 / width_km;
    return f * f / 1000;
}

} // namespace

std::vector<LandStation> land_stations(const planet::EarthMap& map) {
    const olap::Layout layout;
    std::vector<LandStation> out;
    for (usize st = 0; st < olap::GridFacts::kStations; ++st) {
        const LatLngNd ll = layout.station_at(st);
        const planet::LatLng where{static_cast<double>(ll.lat) * 3.14159265358979323846 / 180e9,
                                   static_cast<double>(ll.lng) * 3.14159265358979323846 / 180e9};
        const auto index = map.index_of(map.grid().cell_at(where, map.data().resolution));
        if (index && map.data().land[*index]) out.push_back({static_cast<u8>(st), *index});
    }
    return out;
}

namespace {

std::string rock_text(u8 rock, bool active) {
    switch (rock & glim::kClassMask) {
    case glim::AcidPlutonics: return active ? "granite under young mountains" : "granite and gneiss of an old shield, stable rock";
    case glim::Metamorphics: return active ? "folded and faulted metamorphic rock" : "gneiss and schist of an old shield";
    case glim::IntermediatePlutonics: return "diorite under a volcanic arc";
    case glim::BasicPlutonics: return "gabbro, dark and strong";
    case glim::AcidVolcanics:
    case glim::IntermediateVolcanics: return "volcanic rock over an active margin";
    case glim::Pyroclastics: return "volcanic ash and tuff";
    case glim::BasicVolcanics: return active ? "basalt lavas of a rift" : "basalt, laid down in floods";
    case glim::CarbonateSediments: return "limestone over the old basement";
    case glim::SiliciclasticSediments: return "sandstone and shale over the old basement";
    case glim::MixedSediments: return "layered sediments over the old basement";
    case glim::UnconsolidatedSediments: return "loose sediments of a lowland basin";
    case glim::Evaporites: return "salt and gypsum of a dry basin";
    case glim::IceAndGlaciers: return "ice over the rock";
    default: return "rock of the continent";
    }
}

} // namespace

civic::SiteTable planet_sites(const planet::EarthMap& map, const PlanetParams& params, Seed seed) {
    const planet::Earth& e = map.data();
    const planet::Grid& grid = map.grid();
    const olap::Layout layout;
    const i64 spacing = std::max<i64>(1, kEdgeM[static_cast<usize>(std::clamp(e.resolution, 0, 7))] * 1732 / 1000 *
                                             params.radius_km / 6371 / 1000);
    const i64 mean_c10 = planet_clock(params).surface_dk - 2732;
    struct Made {
        civic::SiteInfo info;
        u8 station;
        i64 score;
    };
    std::vector<Made> made;
    for (const LandStation& ls : land_stations(map)) {
        civic::SiteInfo s;
        const u32 at = ls.index;
        // the sea, through the land
        i64 coast_hops = -1;
        {
            std::vector<u32> frontier{at}, seen{at};
            for (i64 h = 0; h < 3000 / spacing && coast_hops < 0 && !frontier.empty(); ++h) {
                std::vector<u32> next;
                for (u32 i : frontier) {
                    for (planet::CellId nb : grid.neighbours(map.cell(i))) {
                        const auto j = map.index_of(nb);
                        if (!j || std::find(seen.begin(), seen.end(), *j) != seen.end()) continue;
                        if (!e.land[*j]) {
                            coast_hops = h + 1;
                            break;
                        }
                        seen.push_back(*j);
                        next.push_back(*j);
                    }
                    if (coast_hops >= 0) break;
                }
                frontier = std::move(next);
                if (seen.size() > 40'000) break;
            }
        }
        s.coast_km = static_cast<i32>(coast_hops < 0 ? 3000 : std::max<i64>(5, coast_hops * spacing - spacing / 2));
        const LatLngNd ll = layout.station_at(ls.station);
        s.lat_udeg = static_cast<i32>(ll.lat / 1000);
        s.lng_udeg = static_cast<i32>(ll.lng / 1000);
        s.cell = grid.to_string(grid.centre_child(map.cell(at), 9));
        // the climate
        const i64 lat = std::abs(i64{e.latitude[at]});
        const SinCos sc = sin_cos(lat * 1'000'000'000);
        const i64 sin2_milli = mul_div(mul_div(std::abs(sc.sin), std::abs(sc.sin), kQ60), 1000, kQ60);
        const i64 temp_c10 = mean_c10 + 167 - 500 * sin2_milli / 1000 - 65 * std::max<i64>(0, e.elevation[at]) / 1000;
        const bool ice = (e.rock[at] & glim::kClassMask) == glim::IceAndGlaciers;
        const bool subtropical = lat >= 15 && lat <= 35;
        i64 dry = (subtropical ? 2 : 0) + (s.coast_km > 800) + (s.coast_km > 1500) + (temp_c10 > 250) - (lat < 10) -
                  (lat >= 40 && lat <= 65) - (s.coast_km < 100);
        if (ice) dry = 1;
        s.water = dry <= 0 ? civic::Water::Plenty : dry == 1 ? civic::Water::Some : dry == 2 ? civic::Water::Scarce : civic::Water::None;
        s.cooling_w_m2 = temp_c10 < 0     ? 35
                         : temp_c10 < 80  ? 30
                         : temp_c10 < 160 ? 25
                         : temp_c10 < 220 ? 18
                         : s.water == civic::Water::None || s.water == civic::Water::Scarce ? 8
                                                                                           : 12;
        static constexpr std::array<i64, 8> kGridMw{100, 200, 300, 500, 800, 1000, 1500, 2000};
        s.grid_w = kGridMw[Rng(seed.child("site-grid").child(u64{ls.station})).below(kGridMw.size())] * 1'000'000;
        const planet::BoundaryKind near = e.edge[at] < e.boundaries.size() ? e.boundaries[e.edge[at]].kind : planet::BoundaryKind::None;
        s.seismic = e.edge_km[at] < 250 && near != planet::BoundaryKind::None && near != planet::BoundaryKind::SpreadingRidge;
        s.forest = lat < 12 && s.water == civic::Water::Plenty && temp_c10 > 220;
        s.rock = rock_text(e.rock[at], s.seismic);
        // its name: the region and the country it is in
        const u16 country = e.country[at], region = e.region[at];
        s.place = region ? e.regions[region].name + ", " + e.countries[country].name
                  : country ? e.countries[country].name
                            : "the land at " + olap::place_text(ll, 1);
        s.id = "station" + std::to_string(ls.station);
        const i64 score = s.coast_km / 10 + static_cast<i64>(s.water) * 60 + (35 - s.cooling_w_m2) * 4 +
                          (2'000'000'000 - s.grid_w) / 20'000'000 + (s.seismic ? 40 : 0) + (s.forest ? 30 : 0);
        made.push_back({s, ls.station, score});
    }
    std::stable_sort(made.begin(), made.end(), [](const Made& a, const Made& b) { return a.score < b.score; });
    if (!made.empty()) {
        const usize last = made.size() - 1;
        made[0].info.difficulty = "Easy";
        if (made.size() >= 3) made[last / 3 == 0 ? 1 : last / 3].info.difficulty = "Normal";
        if (made.size() >= 3) made[made.size() >= 4 ? 2 * last / 3 : last].info.difficulty = "Hard";
        if (made.size() >= 4) made[last].info.difficulty = "Very hard";
    }
    civic::SiteTable t;
    for (const Made& m : made) {
        t.sites.push_back(m.info);
        t.stations.push_back(m.station);
    }
    return t;
}

std::string generated_country_code(u8 tradition, usize country) {
    std::string t = std::to_string(tradition);
    if (t.size() < 2) t.insert(t.begin(), '0');
    return "#" + t + "-" + std::to_string(country);
}

planet::Earth generate_earth(const planet::Grid& grid, Seed seed, const PlanetParams& params, int res) {
    const Seed s = seed.child("terrain");
    Rng rng(s.child("draws"));
    const Cells c = cells_of(grid, res, params.radius_km);
    const usize n = c.size();
    const i64 km = c.spacing_km;

    // 1. the continental crust: cratons, some seeded at OLAP stations
    const olap::Layout layout;
    std::vector<u32> station_cells;
    for (usize st = 0; st < olap::GridFacts::kStations; ++st) {
        const LatLngNd ll = layout.station_at(st);
        const planet::LatLng where{static_cast<double>(ll.lat) * 3.14159265358979323846 / 180e9,
                                   static_cast<double>(ll.lng) * 3.14159265358979323846 / 180e9};
        const planet::CellId cell = grid.cell_at(where, res);
        const auto it = std::lower_bound(c.id.begin(), c.id.end(), cell);
        station_cells.push_back(it != c.id.end() && *it == cell ? static_cast<u32>(it - c.id.begin()) : kNone);
    }
    const i64 dry_permille = 1000 - std::clamp<i64>(params.water_permille, 100, 950);
    const usize crust_target = static_cast<usize>(static_cast<i64>(n) * std::min<i64>(950, dry_permille + 60) / 1000);
    std::vector<std::pair<u32, u32>> craton_seeds;
    {
        std::vector<usize> order(olap::GridFacts::kStations);
        for (usize k = 0; k < order.size(); ++k) order[k] = k;
        for (usize k = order.size(); k > 1; --k) std::swap(order[k - 1], order[rng.below(k)]);
        const usize at_stations = 4 + rng.below(4);
        for (usize k = 0; k < at_stations; ++k) craton_seeds.push_back({station_cells[order[k]], static_cast<u32>(k)});
        const usize more = 3 + rng.below(6);
        for (usize k = 0; k < more; ++k)
            craton_seeds.push_back({static_cast<u32>(rng.below(n)), static_cast<u32>(at_stations + k)});
    }
    std::vector<u32> craton_speed;
    for (usize k = 0; k < craton_seeds.size(); ++k) craton_speed.push_back(static_cast<u32>(2 + rng.below(4)));
    const Seed jitter = s.child("jitter");
    const std::vector<u32> craton = grow(
        c, craton_seeds, [&](u32 who, u32 cell) { return craton_speed[who] * rough_cost(grid, c, jitter, who, cell, res); },
        [](u32, u32) { return true; }, crust_target);
    std::vector<u8> continental(n);
    for (usize i = 0; i < n; ++i) continental[i] = craton[i] != kNone;

    // 2. the plates and their motions
    const usize plates = static_cast<usize>(std::clamp<i64>(6 + 8 * params.tectonics_permille / 1000 + static_cast<i64>(rng.below(5)), 5, 24));
    std::vector<std::pair<u32, u32>> plate_seeds;
    std::vector<u32> plate_speed;
    std::vector<Motion> motion;
    for (usize p = 0; p < plates; ++p) {
        plate_seeds.push_back({static_cast<u32>(rng.below(n)), static_cast<u32>(p)});
        plate_speed.push_back(static_cast<u32>(1 + rng.below(4)));
        Motion m;
        // a pole: a random direction, near enough unit (millionths)
        const i64 lat = static_cast<i64>(rng.below(180'000)) - 90'000, lng = static_cast<i64>(rng.below(360'000)) - 180'000;
        const SinCos a = sin_cos(lat * 1'000'000), b = sin_cos(lng * 1'000'000);
        m.pole = {mul_div(std::abs(a.cos), std::abs(b.cos), kQ60) / (kQ60 / 1'000'000) * ((a.cos < 0) != (b.cos < 0) ? -1 : 1),
                  mul_div(std::abs(a.cos), std::abs(b.sin), kQ60) / (kQ60 / 1'000'000) * ((a.cos < 0) != (b.sin < 0) ? -1 : 1),
                  a.sin / (kQ60 / 1'000'000)};
        // 20 to 100 mm a year at its fastest, more on a more active planet
        const i64 top_mm = (20 + static_cast<i64>(rng.below(81))) * std::clamp<i64>(params.tectonics_permille, 200, 2000) / 1000;
        m.rate_urad = top_mm * 1'000'000 / std::max<i64>(params.radius_km, 1000); // mm/yr ÷ km, in µrad/Myr
        motion.push_back(m);
    }
    const std::vector<u32> plate = grow(
        c, plate_seeds, [&](u32 who, u32 cell) { return plate_speed[who] * rough_cost(grid, c, jitter.child(1), who, cell, res); },
        [](u32, u32) { return true; }, n);

    // distance from the continents' edge, either way
    std::vector<u32> margin_cells, margin_ids, coast_hops, coast_from;
    for (usize i = 0; i < n; ++i)
        for (u32 nb : c.next[i])
            if (nb != kNone && continental[nb] != continental[i]) {
                margin_cells.push_back(static_cast<u32>(i));
                margin_ids.push_back(0);
                break;
            }
    spread(c, margin_cells, margin_ids, [](u32) { return true; }, coast_hops, coast_from);

    // 3. the boundaries: each boundary cell, its kind and speed; grouped into steps
    planet::Earth e;
    e.resolution = res;
    e.boundaries.push_back({});
    std::vector<u32> step_of(n, kNone);
    std::vector<u32> boundary_cells, boundary_steps;
    std::vector<i64> step_speed{0}; // closing (positive) or opening (negative), mm a year
    {
        struct Key {
            u32 a, b;
            planet::CellId block;
            bool operator<(const Key& o) const { return std::tie(a, b, block) < std::tie(o.a, o.b, o.block); }
        };
        std::vector<std::pair<Key, u32>> keys; // sorted on the fly
        const int block_res = std::max(0, res - 2);
        for (usize i = 0; i < n; ++i) {
            u32 other = kNone;
            for (u32 nb : c.next[i])
                if (nb != kNone && plate[nb] != plate[i]) {
                    other = nb;
                    break;
                }
            if (other == kNone) continue;
            const u32 pa = std::min(plate[i], plate[other]), pb = std::max(plate[i], plate[other]);
            const Key key{pa, pb, grid.parent(c.id[i], block_res)};
            auto it = std::lower_bound(keys.begin(), keys.end(), std::make_pair(key, u32{0}),
                                       [](const auto& x, const auto& y) { return x.first < y.first; });
            u32 step;
            if (it != keys.end() && !(key < it->first) && !(it->first < key)) {
                step = it->second;
            } else {
                // a new step: its kind from the motion across it here
                const auto va = velocity(motion[plate[i]], c.pos[i]), vb = velocity(motion[plate[other]], c.pos[i]);
                std::array<i64, 3> normal{c.pos[other][0] - c.pos[i][0], c.pos[other][1] - c.pos[i][1], c.pos[other][2] - c.pos[i][2]};
                const i64 len = std::max<i64>(1, isqrt(dot(normal, normal)));
                const std::array<i64, 3> rel{va[0] - vb[0], va[1] - vb[1], va[2] - vb[2]};
                const i64 closing = dot(rel, normal) / len; // mm a year, i moving into other
                const i64 speed = isqrt(dot(rel, rel));
                const bool cont_a = continental[i] != 0, cont_b = continental[other] != 0;
                BoundaryKind kind;
                if (std::abs(closing) * 3 < speed) {
                    kind = cont_a || cont_b ? BoundaryKind::ContinentalTransform : BoundaryKind::OceanicTransform;
                } else if (closing < 0) {
                    kind = cont_a && cont_b ? BoundaryKind::ContinentalRift
                           : cont_a || cont_b ? BoundaryKind::ContinentalRift
                                              : BoundaryKind::SpreadingRidge;
                } else {
                    // the sea floor goes down under a continent within a few hundred km of it
                    const bool near_land = coast_hops[i] != kNone && coast_hops[i] * c.spacing_km < 400;
                    kind = cont_a && cont_b              ? BoundaryKind::ContinentalConvergent
                           : cont_a || cont_b || near_land ? BoundaryKind::Subduction
                                                           : BoundaryKind::OceanicConvergent;
                }
                step = static_cast<u32>(e.boundaries.size());
                planet::EarthBoundary b;
                b.plate_a = static_cast<u8>(pa + 1);
                b.plate_b = static_cast<u8>(pb + 1);
                b.kind = kind;
                b.velocity = static_cast<u16>(std::min<i64>(65'535, speed * 10));
                b.age = kind == BoundaryKind::SpreadingRidge ? i16{0} : i16{-1};
                e.boundaries.push_back(b);
                step_speed.push_back(closing);
                keys.insert(it, {key, step});
            }
            step_of[i] = step;
            boundary_cells.push_back(static_cast<u32>(i));
            boundary_steps.push_back(step);
        }
    }
    std::vector<u32> edge_hops, edge_from;
    spread(c, boundary_cells, boundary_steps, [](u32) { return true; }, edge_hops, edge_from);

    // the sea floor's age: from the ridges through the oceanic crust, at the ridge's half rate
    std::vector<u32> ridge_cells, ridge_ids;
    for (usize k = 0; k < boundary_cells.size(); ++k)
        if (e.boundaries[boundary_steps[k]].kind == BoundaryKind::SpreadingRidge) {
            ridge_cells.push_back(boundary_cells[k]);
            ridge_ids.push_back(boundary_steps[k]);
        }
    std::vector<u32> age_hops, age_from;
    spread(c, ridge_cells, ridge_ids, [&](u32 cell) { return continental[cell] == 0; }, age_hops, age_from);

    // 4. the heights
    std::vector<i64> h(n);
    const Seed noise = s.child("noise");
    static constexpr std::array<i64, 6> kAmp{0, 900, 600, 380, 220, 120}; // metres, by resolution
    for (usize i = 0; i < n; ++i) {
        const i64 margin_km = coast_hops[i] == kNone ? 2000 : coast_hops[i] * km;
        if (continental[i]) {
            h[i] = 750 - 1000 * falloff(margin_km, 250) / 1000; // the shelf and slope at the edge
        } else {
            i64 age_myr = 120;
            if (age_hops[i] != kNone) {
                const i64 half_rate = std::max<i64>(5, std::abs(step_speed[age_from[i]]) / 2); // km/Myr
                age_myr = std::min<i64>(180, age_hops[i] * km / half_rate);
            }
            const i64 depth = std::min<i64>(6200, 2600 + 350 * isqrt(age_myr * 100) / 10);
            const i64 slope = std::min<i64>(1000, margin_km * 1000 / 150);
            h[i] = -(200 + (depth - 200) * slope / 1000);
        }
        // the nearest boundary's work
        if (edge_from[i] != kNone) {
            const planet::EarthBoundary& b = e.boundaries[edge_from[i]];
            const i64 d = edge_hops[i] * km;
            const i64 strength = std::min<i64>(1000, std::abs(step_speed[edge_from[i]]) * 1000 / 40);
            switch (b.kind) {
            case BoundaryKind::ContinentalConvergent: h[i] += 4200 * strength / 1000 * falloff(d, 450) / 1000; break;
            case BoundaryKind::Subduction:
                if (continental[i]) h[i] += 2800 * strength / 1000 * falloff(std::abs(d - 120), 260) / 1000;
                else h[i] -= 2800 * strength / 1000 * falloff(d, 110) / 1000;
                break;
            case BoundaryKind::OceanicConvergent:
                if (plate[i] + 1 == b.plate_a) h[i] += 3600 * strength / 1000 * falloff(std::abs(d - 90), 90) / 1000;
                else h[i] -= 3000 * strength / 1000 * falloff(d, 90) / 1000;
                break;
            case BoundaryKind::ContinentalRift: h[i] -= 900 * falloff(d, 90) / 1000; break;
            case BoundaryKind::ContinentalTransform:
            case BoundaryKind::OceanicTransform: h[i] += 300 * falloff(d, 40) / 1000 - 150; break;
            default: break;
            }
        }
        // noise at every scale of the grid's hierarchy
        for (int r = 1; r <= std::min(res, 5); ++r) {
            const planet::CellId up = grid.parent(c.id[i], r);
            const i64 wobble = cell_signed(noise.child(u64(r)), static_cast<usize>(up % 1'000'000'007), kAmp[static_cast<usize>(r)]);
            // the land's hollows shallower than its hills, the sea floor's relief half the land's
            h[i] += continental[i] ? (wobble < 0 ? wobble / 2 : wobble) : wobble / 2;
        }
    }
    // smoothed twice, to round off the hexagons of the coarse noise
    for (int pass = 0; pass < 2; ++pass) {
        std::vector<i64> out(n);
        for (usize i = 0; i < n; ++i) {
            i64 sum = 2 * h[i], count = 2;
            for (u32 nb : c.next[i])
                if (nb != kNone) sum += h[nb], ++count;
            out[i] = sum / count;
        }
        h = std::move(out);
    }

    // 5. the sea: its level where the planet's share of the surface is under it
    {
        std::vector<i64> sorted = h;
        const usize at = static_cast<usize>(static_cast<i64>(n) * std::clamp<i64>(params.water_permille, 0, 999) / 1000);
        std::nth_element(sorted.begin(), sorted.begin() + static_cast<std::ptrdiff_t>(at), sorted.end());
        const i64 level = sorted[at];
        for (i64& v : h) v -= level;
    }
    // hollows below the sea's level but cut off from it, and small: lakes and low ground, so land
    {
        std::vector<u32> sea_piece(n, kNone);
        for (usize i = 0; i < n; ++i) {
            if (h[i] >= 0 || sea_piece[i] != kNone) continue;
            std::vector<u32> cells{static_cast<u32>(i)}, stack{static_cast<u32>(i)};
            sea_piece[i] = static_cast<u32>(i);
            while (!stack.empty()) {
                const u32 cell = stack.back();
                stack.pop_back();
                for (u32 nb : c.next[cell])
                    if (nb != kNone && h[nb] < 0 && sea_piece[nb] == kNone) {
                        sea_piece[nb] = static_cast<u32>(i);
                        stack.push_back(nb);
                        cells.push_back(nb);
                    }
            }
            if (cells.size() < std::max<usize>(4, n / 2000))
                for (u32 cell : cells) h[cell] = 2 + static_cast<i64>(cell_hash(s.child("lake"), cell) % 40);
        }
    }

    // 6. the cells' values
    e.elevation.resize(n);
    e.lowest.resize(n);
    e.highest.resize(n);
    e.land.resize(n);
    e.country.assign(n, 0);
    e.region.assign(n, 0);
    e.latitude.resize(n);
    e.rock.resize(n);
    e.plate.resize(n);
    e.edge.resize(n);
    e.edge_km.resize(n);
    e.ridge.assign(n, 0);
    e.ridge_km.assign(n, 65535);
    e.island.assign(n, 0);
    const PlanetClock clock = planet_clock(params);
    const i64 mean_c10 = clock.surface_dk - 2732; // tenths of a degree
    for (usize i = 0; i < n; ++i) {
        const i64 v = std::clamp<i64>(h[i], -10'900, 8'800);
        e.elevation[i] = static_cast<i16>(v);
        const i64 relief = 40 + std::abs(cell_signed(noise.child(9), i, 120)) + (v > 1500 ? (v - 1500) / 3 : 0);
        e.lowest[i] = static_cast<i16>(std::clamp<i64>(v - relief, -11'000, 8'800));
        e.highest[i] = static_cast<i16>(std::clamp<i64>(v + relief, -11'000, 8'848));
        e.land[i] = v >= 0;
        const auto& p = c.pos[i];
        const i64 lat_nd = atan2_nd(p[2], isqrt(p[0] * p[0] + p[1] * p[1]));
        e.latitude[i] = static_cast<i8>((lat_nd + (lat_nd >= 0 ? 500'000'000 : -500'000'000)) / 1'000'000'000);
        e.plate[i] = static_cast<u8>(plate[i] + 1);
        e.edge[i] = static_cast<u16>(edge_from[i] == kNone ? 0 : edge_from[i]);
        e.edge_km[i] = static_cast<u16>(edge_hops[i] == kNone ? 65535 : std::min<i64>(65'534, edge_hops[i] * km));
    }
    // the ridges, through the sea
    {
        std::vector<u32> hops, from;
        std::vector<u32> wet_ridges, wet_ids;
        for (usize k = 0; k < ridge_cells.size(); ++k)
            if (!e.land[ridge_cells[k]]) wet_ridges.push_back(ridge_cells[k]), wet_ids.push_back(ridge_ids[k]);
        spread(c, wet_ridges, wet_ids, [&](u32 cell) { return e.land[cell] == 0; }, hops, from);
        for (usize i = 0; i < n; ++i)
            if (hops[i] != kNone) {
                e.ridge[i] = static_cast<u16>(from[i]);
                e.ridge_km[i] = static_cast<u16>(std::min<i64>(65'534, hops[i] * km));
            }
    }

    // the land's pieces: continents, and the islands of oceanic crust
    std::vector<u32> piece(n, kNone);
    std::vector<usize> piece_size;
    for (usize i = 0; i < n; ++i) {
        if (!e.land[i] || piece[i] != kNone) continue;
        const u32 id = static_cast<u32>(piece_size.size());
        std::vector<u32> stack{static_cast<u32>(i)};
        piece[i] = id;
        usize count = 0;
        while (!stack.empty()) {
            const u32 cell = stack.back();
            stack.pop_back();
            ++count;
            for (u32 nb : c.next[cell])
                if (nb != kNone && e.land[nb] && piece[nb] == kNone) piece[nb] = id, stack.push_back(nb);
        }
        piece_size.push_back(count);
    }
    const usize big = std::max<usize>(8, n / 1000);   // a continent: a thousandth of the surface or more
    const usize small = std::max<usize>(2, n / 10'000); // an island of oceanic crust: under a ten-thousandth
    e.continents.push_back("");
    std::vector<u16> continent_of(piece_size.size(), 0);
    for (usize k = 0; k < piece_size.size(); ++k)
        if (piece_size[k] >= big) {
            continent_of[k] = static_cast<u16>(e.continents.size());
            e.continents.push_back(made_name(s.child("continent").child(u64{k})));
        }
    for (usize i = 0; i < n; ++i)
        if (e.land[i] && piece_size[piece[i]] < small && !continental[i]) e.island[i] = 1;

    // countries over the land, and regions within them, each country in a naming tradition
    e.countries.push_back({});
    e.regions.push_back({});
    {
        std::vector<std::pair<u32, u32>> seeds;
        std::vector<u32> land_cells;
        for (usize i = 0; i < n; ++i)
            if (e.land[i]) land_cells.push_back(static_cast<u32>(i));
        const usize want = std::max<usize>(1, land_cells.size() / std::max<usize>(1, n / 600));
        for (usize k = 0; k < want && !land_cells.empty(); ++k)
            seeds.push_back({land_cells[rng.below(land_cells.size())], static_cast<u32>(k)});
        // a seed for every piece of land of any size that has none: one country each
        std::vector<u8> seeded(piece_size.size(), 0);
        for (auto [cell, who] : seeds) seeded[piece[cell]] = 1;
        for (u32 cell : land_cells)
            if (!seeded[piece[cell]] && piece_size[piece[cell]] >= small) {
                seeded[piece[cell]] = 1;
                seeds.push_back({cell, static_cast<u32>(seeds.size())});
            }
        const std::vector<u32> country = grow(
            c, seeds, [&](u32 who, u32 cell) { return rough_cost(grid, c, jitter.child(2), who, cell, res); },
            [&](u32, u32 cell) { return e.land[cell] != 0; }, n);
        std::vector<usize> cells_in(seeds.size(), 0);
        for (usize i = 0; i < n; ++i)
            if (country[i] != kNone) ++cells_in[country[i]];
        std::vector<u16> number(seeds.size(), 0);
        for (usize k = 0; k < seeds.size(); ++k) {
            if (cells_in[k] == 0) continue;
            number[k] = static_cast<u16>(e.countries.size());
            const u8 tradition = static_cast<u8>(rng.below(static_cast<u64>(Tradition::Count)));
            planet::EarthCountry ec;
            ec.code = generated_country_code(tradition, e.countries.size());
            ec.name = made_name(s.child("country").child(u64{k}));
            ec.continent = continent_of[piece[seeds[k].first]];
            e.countries.push_back(ec);
        }
        // regions: so many a country by its size, grown within it
        std::vector<std::pair<u32, u32>> region_seeds;
        std::vector<u16> region_country;
        for (usize k = 0; k < seeds.size(); ++k) {
            if (cells_in[k] == 0) continue;
            const usize count = std::clamp<usize>(cells_in[k] / std::max<usize>(1, n / 4000), 1, 12);
            std::vector<u32> mine;
            for (u32 cell : land_cells)
                if (country[cell] == k) mine.push_back(cell);
            for (usize r = 0; r < count; ++r) {
                region_seeds.push_back({r == 0 ? seeds[k].first : mine[rng.below(mine.size())], static_cast<u32>(region_seeds.size())});
                region_country.push_back(number[k]);
            }
        }
        const std::vector<u32> region = grow(
            c, region_seeds, [&](u32 who, u32 cell) { return rough_cost(grid, c, jitter.child(3), who, cell, res); },
            [&](u32 who, u32 cell) { return e.land[cell] != 0 && country[cell] != kNone && number[country[cell]] == region_country[who]; }, n);
        static constexpr std::array<const char*, 5> kKinds{"Province", "Region", "State", "District", "County"};
        const char* kind = kKinds[rng.below(kKinds.size())];
        std::vector<u16> region_number(region_seeds.size(), 0);
        for (usize i = 0; i < n; ++i) {
            if (country[i] == kNone) continue;
            e.country[i] = number[country[i]];
            const u32 r = region[i];
            if (r == kNone || region_country[r] != e.country[i]) continue; // a region grown across a border: none
            if (region_number[r] == 0) {
                region_number[r] = static_cast<u16>(e.regions.size());
                planet::EarthRegion er;
                er.code = e.countries[e.country[i]].code + "-" + std::to_string(r);
                er.name = made_name(s.child("region").child(u64{r}));
                er.kind = kind;
                er.country = e.country[i];
                e.regions.push_back(er);
            }
            e.region[i] = region_number[r];
        }
    }

    // the rock at the surface, from the crust, the boundaries, the heights and the climate
    for (usize i = 0; i < n; ++i) {
        if (!e.land[i]) {
            e.rock[i] = glim::None;
            continue;
        }
        const i64 v = e.elevation[i];
        const SinCos sc = sin_cos(i64{e.latitude[i]} * 1'000'000'000);
        const i64 sin2_milli = mul_div(mul_div(std::abs(sc.sin), std::abs(sc.sin), kQ60), 1000, kQ60);
        const i64 temp_c10 = mean_c10 + 167 - 500 * sin2_milli / 1000 - 65 * v / 1000;
        const u64 pick = cell_hash(s.child("rock"), static_cast<usize>(grid.parent(c.id[i], std::max(0, res - 1)) % 1'000'000'007)) % 100;
        u8 rock;
        const planet::EarthBoundary* b = edge_from[i] != kNone ? &e.boundaries[edge_from[i]] : nullptr;
        const i64 d = edge_hops[i] == kNone ? 100'000 : edge_hops[i] * km;
        if (temp_c10 < -80) rock = glim::IceAndGlaciers;
        else if (e.island[i] || !continental[i]) rock = glim::BasicVolcanics;
        else if (b && (b->kind == BoundaryKind::Subduction || b->kind == BoundaryKind::OceanicConvergent) && d < 300)
            rock = pick < 45 ? glim::IntermediateVolcanics : pick < 65 ? glim::AcidVolcanics : pick < 80 ? glim::Pyroclastics : glim::IntermediatePlutonics;
        else if (b && b->kind == BoundaryKind::ContinentalRift && d < 120) rock = pick < 60 ? glim::BasicVolcanics : glim::UnconsolidatedSediments;
        else if (v > 2200) rock = pick < 55 ? glim::Metamorphics : pick < 85 ? glim::AcidPlutonics : glim::CarbonateSediments;
        else if (v < 150) rock = pick < 70 ? glim::UnconsolidatedSediments : glim::SiliciclasticSediments;
        else if (temp_c10 > 220 && pick < 8) rock = glim::Evaporites;
        else rock = pick < 25 ? glim::SiliciclasticSediments : pick < 45 ? glim::MixedSediments : pick < 60 ? glim::CarbonateSediments
                    : pick < 80 ? glim::Metamorphics : glim::AcidPlutonics;
        e.rock[i] = rock;
    }

    // the tables
    e.plates.push_back({});
    for (usize p = 0; p < plates; ++p) e.plates.push_back({"P" + std::to_string(p + 1), made_name(s.child("plate").child(u64{p}))});
    const std::string name = planet_name(seed);
    e.notice = "A generated planet, " + name + ": its surface made from seed " + std::to_string(seed.value) + ".";
    e.sources.push_back({"generated", "The planet " + name + ", generated", "1", "", "", "the game's own (AGPL-3.0)", ""});
    return e;
}

} // namespace ucbid::gen
