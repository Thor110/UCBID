// The grid (planet) and the drawing side's arithmetic (view): roadmap step 3.
#include "test.hpp"

#include "planet/grid.hpp"
#include "ui/panel.hpp"
#include "ui/screens.hpp"
#include "view/camera.hpp"
#include "view/globe.hpp"
#include "view/sun.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

using namespace ucbid;
using namespace ucbid::view;

namespace {

const planet::Grid& grid() {
    static const auto g = planet::make_h3_grid();
    return *g;
}

double deg(double rad) { return rad * 180 / kPi; }
double rad(double d) { return d * kPi / 180; }

} // namespace

TEST("planet", "H3: the counts of cells at the game's resolutions") {
    const planet::Grid& g = grid();
    CHECK_EQ(g.cell_count(0), u64{122});
    CHECK_EQ(g.cell_count(5), u64{2016842});      // sector blocks, about 252 km² each
    CHECK_EQ(g.cell_count(7), u64{98825162});     // districts, about 5.2 km²
    CHECK_EQ(g.cell_count(9), u64{4842432842});   // blocks, about 0.1 km²
    const auto base = g.base_cells();
    CHECK_EQ(base.size(), usize{122});
    CHECK_EQ(static_cast<usize>(std::count_if(base.begin(), base.end(), [&](planet::CellId c) { return g.is_pentagon(c); })),
             usize{12});
}

TEST("planet", "H3: parents, children, neighbours") {
    const planet::Grid& g = grid();
    const planet::CellId hex = g.cell_at({rad(51.4779), rad(-0.0015)}, 5); // Greenwich
    CHECK(g.valid(hex));
    CHECK(!g.is_pentagon(hex));
    CHECK_EQ(g.resolution(hex), 5);
    const auto kids = g.children(hex, 7);
    CHECK_EQ(kids.size(), usize{49});
    for (planet::CellId k : kids) CHECK_EQ(g.parent(k, 5), hex);
    CHECK_EQ(g.neighbours(hex).size(), usize{6});
    for (planet::CellId b : g.base_cells())
        if (g.is_pentagon(b)) CHECK_EQ(g.neighbours(b).size(), usize{5});
}

TEST("planet", "H3: a known cell, and cells as text") {
    const planet::Grid& g = grid();
    // H3's own documented example: 37.3615593°N 122.0553238°W at resolution 5
    const planet::CellId c = g.cell_at({rad(37.3615593), rad(-122.0553238)}, 5);
    CHECK_EQ(g.to_string(c), std::string("85283473fffffff"));
    CHECK(g.parse("85283473fffffff") == std::optional<planet::CellId>(c));
    CHECK(!g.parse("not a cell"));
    CHECK(!g.parse(""));
    // a cell's own centre is inside it
    for (int r : {2, 5, 7, 9}) {
        const planet::CellId k = g.cell_at({rad(-33.86), rad(151.21)}, r);
        CHECK_EQ(g.cell_at(g.centre_latlng(k), r), k);
        const auto corners = g.corners(k);
        CHECK(corners.size() == 6 || corners.size() == 5 || corners.size() > 6); // (distorted cells add corners)
    }
}

TEST("planet", "positions in millimetres") {
    const Vec3i p = planet::to_millimetres({0, 0});
    CHECK_EQ(p.x, planet::kEarthRadiusMm);
    CHECK_EQ(p.y, i64{0});
    CHECK_EQ(p.z, i64{0});
    const Vec3i n = planet::to_millimetres({kPi / 2, 0});
    CHECK_EQ(n.z, planet::kEarthRadiusMm);
}

TEST("view", "the camera: what is drawn at a pixel is what is picked there") {
    for (double tilt : {0.0, 0.5, 1.1})
        for (double h : {14000.0, 800.0, 20.0}) {
            GlobeCamera cam;
            cam.lat = 0.6;
            cam.lng = -1.2;
            cam.height_km = h;
            cam.tilt = tilt;
            cam.heading = 0.4;
            cam.clamp_now();
            const Frame f = cam.frame(1920, 1080);
            const auto centre = f.pick(960, 540);
            CHECK(centre.has_value());
            if (!centre) continue;
            // the point looked at is at the middle of the screen
            CHECK(length(*centre - unit_from(cam.lat, cam.lng)) < 1e-6);
            for (auto [x, y] : {std::pair{700.0, 600.0}, {1200.0, 800.0}, {960.0, 1000.0}}) {
                const auto p = f.pick(x, y);
                if (!p) continue;
                const auto s = f.project(*p);
                CHECK(s.has_value());
                if (s) CHECK(std::fabs(s->x - x) < 1e-3 && std::fabs(s->y - y) < 1e-3);
            }
        }
}

TEST("view", "the camera: a drag keeps turning the globe when the cursor leaves it, to the screen's edge") {
    // the whole Earth in view at 1920 x 1080: the globe a disc in the middle, space all round
    GlobeCamera cam;
    const Frame f = cam.frame(1920, 1080);
    CHECK(!f.pick(30, 540).has_value()); // the left edge of the screen is off the globe
    // grab is continuous across the globe's edge, and goes on further round past it
    double prev = -1;
    for (double x = 960; x >= 10; x -= 10) {
        const V3 g = f.grab(x, 540);
        CHECK(std::fabs(length(g) - 1) < 1e-9);
        const double a = std::acos(clampd(dot(g, normalise(f.eye)), -1, 1));
        CHECK(a >= prev - 1e-9); // further from the middle, further round
        if (prev >= 0) CHECK(a - prev < 0.15); // no jumps, the edge included
        prev = a;
    }
    // dragging from the middle to the edge of the globe, and on to the screen's edge: the second turns
    // it further, and in both the grabbed point stays where the cursor is
    const V3 grabbed = *f.pick(960, 540);
    GlobeCamera to_edge = cam, to_screen = cam;
    double edge_x = 960;
    while (f.pick(edge_x - 1, 540)) edge_x -= 1;
    to_edge.drag_to(grabbed, edge_x + 2, 540, 1920, 1080);
    to_screen.drag_to(grabbed, 5, 540, 1920, 1080);
    CHECK(length(to_screen.frame(1920, 1080).grab(5, 540) - grabbed) < 1e-6);
    const V3 home = unit_from(cam.lat, cam.lng);
    const double turned_edge = std::acos(clampd(dot(unit_from(to_edge.lat, to_edge.lng), home), -1, 1));
    const double turned_screen = std::acos(clampd(dot(unit_from(to_screen.lat, to_screen.lng), home), -1, 1));
    CHECK(turned_screen > turned_edge + 0.5);
    // and a drag may start off the globe
    GlobeCamera space = cam;
    const V3 off = f.grab(100, 900);
    space.drag_to(off, 300, 900, 1920, 1080);
    CHECK(std::fabs(space.lng - cam.lng) > 0.05);
}

TEST("view", "the camera: dragging keeps the grabbed point under the cursor; the wheel zooms to it") {
    GlobeCamera cam;
    cam.height_km = 6000;
    const auto grabbed = cam.frame(1920, 1080).pick(900, 500);
    CHECK(grabbed.has_value());
    cam.drag_to(*grabbed, 1100, 620, 1920, 1080);
    const auto now = cam.frame(1920, 1080).pick(1100, 620);
    CHECK(now.has_value());
    if (now) CHECK(length(*now - *grabbed) < 1e-4);

    const auto under = cam.frame(1920, 1080).pick(1400, 300);
    CHECK(under.has_value());
    const double before = cam.height_km;
    cam.zoom_at(0.5, 1400, 300, 1920, 1080);
    CHECK(cam.height_km < before);
    const auto after = cam.frame(1920, 1080).pick(1400, 300);
    CHECK(after.has_value());
    if (under && after) CHECK(length(*after - *under) < 1e-4);
}

TEST("view", "the camera: limits, and Home") {
    GlobeCamera cam;
    cam.set_height(0.001);
    CHECK_EQ(cam.height_km, GlobeCamera::kMinHeightKm);
    cam.set_height(1e9);
    CHECK_EQ(cam.height_km, GlobeCamera::kMaxHeightKm);
    cam.set_height(GlobeCamera::kHomeHeightKm);
    cam.orbit(0, 1.0); // from orbit, the view stays straight down
    CHECK(cam.tilt < 0.01);
    cam.set_height(50);
    cam.orbit(0, 5.0);
    CHECK(std::fabs(cam.tilt - GlobeCamera::kMaxTilt) < 1e-9);
    cam.home();
    for (int i = 0; i < 100; ++i) cam.update(16);
    CHECK(!cam.flying());
    CHECK(std::fabs(cam.height_km - GlobeCamera::kHomeHeightKm) < 1e-6);
}

TEST("view", "the Sun: the seasons and the time of day") {
    const GameSeconds day = 86400;
    // the June solstice (about day 171 of the year) at noon in Greenwich: the Sun over the Tropic of Cancer
    const SunPlace june = subsolar_point(171 * day + 12 * 3600);
    CHECK(std::fabs(deg(june.lat) - 23.44) < 0.3);
    CHECK(std::fabs(deg(june.lng)) < 0.01);
    const SunPlace dec = subsolar_point(354 * day + 12 * 3600);
    CHECK(std::fabs(deg(dec.lat) + 23.44) < 0.3);
    const SunPlace march = subsolar_point(79 * day);
    CHECK(std::fabs(deg(march.lat)) < 1.0);
    // midnight in Greenwich: the Sun over the date line; six in the morning: over 90°E
    CHECK(std::fabs(std::fabs(deg(subsolar_point(0).lng)) - 180) < 0.01);
    CHECK(std::fabs(deg(subsolar_point(6 * 3600).lng) - 90) < 0.01);
}

TEST("view", "the globe: detail follows the camera") {
    GlobeView globe(grid(), std::make_shared<StandInPlanet>(1));
    std::vector<const CellShape*> under, cells;
    GlobeDetail detail;

    GlobeCamera cam; // the whole globe, at the low preset's detail
    detail.cell_px = 22;
    globe.collect(cam.frame(1920, 1080), detail, under, cells);
    CHECK(cells.size() > 1000 && cells.size() < 6000);
    for (const CellShape* c : cells) CHECK_EQ(c->resolution, 2);

    detail.cell_px = 12;
    cam.set_height(300); // close: finer cells, only those in sight
    globe.collect(cam.frame(1920, 1080), detail, under, cells);
    int finest = 0;
    for (const CellShape* c : cells) finest = std::max(finest, c->resolution);
    CHECK(finest >= 5);
    CHECK(cells.size() < 20000);
    CHECK(!under.empty());

    cam.orbit(0, 1.2); // tilted to the horizon: fine near, coarse far, and still not too many
    globe.collect(cam.frame(1920, 1080), detail, under, cells);
    std::printf("    (tilted: %zu cells, %zu beneath)\n", cells.size(), under.size());
    CHECK(cells.size() < 30000);
    int coarsest = 99;
    for (const CellShape* c : cells) coarsest = std::min(coarsest, c->resolution);
    CHECK(coarsest < finest);
}

TEST("view", "the game screen: the wheel zooms, Home backs out, a click selects") {
    ui::Settings s;
    ui::Bindings b;
    ui::Interface ui(s, b);
    ui.set_grid(&grid());
    record::Session session(Seed{7}, 16);
    ui.set_session(&session);
    ui.show(ui::Interface::Screen::Game);
    ui::UiContext ctx;
    ui::DrawList dl;
    ui::UiRequests req;
    ui::UiInput in;
    in.real_ms = 16;
    in.mouse_x = 960;
    in.mouse_y = 540;
    in.wheel = 3;
    const double h0 = ui.camera().height_km;
    ui.frame(in, ctx, 1920, 1080, dl, req);
    CHECK(ui.camera().height_km < h0);
    CHECK(ui.scene().globe);

    // a click (press and release without moving) selects the cell under the cursor
    in.wheel = 0;
    in.pressed = {"Mouse Left"};
    in.held = {"Mouse Left"};
    ui.frame(in, ctx, 1920, 1080, dl, req);
    in.pressed.clear();
    in.held.clear();
    ui.frame(in, ctx, 1920, 1080, dl, req);
    CHECK(ui.selected() != planet::kNoCell);
    // Esc lets go of it, and only then opens the menu
    in.pressed = {"Escape"};
    ui.frame(in, ctx, 1920, 1080, dl, req);
    CHECK(ui.selected() == planet::kNoCell);
    CHECK(ui.screen() == ui::Interface::Screen::Game);

    in.pressed = {"Home"};
    ui.frame(in, ctx, 1920, 1080, dl, req);
    in.pressed.clear();
    for (int i = 0; i < 60; ++i) ui.frame(in, ctx, 1920, 1080, dl, req);
    CHECK(std::fabs(ui.camera().height_km - GlobeCamera::kHomeHeightKm) < 1e-6);
}

TEST("view", "the opening waits at the emblem for a key, then fades into the menu") {
    ui::Settings s;
    ui::Bindings b;
    ui::Interface ui(s, b);
    ui.set_grid(&grid());
    ui.start_opening();
    CHECK(ui.opening());
    ui::UiContext ctx;
    ui::DrawList dl;
    ui::UiRequests req;
    ui::UiInput in;
    in.real_ms = 500;
    // it waits at the hold for as long as it takes
    for (int i = 0; i < 120; ++i) ui.frame(in, ctx, 1920, 1080, dl, req);
    CHECK(ui.opening());
    CHECK(ui.opening_waits());
    CHECK(ui.scene().globe);
    // a key: it leaves, and the key does nothing else
    in.pressed = {"Return"};
    ui.frame(in, ctx, 1920, 1080, dl, req);
    CHECK(ui.opening());
    CHECK(!ui.opening_waits());
    CHECK(!req.new_game);
    in.pressed.clear();
    for (int i = 0; i < 20 && ui.opening(); ++i) ui.frame(in, ctx, 1920, 1080, dl, req);
    CHECK(!ui.opening());
    CHECK(!req.new_game);

    // a click early on hurries it; a second goes straight to the menu, and does nothing else either
    ui.start_opening();
    in.real_ms = 100;
    ui.frame(in, ctx, 1920, 1080, dl, req);
    in.left_click = true;
    ui.frame(in, ctx, 1920, 1080, dl, req);
    CHECK(ui.opening() && !ui.opening_waits());
    in.left_click = false;
    in.pressed = {"Return"};
    ui.frame(in, ctx, 1920, 1080, dl, req);
    CHECK(!ui.opening());
    CHECK(!req.new_game);
}

// ---------------------------------------------------------------- the First Centre, drawn (step 6)

TEST("view", "the spoil heap holds the spoil, at its angle of rest and no higher than allowed") {
    for (double v : {1e6, 1e9, 5e10}) {
        const view::HeapSize h = view::heap_for(v, 120, 37);
        const double big = h.base_km * 1000, small = h.top_km * 1000, hh = h.height_km * 1000;
        const double vol = view::kPi * hh * (big * big + big * small + small * small) / 3;
        CHECK(std::fabs(vol - v) / v < 1e-6);
        CHECK(hh <= 120 + 1e-9);
        CHECK(std::fabs((big - small) * std::tan(37 * view::kPi / 180) - hh) < 1e-3);
    }
    CHECK(view::heap_for(0).height_km == 0);
}

TEST("view", "the terrace blocks on the pit's berms: a block a segment, its roof and its front") {
    view::PitShape s;
    s.centre = view::unit_from(1.06, 0.46);
    s.east = view::normalise(view::cross(view::V3{0, 0, 1}, s.centre));
    s.north = view::cross(s.centre, s.east);
    s.rings = {{5.0, 0, {}}, {4.99, 0.015, {}}, {4.98, 0.015, {}}};
    std::vector<view::PitTri> bare, housed;
    view::pit_mesh(s, 48, bare);
    s.terraces.push_back({4.99, 0.015, 0.009, 0.011});
    view::pit_mesh(s, 48, housed);
    CHECK_EQ(housed.size(), bare.size() + 48 * 4);
    usize roofs = 0, fronts = 0;
    for (usize i = bare.size(); i < housed.size(); ++i) {
        const view::PitTri& t = housed[i];
        CHECK(t.in_pit);
        CHECK(std::fabs(view::length(t.normal) - 1) < 1e-9);
        // the roofs face the sky; the fronts face the pit's centre, across the berm
        if (view::dot(t.normal, s.centre) > 0.99) ++roofs;
        else ++fronts;
        for (const view::V3& p : t.p) {
            const double depth_km = (1 - view::length(p)) * view::kEarthRadiusKm;
            CHECK(depth_km > 0.003 && depth_km < 0.0151); // between the berm and the blocks' tops
        }
    }
    CHECK_EQ(roofs, usize{96});
    CHECK_EQ(fronts, usize{96});
}

TEST("view", "the pit's mesh: closed rings, faces turned to the air, the heap beside") {
    view::PitShape s;
    s.centre = view::unit_from(1.06, 0.46);
    s.east = view::normalise(view::cross(view::V3{0, 0, 1}, s.centre));
    s.north = view::cross(s.centre, s.east);
    s.rings = {{5.0, 0, {}}, {4.99, 0.015, {}}, {4.98, 0.015, {}}, {4.97, 0.03, {}}};
    const view::HeapSize h = view::heap_for(1e9);
    s.heap_base_km = h.base_km, s.heap_top_km = h.top_km, s.heap_height_km = h.height_km;
    s.heap_offset_km = 6 + h.base_km;
    std::vector<view::PitTri> tris;
    view::pit_mesh(s, 64, tris);
    usize pit = 0, heap = 0;
    for (const view::PitTri& t : tris) {
        CHECK(std::fabs(view::length(t.normal) - 1) < 1e-9);
        // every face looks up out of the ground: towards the sky, not into the rock
        CHECK(view::dot(t.normal, s.centre) > -1e-9);
        (t.in_pit ? pit : heap) += 1;
    }
    CHECK_EQ(pit, usize{3 * 64 * 2 + 64}); // three bands of quads, and the floor's fan
    CHECK(heap > 0);
    // the walls lean inwards: a face's normal points towards the pit's centre
    const view::PitTri& wall = tris[0];
    const view::V3 mid = (wall.p[0] + wall.p[1] + wall.p[2]) * (1.0 / 3);
    CHECK(view::dot(wall.normal, s.centre - mid) > 0);
    // points of the site: the rim on the ground, the floor below it
    CHECK(std::fabs(view::length(view::pit_point(s, 5, 0.3, 0)) - 1) < 1e-12);
    CHECK(view::length(view::pit_point(s, 0, 0, 0.5)) < 1);
}

TEST("view", "flying the camera to a place eases its tilt there too") {
    view::GlobeCamera c;
    c.fly_to(1.06, 0.46, 9, 1.0, 1.05);
    for (int i = 0; i < 100; ++i) c.update(20);
    CHECK(std::fabs(c.height_km - 9) < 1e-9);
    CHECK(std::fabs(c.tilt - 1.05) < 1e-9);
}

TEST("view", "a panel fits its room: long lines wrap, a tall one scrolls, its title moves it") {
    using ui::DrawList;
    using ui::Panel;
    const float s = 2, g = DrawList::kGlyph * s;
    const ui::Rect room{g * 0.5f, g * 4, 1000, 400};
    ui::PanelState st;
    auto texts = [](const DrawList& dl) {
        std::vector<std::string> out;
        for (const ui::DrawCmd& c : dl.commands())
            if (c.kind == ui::DrawCmd::Kind::Text) out.push_back(c.text);
        return out;
    };
    auto has = [&](const DrawList& dl, const std::string& t) {
        const auto v = texts(dl);
        return std::find(v.begin(), v.end(), t) != v.end();
    };
    auto make = [&](Panel& p) {
        p.title("A panel", "X closes");
        p.text("one two three four five six seven eight nine ten eleven twelve thirteen fourteen fifteen sixteen");
        for (int i = 0; i < 40; ++i) p.text("line " + std::to_string(i));
        p.buttons({{"First button", true, {}}, {"Second button", true, {}}, {"Third button", true, {}}});
        p.place(&st, room);
    };
    ui::UiInput in;
    DrawList dl;
    Panel p;
    make(p);
    const ui::Rect r = p.draw(in, dl, g, g * 4, g * 10, 300, s, ui::palette::kTeal);
    // no wider than allowed, no lower than the room, and nothing drawn outside it
    CHECK(r.w <= 300.5f);
    CHECK(r.y + r.h <= room.y + room.h + 0.5f);
    for (const ui::DrawCmd& c : dl.commands()) {
        CHECK(c.rect.y >= r.y - 0.5f);
        CHECK(c.rect.y + c.rect.h <= r.y + r.h + 0.5f);
        if (c.kind == ui::DrawCmd::Kind::Text) CHECK(c.rect.x + c.rect.w <= r.x + r.w + 0.5f);
    }
    CHECK(has(dl, "A panel"));  // the title stays
    CHECK(has(dl, "line 0"));
    CHECK(!has(dl, "line 39")); // past the bottom: not drawn
    // the wheel over it scrolls it, to the end and no further
    in.mouse_x = r.x + r.w / 2;
    in.mouse_y = r.y + r.h / 2;
    in.wheel = -100;
    dl.clear();
    Panel p2;
    make(p2);
    p2.draw(in, dl, g, g * 4, g * 10, 300, s, ui::palette::kTeal);
    CHECK(has(dl, "A panel"));
    CHECK(!has(dl, "line 0"));
    CHECK(has(dl, "line 39"));
    CHECK(st.offset > 0);
    const float most = st.offset;
    dl.clear();
    Panel p3;
    make(p3);
    p3.draw(in, dl, g, g * 4, g * 10, 300, s, ui::palette::kTeal);
    CHECK_EQ(st.offset, most);
    // taken by its title and moved; kept in its room; a double click puts it back
    in.wheel = 0;
    in.mouse_x = r.x + g;
    in.mouse_y = r.y + g * 0.8f;
    in.left_click = true;
    in.held = {"Mouse Left"};
    dl.clear();
    Panel p4;
    make(p4);
    p4.draw(in, dl, g, g * 4, g * 10, 300, s, ui::palette::kTeal);
    CHECK(st.moving);
    in.left_click = false;
    in.mouse_x += 200;
    in.mouse_y += 30;
    dl.clear();
    Panel p5;
    make(p5);
    const ui::Rect moved = p5.draw(in, dl, g, g * 4, g * 10, 300, s, ui::palette::kTeal);
    CHECK(std::fabs(moved.x - (r.x + 200)) < 0.5f);
    CHECK(std::fabs(moved.y - (r.y + 30)) < 0.5f);
    CHECK(moved.y + moved.h <= room.y + room.h + 0.5f);
    in.mouse_x += 5000;
    dl.clear();
    Panel p6;
    make(p6);
    const ui::Rect far = p6.draw(in, dl, g, g * 4, g * 10, 300, s, ui::palette::kTeal);
    CHECK(far.x + far.w <= room.x + room.w + 0.5f);
    in.held.clear();
    in.mouse_x = far.x + g;
    in.mouse_y = far.y + g * 0.8f;
    in.left_click = in.double_click = true;
    dl.clear();
    Panel p7;
    make(p7);
    p7.draw(in, dl, g, g * 4, g * 10, 300, s, ui::palette::kTeal);
    CHECK_EQ(st.dx, 0.0f);
    CHECK_EQ(st.dy, 0.0f);
}

TEST("view", "the interface fits the window: as made at 1080p, larger at 4K, smaller at 720p") {
    ui::Settings settings;
    ui::Bindings bindings;
    ui::Interface ui(settings, bindings);
    ui::UiContext ctx;
    ui::DrawList dl;
    ui::UiRequests req;
    ui::UiInput in;
    auto glyph = [&](float w, float h) {
        ui.frame(in, ctx, w, h, dl, req);
        return ui.text_scale();
    };
    CHECK_EQ(glyph(1920, 1080), 2.0f);
    CHECK_EQ(glyph(3840, 2160), 4.0f);
    CHECK_EQ(glyph(1280, 720), 1.25f);
    CHECK_EQ(glyph(800, 600), 1.0f); // never below the font's own size
    CHECK(settings.set("interface.ui_fit", "off"));
    CHECK_EQ(glyph(3840, 2160), 2.0f);
}

TEST("view", "the people panel: H opens it, with the dividend and the world's ages; H closes it") {
    ui::Settings s;
    ui::Bindings b;
    ui::Interface ui(s, b);
    ui.set_grid(&grid());
    record::Session session(Seed{7}, 16);
    ui.set_session(&session);
    ui.show(ui::Interface::Screen::Game);
    ui::UiContext ctx;
    ui::DrawList dl;
    ui::UiRequests req;
    ui::UiInput in;
    in.real_ms = 16;
    auto shows = [&](std::string_view what) {
        for (const ui::DrawCmd& c : dl.commands())
            if (c.kind == ui::DrawCmd::Kind::Text && c.text.find(what) != std::string::npos) return true;
        return false;
    };
    ui.frame(in, ctx, 1920, 1080, dl, req);
    CHECK(shows("dividend: "));
    CHECK(!shows("The people"));
    in.pressed = {"H"};
    dl.clear();
    ui.frame(in, ctx, 1920, 1080, dl, req);
    CHECK(shows("The people"));
    CHECK(shows("The dividend"));
    CHECK(shows("Survival security"));
    CHECK(shows("The world"));
    CHECK(shows("Mean age"));
    in.pressed.clear();
    dl.clear();
    ui.frame(in, ctx, 1920, 1080, dl, req);
    CHECK(shows("The people"));
    in.pressed = {"H"};
    dl.clear();
    ui.frame(in, ctx, 1920, 1080, dl, req);
    CHECK(!shows("The people"));
}

TEST("view", "the master plan: M opens it, with the rings and where the network begins; M closes it") {
    ui::Settings s;
    ui::Bindings b;
    ui::Interface ui(s, b);
    ui.set_grid(&grid());
    record::Session session(Seed{7}, 16);
    ui.set_session(&session);
    ui.show(ui::Interface::Screen::Game);
    ui::UiContext ctx;
    ui::DrawList dl;
    ui::UiRequests req;
    ui::UiInput in;
    in.real_ms = 16;
    auto shows = [&](std::string_view what) {
        for (const ui::DrawCmd& c : dl.commands())
            if (c.kind == ui::DrawCmd::Kind::Text && c.text.find(what) != std::string::npos) return true;
        return false;
    };
    auto triangles = [&] {
        usize n = 0;
        for (const ui::DrawCmd& c : dl.commands())
            if (c.kind == ui::DrawCmd::Kind::Triangles) n += c.verts.size();
        return n;
    };
    ui.frame(in, ctx, 1920, 1080, dl, req);
    CHECK(!shows("The master plan"));
    const usize before = triangles();
    in.pressed = {"M"};
    dl.clear();
    ui.frame(in, ctx, 1920, 1080, dl, req);
    CHECK(shows("The master plan"));
    CHECK(shows("Ring 9: 0 of 8"));
    CHECK(shows("first tunnel")); // nothing can be put until it is in service
    CHECK(triangles() > before + 600); // the rings, drawn over the globe
    in.pressed = {"M"};
    dl.clear();
    ui.frame(in, ctx, 1920, 1080, dl, req);
    CHECK(!shows("The master plan"));
}

TEST("view", "architecture: K opens it, draws a building, grows another; K closes it") {
    ui::Settings s;
    ui::Bindings b;
    ui::Interface ui(s, b);
    ui.set_grid(&grid());
    record::Session session(Seed{7}, 16);
    ui.set_session(&session);
    ui.show(ui::Interface::Screen::Game);
    ui::UiContext ctx;
    ui::DrawList dl;
    ui::UiRequests req;
    ui::UiInput in;
    in.real_ms = 16;
    auto shows = [&](std::string_view what) {
        for (const ui::DrawCmd& c : dl.commands())
            if (c.kind == ui::DrawCmd::Kind::Text && c.text.find(what) != std::string::npos) return true;
        return false;
    };
    auto find = [&](std::string_view what) -> const ui::DrawCmd* {
        for (const ui::DrawCmd& c : dl.commands())
            if (c.kind == ui::DrawCmd::Kind::Text && c.text == what) return &c;
        return nullptr;
    };
    auto triangles = [&] {
        usize n = 0;
        for (const ui::DrawCmd& c : dl.commands())
            if (c.kind == ui::DrawCmd::Kind::Triangles) n += c.verts.size();
        return n;
    };
    ui.frame(in, ctx, 1920, 1080, dl, req);
    CHECK(!shows("Architecture"));
    const usize before = triangles();
    in.pressed = {"K"};
    dl.clear();
    ui.frame(in, ctx, 1920, 1080, dl, req);
    in.pressed.clear();
    CHECK(shows("Architecture: the shape grammars"));
    CHECK(shows("terrace block 1"));
    CHECK(shows("45 homes"));
    CHECK(triangles() > before + 3000); // the building, in axonometric
    // another of the kind
    const ui::DrawCmd* another = find("Another");
    CHECK(another != nullptr);
    if (another) {
        in.mouse_x = another->rect.x + 2, in.mouse_y = another->rect.y + 2;
        in.left_click = true;
        dl.clear();
        ui.frame(in, ctx, 1920, 1080, dl, req);
        in.left_click = false;
        dl.clear();
        ui.frame(in, ctx, 1920, 1080, dl, req);
        CHECK(shows("terrace block 2"));
    }
    // a hall
    const ui::DrawCmd* hall = find("hall");
    CHECK(hall != nullptr);
    if (hall) {
        in.mouse_x = hall->rect.x + 2, in.mouse_y = hall->rect.y + 2;
        in.left_click = true;
        dl.clear();
        ui.frame(in, ctx, 1920, 1080, dl, req);
        in.left_click = false;
        dl.clear();
        ui.frame(in, ctx, 1920, 1080, dl, req);
        CHECK(shows("hall 1"));
        CHECK(shows("bays of 12 m"));
    }
    in.pressed = {"K"};
    dl.clear();
    ui.frame(in, ctx, 1920, 1080, dl, req);
    CHECK(!shows("Architecture"));
}
