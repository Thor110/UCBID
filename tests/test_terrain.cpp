// A random planet's surface, in the anchor's own format (roadmap 15).
#include "test.hpp"

#include "gen/geology.hpp"
#include "gen/people.hpp"
#include "gen/terrain.hpp"

#include <cstdlib>
#include <deque>

using namespace ucbid;
using namespace ucbid::gen;

namespace {
const planet::Grid& grid() {
    static const auto g = planet::make_h3_grid();
    return *g;
}
const planet::Earth& planet_of(u64 seed) {
    static std::deque<std::pair<u64, planet::Earth>> made; // references stay good as it grows
    for (const auto& [s, e] : made)
        if (s == seed) return e;
    made.emplace_back(seed, generate_earth(grid(), Seed{seed}, random_params(Seed{seed}), 3));
    return made.back().second;
}
} // namespace

TEST("terrain", "the same seed makes the same planet, in the anchor's format, and it loads as the Earth does") {
    const planet::Earth& e = planet_of(7);
    const planet::Earth again = generate_earth(grid(), Seed{7}, random_params(Seed{7}), 3);
    CHECK_EQ(e.digest(), again.digest());
    CHECK(e.digest() != planet_of(8).digest());
    CHECK_EQ(e.size(), static_cast<usize>(grid().cell_count(3)));
    const std::vector<u8> bytes = planet::encode_earth(e);
    const planet::EarthLoad back = planet::decode_earth(bytes, grid());
    CHECK(back.earth.has_value());
    if (back.earth) CHECK_EQ(back.earth->digest(), e.digest());
}

TEST("terrain", "the sea covers the planet's share; the sea floor deepens away from the ridges; mountains where plates meet") {
    for (u64 seed : {7ull, 8ull, 9ull}) {
        const PlanetParams p = random_params(Seed{seed});
        const planet::Earth& e = planet_of(seed);
        usize land = 0;
        for (u8 l : e.land) land += l;
        const i64 wet_permille = 1000 - static_cast<i64>(land * 1000 / e.size());
        CHECK(std::abs(wet_permille - p.water_permille) <= 30); // lakes filled in count as land
        // the sea floor: young near the ridges, old and deep far from them
        i64 near_sum = 0, near_n = 0, far_sum = 0, far_n = 0;
        for (usize i = 0; i < e.size(); ++i) {
            if (e.land[i] || e.ridge[i] == 0) continue;
            if (e.ridge_km[i] < 300) near_sum += e.elevation[i], ++near_n;
            if (e.ridge_km[i] > 1500 && e.ridge_km[i] < 65535) far_sum += e.elevation[i], ++far_n;
        }
        CHECK(near_n > 0 && far_n > 0);
        if (near_n > 0 && far_n > 0) CHECK(far_sum / far_n < near_sum / near_n - 500);
        // the highest ground is near a boundary where plates close
        usize top = 0;
        for (usize i = 0; i < e.size(); ++i)
            if (e.elevation[i] > e.elevation[top]) top = i;
        CHECK(e.elevation[top] > 2000);
        CHECK(e.edge_km[top] < 600);
        // every kind of boundary a planet with continents has
        std::array<int, static_cast<usize>(planet::BoundaryKind::Count)> kinds{};
        for (const auto& b : e.boundaries) ++kinds[static_cast<usize>(b.kind)];
        CHECK(kinds[static_cast<usize>(planet::BoundaryKind::SpreadingRidge)] > 0);
        CHECK(kinds[static_cast<usize>(planet::BoundaryKind::Subduction)] > 0);
    }
}

TEST("terrain", "countries and regions over the land, named in their traditions; land stations to begin from") {
    for (u64 seed : {7ull, 8ull, 9ull}) {
        const planet::Earth& e = planet_of(seed);
        CHECK(e.countries.size() > 10);
        CHECK(e.regions.size() > e.countries.size());
        usize named = 0, land = 0;
        for (usize i = 0; i < e.size(); ++i) {
            if (!e.land[i]) {
                CHECK_EQ(e.country[i], u16{0});
                continue;
            }
            ++land;
            named += e.country[i] != 0;
            if (e.region[i] != 0) CHECK_EQ(e.regions[e.region[i]].country, e.country[i]);
        }
        CHECK(named * 100 >= land * 97);
        for (usize k = 1; k < e.countries.size(); ++k) {
            CHECK(e.countries[k].code[0] == '#');
            CHECK(!e.countries[k].name.empty());
        }
        planet::EarthMap map(grid(), planet::Earth(e));
        const auto stations = land_stations(map);
        CHECK(stations.size() >= 3);
        // the geology reads it as it reads the Earth
        const Geology geo(map, Seed{seed});
        for (const LandStation& st : stations) {
            const Column col = geo.column(st.index);
            CHECK(col.layers.size() >= 2);
            CHECK(col.buildable_m > 0);
        }
    }
    // a generated country's tradition is read back from its code
    CHECK(tradition_of(generated_country_code(static_cast<u8>(Tradition::Japanese), 4)) == Tradition::Japanese);
    CHECK(tradition_of("FIN") == Tradition::Finnic);
}
