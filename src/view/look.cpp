#include "view/look.hpp"

#include "core/hash.hpp"

#include <algorithm>
#include <cmath>

namespace ucbid::view {

namespace {

double lattice(u64 seed, i64 x, i64 y, i64 z) {
    u64 h = mix64(seed ^ mix64(static_cast<u64>(x) * 0x9E3779B97F4A7C15ull ^
                               mix64(static_cast<u64>(y) * 0xC2B2AE3D27D4EB4Full ^ static_cast<u64>(z))));
    return static_cast<double>(h >> 11) * (2.0 / 9007199254740992.0) - 1.0;
}

double fade(double t) { return t * t * t * (t * (t * 6 - 15) + 10); }

Rgb mix(Rgb a, Rgb b, double t) {
    const float f = static_cast<float>(clampd(t, 0, 1));
    return {a.r + (b.r - a.r) * f, a.g + (b.g - a.g) * f, a.b + (b.b - a.b) * f};
}

} // namespace

double StandInPlanet::noise(V3 p, u64 salt) const {
    const double fx = std::floor(p.x), fy = std::floor(p.y), fz = std::floor(p.z);
    const i64 x0 = static_cast<i64>(fx), y0 = static_cast<i64>(fy), z0 = static_cast<i64>(fz);
    const double tx = fade(p.x - fx), ty = fade(p.y - fy), tz = fade(p.z - fz);
    const u64 s = mix64(seed_ ^ salt);
    double c[2][2][2];
    for (int i = 0; i < 2; ++i)
        for (int j = 0; j < 2; ++j)
            for (int k = 0; k < 2; ++k) c[i][j][k] = lattice(s, x0 + i, y0 + j, z0 + k);
    auto lerp = [](double a, double b, double t) { return a + (b - a) * t; };
    const double x00 = lerp(c[0][0][0], c[1][0][0], tx), x10 = lerp(c[0][1][0], c[1][1][0], tx);
    const double x01 = lerp(c[0][0][1], c[1][0][1], tx), x11 = lerp(c[0][1][1], c[1][1][1], tx);
    return lerp(lerp(x00, x10, ty), lerp(x01, x11, ty), tz);
}

double StandInPlanet::height_m(V3 u) const {
    // continents from the broad octaves, ranges and coasts from the fine ones
    double sum = 0, amp = 1, freq = 1.6, norm = 0;
    for (int o = 0; o < 12; ++o) { // (the finest about 10 km across, for close up)
        sum += noise(u * freq, static_cast<u64>(o) + 1) * amp;
        norm += amp;
        amp *= 0.52;
        freq *= 2.03;
    }
    double h = sum / norm; // about -1 to 1
    h += 0.08;             // a little under a third land
    // ridged mountains on land
    const double ridge = 1 - std::fabs(noise(u * 5.3, 99));
    if (h > 0) h += ridge * ridge * ridge * 0.22 * smoothstep(0.0, 0.15, h);
    return h > 0 ? h * 6500 : h * 11000;
}

Rgb StandInPlanet::colour(V3 u, int) const {
    const double h = height_m(u);
    const double lat = std::fabs(lat_of(u));
    const double polar = smoothstep(1.10, 1.30, lat + noise(u * 9, 7) * 0.05);
    if (h <= 0) {
        const Rgb shallow{0.10f, 0.32f, 0.45f}, deep{0.02f, 0.07f, 0.20f};
        const Rgb water = mix(shallow, deep, smoothstep(0, 4500, -h));
        return mix(water, Rgb{0.80f, 0.86f, 0.92f}, smoothstep(1.25, 1.40, lat)); // sea ice
    }
    // land: forest and grassland, given back to nature (§18.4), drier in the subtropics, rock and snow high
    const double dry = smoothstep(0.25, 0.45, lat) * (1 - smoothstep(0.55, 0.75, lat));
    const Rgb green{0.13f, 0.34f, 0.12f}, grass{0.36f, 0.44f, 0.20f}, desert{0.66f, 0.56f, 0.38f};
    Rgb ground = mix(green, grass, noise(u * 11, 3) * 0.5 + 0.5);
    ground = mix(ground, desert, dry * smoothstep(-0.2, 0.4, noise(u * 4, 5)));
    ground = mix(ground, Rgb{0.42f, 0.38f, 0.34f}, smoothstep(2200, 3800, h)); // rock
    ground = mix(ground, Rgb{0.93f, 0.94f, 0.96f}, smoothstep(4300, 5600, h) * (0.4 + 0.6 * smoothstep(0.3, 0.9, lat))); // snow, more of it towards the poles
    return mix(ground, Rgb{0.92f, 0.94f, 0.97f}, polar);                       // ice caps
}

void PlanetLook::paint(planet::CellId, int resolution, V3 centre, const std::vector<V3>& corners, Rgb& centre_colour,
                       std::vector<Rgb>& corner_colours) const {
    centre_colour = colour(centre, resolution);
    corner_colours.clear();
    for (const V3& c : corners) corner_colours.push_back(colour(c, resolution));
}

EarthLook::EarthLook(const planet::EarthMap& earth) : earth_(earth) {
    const planet::Earth& e = earth.data();
    const planet::Grid& grid = earth.grid();
    ice_country_.assign(e.countries.size(), 0);
    for (usize c = 0; c < e.countries.size(); ++c) ice_country_[c] = e.countries[c].code == "ATA" ? u8{1} : u8{0};

    // The averages for every coarser cell. The anchor's cells come in canonical order, in which every
    // coarser cell's descendants are next to each other: so each resolution's averages are made in
    // one pass, in runs, and come out sorted by cell.
    struct Sum {
        double elevation = 0, highest = 0, land = 0, ice = 0, n = 0;
    };
    const int top = e.resolution;
    coarse_.assign(static_cast<usize>(top), {});
    for (int r = 0; r < top; ++r) coarse_[static_cast<usize>(r)].reserve(static_cast<usize>(grid.cell_count(r)));
    std::vector<planet::CellId> open(static_cast<usize>(top), planet::kNoCell);
    std::vector<Sum> sums(static_cast<usize>(top));
    auto close = [&](int r) {
        const Sum& s = sums[static_cast<usize>(r)];
        if (open[static_cast<usize>(r)] != planet::kNoCell && s.n > 0)
            coarse_[static_cast<usize>(r)].push_back(
                {open[static_cast<usize>(r)],
                 {static_cast<float>(s.elevation / s.n), static_cast<float>(s.highest / s.n),
                  static_cast<float>(s.land / s.n), s.ice * 2 > s.n}});
        sums[static_cast<usize>(r)] = {};
    };
    for (u32 i = 0; i < earth.size(); ++i) {
        const planet::CellId cell = earth.cell(i);
        // Usually the cell shares its parent with the cell before, and so every coarser ancestor too.
        // Otherwise: the coarsest ancestor that changed, and every finer one, end their runs here.
        if (top > 0 && grid.parent(cell, top - 1) != open[static_cast<usize>(top - 1)]) {
            int from = 0;
            while (from < top - 1 && grid.parent(cell, from) == open[static_cast<usize>(from)]) ++from;
            for (int q = top - 1; q >= from; --q) {
                close(q);
                open[static_cast<usize>(q)] = grid.parent(cell, q);
            }
        }
        for (int r = 0; r < top; ++r) {
            Sum& s = sums[static_cast<usize>(r)];
            s.elevation += e.elevation[i];
            s.highest += e.highest[i];
            s.land += e.land[i];
            s.ice += ice_country_[e.country[i]];
            s.n += 1;
        }
    }
    for (int r = top - 1; r >= 0; --r) close(r);
    for (auto& level : coarse_)
        if (!std::is_sorted(level.begin(), level.end(), [](const auto& a, const auto& b) { return a.first < b.first; }))
            std::sort(level.begin(), level.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
}

EarthLook::Ground EarthLook::ground(planet::CellId cell) const {
    const planet::Grid& grid = earth_.grid();
    if (!grid.valid(cell)) return {};
    const int r = grid.resolution(cell);
    if (r < earth_.data().resolution) {
        const auto& level = coarse_[static_cast<usize>(r)];
        const auto it = std::lower_bound(level.begin(), level.end(), cell,
                                         [](const auto& a, planet::CellId c) { return a.first < c; });
        return it == level.end() || it->first != cell ? Ground{} : it->second;
    }
    const auto i = earth_.index_of(cell);
    if (!i) return {};
    const planet::Earth& e = earth_.data();
    return {static_cast<float>(e.elevation[*i]), static_cast<float>(e.highest[*i]), static_cast<float>(e.land[*i]),
            ice_country_[e.country[*i]] != 0};
}

double EarthLook::height_m(V3 u) const {
    const planet::CellId c = earth_.grid().cell_at({lat_of(u), lng_of(u)}, earth_.data().resolution);
    return ground(c).elevation;
}

namespace {

Rgb earth_colour(double elevation, double highest, double land, double ice, double lat_deg) {
    // the sea: turquoise over the shelves, darkening to the deep ocean's blue
    const double depth = std::max(0.0, -elevation);
    Rgb water = mix(Rgb{0.16f, 0.42f, 0.52f}, Rgb{0.06f, 0.20f, 0.38f}, smoothstep(0, 400, depth));
    water = mix(water, Rgb{0.02f, 0.07f, 0.20f}, smoothstep(1500, 6000, depth));
    // the land: a physical map's colours by height, rock above, snow by the snow line's height,
    // which falls towards the poles
    const double h = std::max(0.0, elevation);
    Rgb ground = mix(Rgb{0.16f, 0.36f, 0.14f}, Rgb{0.40f, 0.46f, 0.22f}, smoothstep(0, 600, h));
    ground = mix(ground, Rgb{0.56f, 0.48f, 0.32f}, smoothstep(500, 1600, h));
    ground = mix(ground, Rgb{0.46f, 0.40f, 0.35f}, smoothstep(1800, 3600, h));
    const double snowline = 5200 * (1 - smoothstep(28, 75, std::fabs(lat_deg)));
    const double snow = std::max(smoothstep(snowline, snowline + 900, h),
                                 0.45 * smoothstep(snowline, snowline + 1800, highest));
    ground = mix(ground, Rgb{0.93f, 0.94f, 0.96f}, std::max(snow, ice));
    return mix(water, ground, smoothstep(0.25, 0.75, land));
}

} // namespace

void EarthLook::paint(planet::CellId id, int resolution, V3 centre, const std::vector<V3>& corners, Rgb& centre_colour,
                      std::vector<Rgb>& corner_colours) const {
    // The ground round the cell: its own (or, finer than the anchor, its anchor cell's) and its
    // neighbours', each weighted at a point by how near its centre is. At a corner the three cells
    // that meet there weigh the same, so the colours run smoothly from cell to cell.
    const planet::Grid& grid = earth_.grid();
    const int top = earth_.data().resolution;
    const int r = std::min(resolution, top);
    const planet::CellId at = resolution <= top ? id : grid.parent(id, top);
    struct Near {
        V3 centre;
        Ground g;
    };
    Near near[7];
    int n = 0;
    auto add = [&](planet::CellId c) {
        const planet::LatLng ll = grid.centre_latlng(c);
        near[n++] = {unit_from(ll.lat, ll.lng), ground(c)};
    };
    add(at);
    for (planet::CellId c : grid.neighbours(at))
        if (n < 7) add(c);
    const double spacing = std::sqrt(3.0) * grid.typical_edge_km(r) / planet::kEarthRadiusKm; // centre to centre
    auto sample = [&](V3 p) {
        double w_sum = 0, elevation = 0, highest = 0, land = 0, ice = 0;
        for (int k = 0; k < n; ++k) {
            const double d = length(near[k].centre - p) / spacing;
            const double w = std::pow(std::max(0.0, 1.0 - d / 1.25), 2.0) + (k == 0 ? 1e-3 : 0.0);
            if (w <= 0) continue;
            const Ground& g = near[k].g;
            w_sum += w;
            elevation += w * g.elevation;
            highest += w * g.highest;
            land += w * g.land;
            ice += w * (g.ice ? 1.0 : 0.0);
        }
        return earth_colour(elevation / w_sum, highest / w_sum, land / w_sum, ice / w_sum, lat_of(p) * 180 / kPi);
    };
    centre_colour = sample(centre);
    corner_colours.clear();
    for (const V3& c : corners) corner_colours.push_back(sample(c));
}

Rgb EarthLook::colour(V3 u, int resolution) const {
    const planet::Grid& grid = earth_.grid();
    const int r = std::min(resolution, earth_.data().resolution);
    const planet::CellId at = grid.cell_at({lat_of(u), lng_of(u)}, r);
    if (at == planet::kNoCell) return {};
    Rgb c;
    std::vector<Rgb> none;
    paint(at, r, u, {}, c, none);
    return c;
}

namespace {

Rgb ramp(const std::vector<std::pair<double, Rgb>>& stops, double v) {
    if (v <= stops.front().first) return stops.front().second;
    for (usize i = 1; i < stops.size(); ++i)
        if (v <= stops[i].first)
            return mix(stops[i - 1].second, stops[i].second,
                       (v - stops[i - 1].first) / (stops[i].first - stops[i - 1].first));
    return stops.back().second;
}

Rgb rgb8(u8 r, u8 g, u8 b) { return {r / 255.0f, g / 255.0f, b / 255.0f}; }

} // namespace

Rgb heat_colour(double q) {
    static const std::vector<std::pair<double, Rgb>> stops = {
        {30, rgb8(28, 40, 120)},  {45, rgb8(30, 110, 170)}, {60, rgb8(60, 170, 140)}, {75, rgb8(200, 210, 80)},
        {95, rgb8(240, 150, 50)}, {130, rgb8(220, 60, 40)}, {200, rgb8(160, 20, 30)}, {300, rgb8(255, 230, 220)}};
    return ramp(stops, q);
}

Rgb age_colour(double myr) {
    static const std::vector<std::pair<double, Rgb>> stops = {
        {0, rgb8(220, 40, 40)},    {10, rgb8(240, 120, 40)}, {30, rgb8(240, 200, 60)}, {60, rgb8(110, 190, 90)},
        {100, rgb8(50, 150, 190)}, {140, rgb8(60, 80, 180)}, {180, rgb8(110, 60, 150)}};
    return ramp(stops, myr);
}

Rgb provenance_colour(gen::Provenance p) {
    switch (p) {
    case gen::Provenance::Measured: return rgb8(70, 190, 120);
    case gen::Provenance::Inferred: return rgb8(232, 168, 72);
    default: return rgb8(150, 116, 200);
    }
}

Rgb rock_colour(gen::Rock rock) {
    const gen::RockInfo& r = gen::rock_info(rock);
    return rgb8(r.r, r.g, r.b);
}

GeologyLook::GeologyLook(std::shared_ptr<const gen::Geology> geology, Mode mode)
    : geology_(std::move(geology)), mode_(mode) {}

double GeologyLook::height_m(V3 u) const {
    const planet::EarthMap& earth = geology_->earth();
    const auto i = earth.index_of(earth.grid().cell_at({lat_of(u), lng_of(u)}, earth.data().resolution));
    return i ? earth.data().elevation[*i] : 0.0;
}

Rgb GeologyLook::cell_colour(u32 i) const {
    const gen::Summary s = geology_->summary(i);
    const planet::Earth& e = geology_->earth().data();
    const bool sea = !e.land[i];
    Rgb c;
    switch (mode_) {
    case Mode::Geology:
        if (s.ice) c = rock_colour(gen::Rock::Ice);
        else if (sea && s.crust == gen::Crust::Oceanic) c = age_colour(s.age_myr10 / 10.0);
        else c = rock_colour(s.surface);
        break;
    case Mode::Heat: c = heat_colour(s.heat_flow); break;
    case Mode::Provenance: c = provenance_colour(s.surface_provenance); break;
    }
    if (sea && !(mode_ == Mode::Geology && s.crust == gen::Crust::Oceanic)) c = mix(c, Rgb{0.05f, 0.12f, 0.25f}, 0.35); // under the sea
    return c;
}

void GeologyLook::paint(planet::CellId id, int resolution, V3 centre, const std::vector<V3>& corners, Rgb& centre_colour,
                        std::vector<Rgb>& corner_colours) const {
    // As the surface's look does it: the cell and its neighbours, each weighted by nearness, so the
    // colours run from cell to cell (and categories meet in a narrow blend at their edges).
    const planet::EarthMap& earth = geology_->earth();
    const planet::Grid& grid = earth.grid();
    const int top = earth.data().resolution;
    const int r = std::min(resolution, top);
    const planet::CellId at = resolution <= top ? id : grid.parent(id, top);
    struct Near {
        V3 centre;
        Rgb colour;
    };
    Near near[7];
    int n = 0;
    auto add = [&](planet::CellId c) {
        const auto i = earth.index_of(c);
        if (!i) return;
        const planet::LatLng ll = grid.centre_latlng(c);
        near[n++] = {unit_from(ll.lat, ll.lng), cell_colour(*i)};
    };
    add(at);
    for (planet::CellId c : grid.neighbours(at))
        if (n < 7) add(c);
    const double spacing = std::sqrt(3.0) * grid.typical_edge_km(r) / planet::kEarthRadiusKm;
    auto sample = [&](V3 p) {
        double w_sum = 0, cr = 0, cg = 0, cb = 0;
        for (int k = 0; k < n; ++k) {
            const double d = length(near[k].centre - p) / spacing;
            const double w = std::pow(std::max(0.0, 1.0 - d / 1.1), 3.0) + (k == 0 ? 1e-3 : 0.0);
            if (w <= 0) continue;
            w_sum += w;
            cr += w * near[k].colour.r;
            cg += w * near[k].colour.g;
            cb += w * near[k].colour.b;
        }
        if (w_sum <= 0) return Rgb{};
        return Rgb{static_cast<float>(cr / w_sum), static_cast<float>(cg / w_sum), static_cast<float>(cb / w_sum)};
    };
    centre_colour = sample(centre);
    corner_colours.clear();
    for (const V3& c : corners) corner_colours.push_back(sample(c));
}

Rgb GeologyLook::colour(V3 u, int resolution) const {
    const planet::EarthMap& earth = geology_->earth();
    const int r = std::min(resolution, earth.data().resolution);
    const planet::CellId at = earth.grid().cell_at({lat_of(u), lng_of(u)}, r);
    if (at == planet::kNoCell) return {};
    Rgb c;
    std::vector<Rgb> none;
    paint(at, r, u, {}, c, none);
    return c;
}

} // namespace ucbid::view
