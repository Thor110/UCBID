// The OLAP grid and the rings (roadmap step 11): whole-number angles, the grid's shape, and its default
// orientation against DESIGN.md §6.1's table, to the thousandth of a degree.
#include "test.hpp"

#include "gen/star.hpp"

#include "civic/proposal.hpp"
#include "civic/sites.hpp"
#include "core/text.hpp"
#include "core/trig.hpp"
#include "olap/grid.hpp"
#include "record/replay.hpp"

#include <cstdlib>

using namespace ucbid;
using namespace ucbid::olap;

namespace {
constexpr i64 kDeg = kNanodegreesPerDegree;
bool near(i64 a, i64 b, i64 within) { return std::llabs(a - b) <= within; }

// The First Centre's pit at 500 m (scenario.cpp).
constexpr const char* kFirstPit =
    "radius=5000 depth=500 slope=45 pace=3000000000 tonnes=91272654587 volume=35368166172 loose=55771403952 "
    "useful=82519177435 placed=8753477152 strength=200 soil=30 buildable=7015 knowledge=0 "
    "uses=3737883078,61274340056,0,17506954301,8753477150,2 "
    "stages=17888636730,37415034711,56144838733,74090421202,91272654587,107708152930,123409562122,"
    "138397484893,152688531539,166295621435";

void run_years(record::Session& s, int years) {
    s.start_jump(kYear * years);
    while (!s.continue_jump(100, sim::JumpStopsOn::Nothing)) {}
}

// A world with the First Centre dug and its first tunnel in service: where the ring lines start.
record::Session with_tunnel(bool all_land = false) {
    record::Session s(Seed{4}, 8);
    if (all_land) {
        // a planet like the Earth with land at all 26 stations, so a ring has no sea stations to wait for
        civic::SiteTable t;
        for (u8 st = 0; st < GridFacts::kStations; ++st) {
            civic::SiteInfo site = civic::earth_sites().sites[civic::kDefaultSite];
            site.id = "station" + std::to_string(st);
            site.place = "Station " + std::to_string(st);
            t.sites.push_back(site);
            t.stations.push_back(st);
        }
        std::swap(t.stations[civic::kDefaultSite], t.stations[civic::site_station(civic::kDefaultSite)]);
        CHECK(s.set_planet(gen::earth_params(), "Allland", Seed{4}, t));
    }
    s.choose_site(civic::kDefaultSite);
    civic::PitDraft d;
    civic::PitFacts f;
    CHECK(civic::pit_from_text(kFirstPit, d, f));
    s.propose_work(civic::Work::Survey);
    s.propose_work(civic::Work::SeaLoop);
    CHECK(s.propose(d, f) != 0);
    for (int year = 0; year < 100 && s.world().works_count(civic::Work::Tunnel) == 0; ++year) {
        if (!s.world().open_proposal(civic::Work::Tunnel) && s.world().can_propose(civic::Work::Tunnel))
            s.propose_work(civic::Work::Tunnel);
        run_years(s, 1);
    }
    CHECK(s.world().works_count(civic::Work::Tunnel) == 1);
    return s;
}

// A line under land all the way (the figures the AI would give; the world takes them as given).
civic::LineFacts land_line(usize arc, u8 from) {
    const Arc& a = arcs()[arc];
    civic::LineFacts f;
    f.arc = static_cast<u8>(arc);
    f.from = from;
    f.to = from == a.from ? a.to : a.from;
    f.length_m = f.land_m = arc_length_m(a.angle_nd);
    f.deepest_m = -100;
    f.highest_m = 300;
    f.grade_pm = 20;
    f.stops = static_cast<i32>(f.length_m / civic::kLineStopEveryM);
    return f;
}
} // namespace

TEST("rings", "whole-number angles: sines, arc tangents, square roots") {
    CHECK(near(sin_cos(30 * kDeg).sin, kQ60 / 2, 8));
    CHECK(near(sin_cos(60 * kDeg).cos, kQ60 / 2, 8));
    CHECK(near(sin_cos(90 * kDeg).sin, kQ60, 8));
    CHECK(near(sin_cos(180 * kDeg).cos, -kQ60, 8));
    CHECK(near(sin_cos(-90 * kDeg).sin, -kQ60, 8));
    CHECK(near(sin_cos(405 * kDeg).sin, sin_cos(45 * kDeg).sin, 8));
    CHECK(near(sin_cos(45 * kDeg).sin, 815238614083298888, 8)); // 1 / sqrt(2)
    CHECK(near(atan2_nd(1, 1), 45 * kDeg, 1));
    CHECK(near(atan2_nd(1, -1), 135 * kDeg, 1));
    CHECK(near(atan2_nd(-1, -1), -135 * kDeg, 1));
    CHECK(near(atan2_nd(0, -5), 180 * kDeg, 1));
    CHECK(near(atan2_nd(-7, 0), -90 * kDeg, 1));
    CHECK(near(atan2_nd(kQ60 / 2, 998459311558907194), 30 * kDeg, 1)); // (1/2, sqrt(3)/2)
    CHECK(near(q_sqrt(2 * kQ60), 1630477228166597777, 1));
    CHECK_EQ(q_sqrt(4 * kQ60), 2 * kQ60);
    CHECK(near(q_div(kQ60, 3 * kQ60), kQ60 / 3, 1));
    // there and back, all over the sphere
    for (i64 lat = -89; lat <= 89; lat += 7)
        for (i64 lng = -179; lng <= 180; lng += 13) {
            const LatLngNd ll{lat * kDeg + 123456, lng * kDeg - 654321};
            const LatLngNd back = lat_lng_of(unit_at(ll));
            CHECK(near(back.lat, ll.lat, 2));
            CHECK(near(back.lng, ll.lng, 2));
        }
    CHECK(near(angle_between_nd(unit_at({0, 0}), unit_at({0, 90 * kDeg})), 90 * kDeg, 1));
    CHECK(near(angle_between_nd(unit_at({45 * kDeg, 10 * kDeg}), unit_at({45 * kDeg, 10 * kDeg})), 0, 1));
}

TEST("rings", "the grid: 26 stations on 9 rings, each on four, two or three, 72 arcs") {
    CHECK(grid_facts_consistent());
    CHECK_EQ(stations().size(), usize{26});
    CHECK_EQ(rings().size(), usize{9});
    CHECK_EQ(arcs().size(), usize{72});
    int quads = 0, duals = 0, tris = 0;
    for (const Station& s : stations()) {
        quads += s.kind == StationKind::Quad;
        duals += s.kind == StationKind::Dual;
        tris += s.kind == StationKind::Tri;
        CHECK_EQ(s.ring_count(), s.kind == StationKind::Quad ? 4 : s.kind == StationKind::Dual ? 2 : 3);
    }
    CHECK_EQ(quads, 6);
    CHECK_EQ(duals, 12);
    CHECK_EQ(tris, 8);
    // every ring goes round once through its eight, and its arcs are 45°, or 35.26° and 54.74°
    for (usize r = 0; r < rings().size(); ++r) {
        i64 round = 0;
        for (usize k = 0; k < 8; ++k) {
            const Arc& a = arcs()[r * 8 + k];
            CHECK_EQ(static_cast<usize>(a.ring), r);
            CHECK((stations()[a.from].rings >> r) & 1u);
            CHECK(near(a.angle_nd, 45 * kDeg, 2) || near(a.angle_nd, 35'264'389'683, 2) ||
                  near(a.angle_nd, 54'735'610'317, 2));
            CHECK_EQ(a.to, arcs()[r * 8 + (k + 1) % 8].from);
            round += a.angle_nd;
            CHECK_EQ(arc_between(a.to, a.from), r * 8 + k);
        }
        CHECK(near(round, 360 * kDeg, 16));
    }
    CHECK_EQ(arc_between(4, 5), arcs().size()); // the poles of the cube are not next to each other
    // 40,030 km round
    CHECK(near(arc_length_m(360 * kDeg), 40'030'174, 1));
}

TEST("rings", "the default orientation reproduces DESIGN.md §6.1's land stations") {
    struct Row {
        double lat, lng;
        StationKind kind;
    };
    const Row table[] = {
        {60.876, 26.416, StationKind::Quad},   {20.203, -104.922, StationKind::Quad}, {59.339, 126.707, StationKind::Dual},
        {22.037, -6.355, StationKind::Dual},   {21.932, 58.904, StationKind::Dual},   {59.531, -74.285, StationKind::Dual},
        {-0.098, 116.241, StationKind::Dual},  {-29.124, 26.187, StationKind::Dual},  {0.098, -63.759, StationKind::Dual},
        {-30.381, 135.251, StationKind::Tri},  {30.196, 97.269, StationKind::Tri},    {64.388, -153.962, StationKind::Tri},
        {6.140, 26.252, StationKind::Tri},
    };
    const Layout grid;
    // the first quad-station is where the orientation turns it
    CHECK(near(grid.station_at(kFirstQuad).lat, kDefaultOrientation.lat_nd, 4));
    CHECK(near(grid.station_at(kFirstQuad).lng, kDefaultOrientation.lng_nd, 4));
    std::array<bool, 26> used{};
    for (const Row& row : table) {
        i64 off = 0;
        const usize s = grid.nearest_station(static_cast<i64>(row.lat * 1e6 + (row.lat < 0 ? -0.5 : 0.5)),
                                             static_cast<i64>(row.lng * 1e6 + (row.lng < 0 ? -0.5 : 0.5)), &off);
        CHECK(off < 1'000'000); // within a thousandth of a degree
        CHECK(stations()[s].kind == row.kind);
        CHECK(!used[s]);
        used[s] = true;
        // and to the table's three decimals, give or take the last (the orientation is itself given to
        // four: Kymenlaakso's station is at 26.41651° E, which the table has as 26.416)
        const LatLngNd at = grid.station_at(s);
        CHECK(near(at.lat, static_cast<i64>(row.lat * 1e9), 1'000'000));
        CHECK(near(at.lng, static_cast<i64>(row.lng * 1e9), 1'000'000));
    }
    // the First Centre's thirteen sites are the thirteen stations
    for (const civic::SiteInfo& site : civic::sites()) {
        i64 off = 0;
        const usize s = grid.nearest_station(site.lat_udeg, site.lng_udeg, &off);
        CHECK(off < 1'000'000);
        CHECK(used[s]);
    }
    CHECK_EQ(place_text(grid.station_at(grid.nearest_station(20'203'000, -104'922'000))), std::string("20.203° N, 104.922° W"));
    CHECK_EQ(place_text(grid.station_at(kFirstQuad), 4), std::string("20.2034° S, 75.0782° E"));
}

TEST("rings", "a ring line: from the First Centre's station, along an arc, by the committees, in the log") {
    record::Session s = with_tunnel();
    const sim::World& w = s.world();
    const u8 home = w.home_station();
    CHECK_EQ(home, civic::site_station(civic::kDefaultSite));
    CHECK_EQ(civic::station_name(home), std::string("Kymenlaakso, Finland"));
    CHECK_EQ(civic::station_name(0), std::string("the quad-station at sea, 60.9° S, 153.6° W"));
    CHECK(w.can_propose(civic::Work::RingLine));
    CHECK_EQ(s.propose_work(civic::Work::RingLine), u32{0}); // a line needs its figures
    // its arcs: the eight from the First Centre's quad-station
    usize first = arcs().size(), other = arcs().size();
    for (usize a = 0; a < arcs().size(); ++a)
        if (arcs()[a].from == home || arcs()[a].to == home) (first == arcs().size() ? first : other) = a;
    CHECK(first < arcs().size() && other < arcs().size());
    const civic::LineFacts f = land_line(first, home);
    // not from a station the network does not reach
    CHECK(!w.can_propose_line(static_cast<u8>(first), f.to));
    civic::LineFacts bad = f;
    bad.land_m -= 1;
    CHECK_EQ(s.propose_line(bad), u32{0});
    const u32 id = s.propose_line(f);
    CHECK(id != 0);
    CHECK_EQ(s.propose_line(f), u32{0}); // one at a time on an arc
    CHECK(s.propose_line(land_line(other, home)) != 0); // but several arcs at once
    CHECK(w.line_state()[first] == 1);
    const civic::Proposal& p = *w.proposal(id);
    CHECK(p.kind == civic::Work::RingLine);
    CHECK(p.line == f);
    CHECK_EQ(p.at.spoil_t, f.length_m * civic::kLineSpoilTPerM);
    CHECK_EQ(p.at.bill[civic::index(civic::Material::Steel)], f.length_m * 1200 / 1000);
    CHECK(near(p.at.build_time, civic::kLineFitOut + kYear * 25'000 / civic::kBoreMPerYear, 1));
    const i64 steel = w.legacy_drawn()[civic::index(civic::Material::Steel)];
    const i64 spoil = w.site().line_spoil_t;
    for (int year = 0; year < 12 && w.line_state()[first] != 2; ++year) run_years(s, 1);
    CHECK(w.line_state()[first] == 2);
    CHECK(w.proposal(id)->assessments.size() == 14); // seven committees, two teams each
    CHECK(w.legacy_drawn()[civic::index(civic::Material::Steel)] + w.site().yard[civic::index(civic::Material::Steel)] > steel);
    CHECK(w.site().line_spoil_t >= spoil + p.at.spoil_t);
    CHECK(w.station_reached(f.to));
    CHECK(w.ring_progress()[arcs()[first].ring] == 1);
    // from its far end the network goes on
    const Ring& ring = rings()[arcs()[first].ring];
    usize next = arcs().size();
    for (usize k = 0; k < 8; ++k) {
        const usize a = arcs()[first].ring * 8u + k;
        if (a != first && (arcs()[a].from == f.to || arcs()[a].to == f.to)) next = a;
    }
    (void)ring;
    CHECK(next < arcs().size());
    CHECK(w.can_propose_line(static_cast<u8>(next), f.to));
    CHECK(s.propose_line(land_line(next, f.to)) != 0);
    // the log carries the figures, and replays to the same world
    CHECK(s.save().to_text().find("kind=ring_line arc=" + std::to_string(first)) != std::string::npos);
    run_years(s, 2);
    std::string error;
    const auto again = record::Session::replay(s.save(), &error);
    CHECK(again.has_value());
    if (again) CHECK_EQ(hex_u64(again->world().state_hash()), hex_u64(w.state_hash()));
    // a damaged figure is refused
    std::string damaged = s.save().to_text();
    damaged.replace(damaged.find(" stops="), 7, " stopz=");
    record::DecisionLog log;
    CHECK(record::DecisionLog::parse(damaged, log));
    CHECK(!record::Session::replay(log, &error).has_value());
}

TEST("rings", "the first line round the planet: a ring's eight arcs in service, on a planet with land at every station") {
    // (on the Earth every ring crosses sea stations, which wait for the oceans to freeze or to go, §15.1)
    record::Session s = with_tunnel(true);
    const sim::World& w = s.world();
    const u8 home = w.home_station();
    // the first of the home station's rings, all the way round from it
    usize ring = 0;
    while (!((olap::stations()[home].rings >> ring) & 1u)) ++ring;
    usize k = 0;
    while (rings()[ring].stations[k] != home) ++k;
    u8 at = home;
    std::vector<sim::Event> kept;
    for (usize n = 0; n < 8; ++n) {
        const usize arc = ring * 8 + (k + n) % 8;
        CHECK_EQ(arcs()[arc].from, at);
        CHECK(s.propose_line(land_line(arc, at)) != 0);
        for (int year = 0; year < 12 && w.line_state()[arc] != 2; ++year) {
            run_years(s, 1);
            for (sim::Event& e : s.take_events()) kept.push_back(std::move(e));
        }
        CHECK(w.line_state()[arc] == 2);
        CHECK_EQ(w.site().round_at < 0, n < 7);
        at = arcs()[arc].to;
    }
    CHECK_EQ(at, home);
    CHECK(w.ring_progress()[ring] == 8);
    for (sim::Event& e : s.take_events()) kept.push_back(std::move(e));
    CHECK(w.site().round_at > 0);
    bool told = false;
    for (const sim::Event& e : kept) told |= e.text.find("The first line round the planet is complete") != std::string::npos;
    CHECK(told);
}
