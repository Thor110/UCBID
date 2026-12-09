#include "olap/grid.hpp"

#include "core/fixed.hpp"

#include <algorithm>
#include <cstdio>
#include <vector>

namespace ucbid::olap {

namespace {

i64 cube_dot(const std::array<i8, 3>& a, const std::array<i8, 3>& b) {
    return i64{a[0]} * b[0] + i64{a[1]} * b[1] + i64{a[2]} * b[2];
}

// A cube direction as a unit vector, Q60.
Q3 unit_of(const std::array<i8, 3>& c) { return q_normalise({c[0] * kQ60, c[1] * kQ60, c[2] * kQ60}); }

struct Built {
    std::array<Station, GridFacts::kStations> stations{};
    std::array<Ring, GridFacts::kRings> rings{};
    std::array<Arc, GridFacts::kArcs> arcs{};
};

const Built& built() {
    static const Built b = [] {
        Built g;
        usize n = 0;
        for (int axis = 0; axis < 3; ++axis)
            for (i8 s : {i8{1}, i8{-1}}) {
                Station st{StationKind::Quad, {0, 0, 0}, 0};
                st.cube[static_cast<usize>(axis)] = s;
                g.stations[n++] = st;
            }
        for (auto [i, j] : {std::pair{0, 1}, std::pair{0, 2}, std::pair{1, 2}})
            for (i8 a : {i8{1}, i8{-1}})
                for (i8 c : {i8{1}, i8{-1}}) {
                    Station st{StationKind::Dual, {0, 0, 0}, 0};
                    st.cube[static_cast<usize>(i)] = a;
                    st.cube[static_cast<usize>(j)] = c;
                    g.stations[n++] = st;
                }
        for (i8 a : {i8{1}, i8{-1}})
            for (i8 b2 : {i8{1}, i8{-1}})
                for (i8 c : {i8{1}, i8{-1}}) g.stations[n++] = {StationKind::Tri, {a, b2, c}, 0};
        // the nine planes: the three through the axes, and the six through opposite edges
        const std::array<std::array<i8, 3>, GridFacts::kRings> normals{{
            {1, 0, 0}, {0, 1, 0}, {0, 0, 1}, {1, 1, 0}, {1, -1, 0}, {1, 0, 1}, {1, 0, -1}, {0, 1, 1}, {0, 1, -1}}};
        usize a = 0;
        for (usize r = 0; r < normals.size(); ++r) {
            Ring ring{normals[r], {}};
            // its stations, in order of their angle round the normal from the first of them
            std::vector<usize> on;
            for (usize s = 0; s < g.stations.size(); ++s)
                if (cube_dot(normals[r], g.stations[s].cube) == 0) {
                    on.push_back(s);
                    g.stations[s].rings = static_cast<u16>(g.stations[s].rings | (1u << r));
                }
            const Q3 nrm = unit_of(normals[r]);
            const Q3 u = unit_of(g.stations[on[0]].cube);
            const Q3 v = q_cross(nrm, u);
            auto angle = [&](usize s) {
                const Q3 p = unit_of(g.stations[s].cube);
                i64 t = atan2_nd(q_dot(p, v), q_dot(p, u));
                return t < 0 ? t + kFullTurnNd : t;
            };
            std::sort(on.begin(), on.end(), [&](usize x, usize y) { return angle(x) < angle(y); });
            for (usize k = 0; k < on.size() && k < ring.stations.size(); ++k) ring.stations[k] = static_cast<u8>(on[k]);
            g.rings[r] = ring;
            for (usize k = 0; k < ring.stations.size(); ++k) {
                const u8 from = ring.stations[k], to = ring.stations[(k + 1) % ring.stations.size()];
                g.arcs[a++] = {static_cast<u8>(r), from, to,
                               angle_between_nd(unit_of(g.stations[from].cube), unit_of(g.stations[to].cube))};
            }
        }
        return g;
    }();
    return b;
}

} // namespace

const char* station_kind_name(StationKind k) {
    switch (k) {
    case StationKind::Quad: return "quad";
    case StationKind::Dual: return "dual";
    case StationKind::Tri: return "tri";
    }
    return "?";
}

int Station::ring_count() const {
    int n = 0;
    for (u16 r = rings; r; r = static_cast<u16>(r & (r - 1))) ++n;
    return n;
}

std::span<const Station> stations() { return built().stations; }
std::span<const Ring> rings() { return built().rings; }
std::span<const Arc> arcs() { return built().arcs; }

usize arc_between(u8 a, u8 b) {
    const auto all = arcs();
    for (usize i = 0; i < all.size(); ++i)
        if ((all[i].from == a && all[i].to == b) || (all[i].from == b && all[i].to == a)) return i;
    return all.size();
}

bool grid_facts_consistent() {
    using G = GridFacts;
    const int count = G::kQuadStations + G::kDualStations + G::kTriStations;
    const int pairs = G::kRings * (G::kRings - 1) / 2;
    const int crossings = G::kQuadStations * crossings_at(4) + G::kDualStations * crossings_at(2) +
                          G::kTriStations * crossings_at(3);
    if (count != G::kStations || crossings != pairs * 2) return false;
    // and the grid built: every station on its number of rings, every ring through eight
    int seen = 0;
    for (const Station& s : stations()) {
        const int want = s.kind == StationKind::Quad ? 4 : s.kind == StationKind::Dual ? 2 : 3;
        if (s.ring_count() != want) return false;
        seen += crossings_at(s.ring_count());
    }
    return seen == pairs * 2 && static_cast<int>(arcs().size()) == G::kArcs;
}

Layout::Layout(Orientation o) : orientation_(o) {
    // Rz(lng) . Ry(90° - lat) . Rz(roll): the roll first, then the tilt, then the turn
    rotation_ = Rotation::about_z(o.roll_nd)
                    .then(Rotation::about_y(90 * kNanodegreesPerDegree - o.lat_nd))
                    .then(Rotation::about_z(o.lng_nd));
    for (usize s = 0; s < dirs_.size(); ++s) {
        dirs_[s] = rotation_.apply(unit_of(stations()[s].cube));
        places_[s] = lat_lng_of(dirs_[s]);
    }
}

usize Layout::nearest_station(i64 lat_udeg, i64 lng_udeg, i64* off_nd) const {
    const Q3 p = unit_at({lat_udeg * 1000, lng_udeg * 1000});
    usize best = 0;
    i64 best_dot = INT64_MIN;
    for (usize s = 0; s < dirs_.size(); ++s)
        if (const i64 d = q_dot(p, dirs_[s]); d > best_dot) best_dot = d, best = s;
    if (off_nd) *off_nd = angle_between_nd(p, dirs_[best]);
    return best;
}

Q3 Layout::along(const Arc& arc, i64 along_nd) const {
    const Q3 a = dirs_[arc.from], b = dirs_[arc.to];
    // the unit tangent at a, towards b
    const Q3 t = q_normalise(b - q_scale(a, q_dot(a, b)));
    const SinCos sc = sin_cos(along_nd);
    return q_scale(a, sc.cos) + q_scale(t, sc.sin);
}

std::string place_text(LatLngNd ll, int decimals) {
    auto part = [&](i64 nd, char pos, char neg) {
        const i64 m = nd < 0 ? -nd : nd;
        i64 unit = 1;
        for (int i = decimals; i < 9; ++i) unit *= 10;
        const i64 r = (m + unit / 2) / unit; // in 10^-decimals of a degree
        i64 scale = 1;
        for (int i = 0; i < decimals; ++i) scale *= 10;
        char buf[48];
        std::snprintf(buf, sizeof buf, "%lld.%0*lld° %c", static_cast<long long>(r / scale), decimals,
                      static_cast<long long>(r % scale), nd < 0 ? neg : pos);
        return std::string(buf);
    };
    return part(ll.lat, 'N', 'S') + ", " + part(ll.lng, 'E', 'W');
}

i64 arc_length_m(i64 angle_nd) {
    // the angle in radians, times the radius
    return mul_div(radians_q60(angle_nd), kEarthRadiusM, kQ60);
}

} // namespace ucbid::olap
