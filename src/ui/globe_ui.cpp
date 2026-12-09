// ui: the globe on the screens (DESIGN.md §18.3, §18.4): the opening, the menu's Earth, the game's
// camera, and what is under the cursor.
#include "ui/screens.hpp"

#include "core/text.hpp"
#include "view/sun.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace ucbid::ui {

namespace pal = palette;
using view::V3;

namespace {

// The opening's moments, in milliseconds (§18.4).
constexpr i64 kIntroFadeIn = 1600;   // the Earth turns out of the dark
constexpr i64 kGearIn0 = 900, kGearIn1 = 3300; // the gear turns into place round it
constexpr i64 kTitleIn = 2800;
constexpr i64 kHold = 4800;          // the emblem, whole
constexpr i64 kOut1 = 6600;          // everything but the Earth gone, the camera in the menu's place
constexpr i64 kIntroEnd = 7400;      // the menu fully in
constexpr i64 kReducedEnd = 2600;    // with reduced motion: a fade, the emblem still

float ramp(i64 t, i64 a, i64 b) {
    return static_cast<float>(view::smoothstep(static_cast<double>(a), static_cast<double>(b), static_cast<double>(t)));
}

bool held(const UiInput& in, const Bindings& b, Action a) {
    for (const std::string& name : b.inputs(a))
        if (!name.empty() && std::find(in.held.begin(), in.held.end(), name) != in.held.end()) return true;
    return false;
}

bool pressed(const UiInput& in, const Bindings& b, Action a) {
    for (const std::string& name : b.inputs(a))
        if (!name.empty() && std::find(in.pressed.begin(), in.pressed.end(), name) != in.pressed.end()) return true;
    return false;
}

std::string degrees(double rad, char pos, char neg) {
    char buf[32];
    const double d = rad * 180 / view::kPi;
    std::snprintf(buf, sizeof buf, "%.2f\xC2\xB0%c", std::fabs(d), d >= 0 ? pos : neg);
    return buf;
}

// The gear of the emblem (§14, §18.4): a ring with teeth, round a circle of radius r.
void gear(DrawList& out, float cx, float cy, float r, float turn, float scale, Colour c) {
    std::vector<Vtx> v;
    const float ri = r * 1.07f * scale, ro = r * 1.19f * scale, rt = r * 1.33f * scale;
    constexpr int kTeeth = 12, kSegs = 144;
    const Colour inner = c, outer{static_cast<u8>(c.r * 0.6f), static_cast<u8>(c.g * 0.6f), static_cast<u8>(c.b * 0.6f), c.a};
    auto at = [&](float rad, float a) { return std::pair{cx + rad * std::cos(a), cy + rad * std::sin(a)}; };
    for (int i = 0; i < kSegs; ++i) {
        const float a0 = turn + 2 * static_cast<float>(view::kPi) * static_cast<float>(i) / kSegs;
        const float a1 = turn + 2 * static_cast<float>(view::kPi) * static_cast<float>(i + 1) / kSegs;
        auto [x0, y0] = at(ri, a0);
        auto [x1, y1] = at(ri, a1);
        auto [x2, y2] = at(ro, a1);
        auto [x3, y3] = at(ro, a0);
        v.insert(v.end(), {{x0, y0, inner}, {x1, y1, inner}, {x2, y2, outer}, {x0, y0, inner}, {x2, y2, outer}, {x3, y3, outer}});
    }
    for (int i = 0; i < kTeeth; ++i) {
        const float pitch = 2 * static_cast<float>(view::kPi) / kTeeth;
        const float mid = turn + pitch * static_cast<float>(i);
        // a tooth: wide at the root, a little narrower at the tip
        auto [x0, y0] = at(ro * 0.995f, mid - pitch * 0.25f);
        auto [x1, y1] = at(ro * 0.995f, mid + pitch * 0.25f);
        auto [x2, y2] = at(rt, mid + pitch * 0.18f);
        auto [x3, y3] = at(rt, mid - pitch * 0.18f);
        v.insert(v.end(), {{x0, y0, outer}, {x1, y1, outer}, {x2, y2, outer}, {x0, y0, outer}, {x2, y2, outer}, {x3, y3, outer}});
    }
    out.triangles(std::move(v));
}

// How big the globe looks, for a camera looking straight down at it: its centre and radius in pixels.
void globe_disc(const view::GlobeCamera& cam, float w, float h, float& cx, float& cy, float& r) {
    const view::Frame f = cam.frame(w, h);
    const double e = view::length(f.eye);
    cx = w / 2;
    cy = h / 2;
    if (auto p = f.project({0, 0, 0})) {
        cx = static_cast<float>(p->x);
        cy = static_cast<float>(p->y);
    }
    r = static_cast<float>(f.focal * std::tan(std::asin(std::min(1.0, 1 / e))));
}

} // namespace

void Interface::start_opening() {
    intro_ms_ = settings_.get_bool("interface.opening") ? 0 : -1;
    menu_camera_ = view::GlobeCamera{};
}

int Interface::pick_resolution() const {
    // cells a tenth or so of the view across, between res 2 (the whole globe) and 9 (blocks)
    if (!grid_) return 5;
    const double span = game_camera_.height_km * std::tan(game_camera_.fov / 2) * 2;
    for (int r = 2; r <= 9; ++r)
        if (grid_->typical_edge_km(r) <= span / 14) return r;
    return 9;
}

void Interface::update_scene(const UiInput& in, float w, float h) {
    const double dt = static_cast<double>(in.real_ms);
    const bool reduced = settings_.get_bool("accessibility.reduced_motion");
    scene_.detail = {};
    const std::string detail = settings_.get("graphics.draw_distance");
    scene_.detail.cell_px = detail == "low" ? 22 : detail == "medium" ? 16 : detail == "ultra" ? 9 : 12;
    scene_.highlight = planet::kNoCell;
    scene_.grid_lines = false;

    const bool in_game = session_ && (screen_ == Screen::Game || (screen_ == Screen::Settings && settings_return_ == Screen::Game));
    if (in_game) {
        scene_.globe = true;
        scene_.fade = screen_ == Screen::Game ? 1.0f : 0.55f;
        scene_.camera = game_camera_;
        scene_.sun = view::sun_direction(session_->world().time());
        scene_.planet_seed = session_->world().seed().value;
        scene_.grid_lines = settings_.get_bool("interface.grid_lines") && game_camera_.height_km < 1500;
        scene_.highlight = screen_ == Screen::Game ? (selected_ != planet::kNoCell ? selected_ : hover_) : planet::kNoCell;
        return;
    }

    // the menu's Earth (§18.4): turning, its day and night passing in about forty seconds, the camera
    // drifting round so that every few turns the Sun comes over the edge, and then falls behind again
    menu_seconds_ += dt / 1000.0;
    const double day_s = reduced ? 240.0 : 40.0;
    const GameSeconds t = static_cast<GameSeconds>(menu_seconds_ / day_s * 86400.0) + 172 * 86400; // from June
    scene_.sun = view::sun_direction(t);
    scene_.planet_seed = kShowcaseSeed;
    scene_.globe = true;

    view::GlobeCamera menu;
    menu.limit_tilt = false;
    const double drift = reduced ? 0 : menu_seconds_;
    // the Earth turns under a camera fixed against the stars; the camera keeps a little behind the
    // terminator's evening side, so the Sun rises over the limb now and then
    // (most of the time the day side, the terminator in view; now and then round to the evening side,
    // where the Sun sets behind the limb)
    menu.lng = view::lng_of(scene_.sun) + 1.35 + 0.75 * std::sin(drift / 23.0);
    menu.lat = 0.25 + std::sin(drift / 53.0) * 0.25;
    menu.height_km = 12500;
    menu.tilt = 0.38 + std::sin(drift / 29.0) * 0.12;
    menu.heading = -0.9 + std::sin(drift / 41.0) * 0.3;
    menu.clamp_now();

    if (intro_ms_ >= 0) {
        intro_ms_ += in.real_ms;
        const i64 end = reduced ? kReducedEnd : kIntroEnd;
        if (intro_ms_ >= end) intro_ms_ = -1;
    }
    if (intro_ms_ >= 0 && !reduced) {
        // turning out of the dark, slowing into place; then easing into the menu's view
        view::GlobeCamera open;
        open.limit_tilt = false;
        const double spin = std::pow(1 - ramp(intro_ms_, 0, kGearIn1), 2.0);
        open.lng = menu.lng + 2.6 * spin;
        open.lat = 0.30;
        open.height_km = 16000 + 30000 * spin;
        open.tilt = 0;
        open.heading = 0;
        open.clamp_now();
        const double k = ramp(intro_ms_, kHold, kOut1);
        view::GlobeCamera c = open;
        c.lat = open.lat + (menu.lat - open.lat) * k;
        double dl = menu.lng - open.lng;
        while (dl > view::kPi) dl -= 2 * view::kPi;
        while (dl < -view::kPi) dl += 2 * view::kPi;
        c.lng = open.lng + dl * k;
        c.height_km = std::exp(std::log(open.height_km) + (std::log(menu.height_km) - std::log(open.height_km)) * k);
        c.tilt = menu.tilt * k;
        c.heading = menu.heading * k;
        scene_.camera = c;
        scene_.fade = ramp(intro_ms_, 0, kIntroFadeIn);
        // in the opening the Sun lights the face turned to us
        if (k < 1) {
            const V3 lit = view::unit_from(c.lat + 0.3, c.lng - 0.6);
            scene_.sun = view::normalise(lit * (1 - k) + scene_.sun * k);
        }
    } else {
        scene_.camera = menu;
        scene_.fade = intro_ms_ >= 0 ? ramp(intro_ms_, 0, kReducedEnd / 2) : 1.0f;
    }
    if (screen_ == Screen::Settings) scene_.fade *= 0.55f;
    (void)w;
    (void)h;
}

void Interface::draw_opening(float w, float h, DrawList& out) {
    if (intro_ms_ < 0) return;
    const bool reduced = settings_.get_bool("accessibility.reduced_motion");
    float cx, cy, r;
    view::GlobeCamera c = scene_.camera;
    if (!reduced) {
        // the gear is fitted round the Earth as it is at the hold, so it doesn't swim as the camera moves
        c.tilt = 0;
        c.heading = 0;
        c.height_km = 16000;
    }
    globe_disc(c, w, h, cx, cy, r);
    float alpha, turn, scale;
    if (reduced) {
        alpha = ramp(intro_ms_, 0, 600) * (1 - ramp(intro_ms_, kReducedEnd - 900, kReducedEnd));
        turn = 0;
        scale = 1;
    } else {
        alpha = ramp(intro_ms_, kGearIn0, kGearIn1) * (1 - ramp(intro_ms_, kHold, kOut1 - 400));
        const float in = ramp(intro_ms_, kGearIn0, kGearIn1);
        turn = -1.4f * (1 - in) * (1 - in);
        scale = 1 + 0.5f * (1 - in);
    }
    gear(out, cx, cy, r, turn, scale, faded({150, 176, 186}, alpha));
    const float s = text_scale();
    const float title_a = reduced ? alpha : ramp(intro_ms_, kTitleIn, kTitleIn + 900) * (1 - ramp(intro_ms_, kHold, kOut1 - 600));
    const float g = DrawList::kGlyph * s;
    out.text_centred({0, cy + r * 1.42f + g, w, g * 4}, "UCBID", faded(pal::kTeal, title_a), s * 4);
    out.text_centred({0, cy + r * 1.42f + g * 5.5f, w, g}, "Underground Civilisation Builder Idea", faded(pal::kDim, title_a), s);
}

void Interface::globe_controls(const UiInput& in, float w, float h) {
    view::GlobeCamera& cam = game_camera_;
    const double dt = static_cast<double>(in.real_ms) / 1000.0;
    const double speed = static_cast<double>(settings_.get_int("controls.camera_speed")) / 100.0;
    const double zoom_speed = static_cast<double>(settings_.get_int("controls.zoom_speed")) / 100.0;
    const double ix = settings_.get_bool("controls.invert_x") ? -1 : 1;
    const double iy = settings_.get_bool("controls.invert_y") ? -1 : 1;
    const float top = DrawList::kGlyph * text_scale() * 2.6f; // the top bar takes no globe input

    // the keys, held (§18.3)
    if (!jump_open_) {
        double mx = 0, my = 0;
        if (held(in, bindings_, Action::MoveRight)) mx += 1;
        if (held(in, bindings_, Action::MoveLeft)) mx -= 1;
        if (held(in, bindings_, Action::MoveForward)) my += 1;
        if (held(in, bindings_, Action::MoveBack)) my -= 1;
        if (settings_.get_bool("controls.edge_scrolling")) {
            if (in.mouse_x <= 2) mx -= 1;
            if (in.mouse_x >= w - 3) mx += 1;
            if (in.mouse_y <= 2) my += 1;
            if (in.mouse_y >= h - 3) my -= 1;
        }
        if (mx != 0 || my != 0) cam.move(mx * 0.45 * speed * dt, my * 0.45 * speed * dt);
        if (held(in, bindings_, Action::TurnLeft)) cam.orbit(-1.3 * speed * dt, 0);
        if (held(in, bindings_, Action::TurnRight)) cam.orbit(1.3 * speed * dt, 0);
        if (held(in, bindings_, Action::TiltUp)) cam.orbit(0, 0.9 * speed * dt);
        if (held(in, bindings_, Action::TiltDown)) cam.orbit(0, -0.9 * speed * dt);
        if (held(in, bindings_, Action::ZoomIn)) cam.set_height(cam.height_km * std::pow(0.3, zoom_speed * dt));
        if (held(in, bindings_, Action::ZoomOut)) cam.set_height(cam.height_km / std::pow(0.3, zoom_speed * dt));
        if (pressed(in, bindings_, Action::Globe)) cam.home();
    }
    cam.update(static_cast<double>(in.real_ms));

    // the mouse (§18.3)
    const view::Frame f = cam.frame(w, h);
    cursor_on_globe_ = in.mouse_y > top ? f.pick(in.mouse_x, in.mouse_y) : std::nullopt;
    const bool turn_down = held(in, bindings_, Action::TurnGlobe);
    const bool orbit_down = held(in, bindings_, Action::OrbitCamera);
    if (pressed(in, bindings_, Action::TurnGlobe) && cursor_on_globe_ && !jump_open_) {
        dragging_ = true;
        grabbed_ = *cursor_on_globe_;
        press_x_ = in.mouse_x;
        press_y_ = in.mouse_y;
        moved_while_down_ = false;
    }
    if (dragging_) {
        if (std::fabs(in.mouse_x - press_x_) + std::fabs(in.mouse_y - press_y_) > 4) moved_while_down_ = true;
        if (moved_while_down_) cam.drag_to(grabbed_, in.mouse_x, in.mouse_y, w, h);
        if (!turn_down) {
            dragging_ = false;
            // a click, not a drag: select the cell under the cursor (§18.3)
            if (!moved_while_down_ && grid_ && cursor_on_globe_) {
                const planet::CellId c = grid_->cell_at({view::lat_of(*cursor_on_globe_), view::lng_of(*cursor_on_globe_)}, pick_resolution());
                selected_ = c == selected_ ? planet::kNoCell : c;
            }
        }
    }
    if (pressed(in, bindings_, Action::OrbitCamera)) orbiting_ = true;
    if (orbiting_) {
        cam.orbit((in.mouse_x - last_x_) * 0.006 * ix, (in.mouse_y - last_y_) * -0.006 * iy);
        if (!orbit_down) orbiting_ = false;
    }
    if (in.wheel != 0 && in.mouse_y > top && !jump_open_)
        cam.zoom_at(std::pow(0.82, static_cast<double>(in.wheel) * zoom_speed), in.mouse_x, in.mouse_y, w, h);
    if (in.double_click && cursor_on_globe_ && !jump_open_)
        cam.fly_to(view::lat_of(*cursor_on_globe_), view::lng_of(*cursor_on_globe_), cam.height_km / 3);
    if (pressed(in, bindings_, Action::ContextMenu)) selected_ = planet::kNoCell; // (the menu itself comes later)
    last_x_ = in.mouse_x;
    last_y_ = in.mouse_y;

    // what's under the cursor now
    const view::Frame now = cam.frame(w, h);
    cursor_on_globe_ = in.mouse_y > top ? now.pick(in.mouse_x, in.mouse_y) : std::nullopt;
    hover_ = grid_ && cursor_on_globe_
                 ? grid_->cell_at({view::lat_of(*cursor_on_globe_), view::lng_of(*cursor_on_globe_)}, pick_resolution())
                 : planet::kNoCell;
}

void Interface::draw_globe_hud(const UiInput& in, float w, float h, DrawList& out) {
    (void)in;
    const float s = text_scale();
    const float g = DrawList::kGlyph * s;
    const view::StandInPlanet look(session_ ? session_->world().seed().value : kShowcaseSeed);

    // the readout above the key hints: where the cursor is, and the camera's height
    std::string where = "height " + group_thousands(static_cast<i64>(game_camera_.height_km)) + " km";
    if (cursor_on_globe_ && grid_) {
        const V3 u = *cursor_on_globe_;
        where = degrees(view::lat_of(u), 'N', 'S') + " " + degrees(view::lng_of(u), 'E', 'W') + "   " +
                "cell " + grid_->to_string(hover_) + " (res " + std::to_string(pick_resolution()) + ")   " + where;
    }
    const Rect bar{0, h - g * 3.4f, w, g * 1.6f};
    out.fill(bar, faded(pal::kPanel, 0.7f));
    out.text(g, bar.y + g * 0.4f, where, pal::kDim, s * 0.8f);

    // the selected cell
    if (selected_ != planet::kNoCell && grid_) {
        const planet::LatLng c = grid_->centre_latlng(selected_);
        const V3 u = view::unit_from(c.lat, c.lng);
        const int res = grid_->resolution(selected_);
        const char* name = res <= 4 ? "a wide area" : res <= 6 ? "a sector block" : res <= 8 ? "a district" : "a block";
        std::vector<std::string> lines{
            "Cell " + grid_->to_string(selected_),
            "Resolution " + std::to_string(res) + ": " + name + (grid_->is_pentagon(selected_) ? ", a pentagon" : ""),
            "Centre " + degrees(c.lat, 'N', 'S') + " " + degrees(c.lng, 'E', 'W'),
            "Ground " + group_thousands(static_cast<i64>(look.height_m(u))) + " m (stand-in planet)",
            "Neighbours " + std::to_string(grid_->neighbours(selected_).size()),
        };
        const float pw = g * 34, ph = g * (1.6f * static_cast<float>(lines.size()) + 2.4f);
        const Rect panel{g, g * 3.6f, pw, ph};
        out.fill(panel, faded(pal::kPanel, 0.92f));
        out.outline(panel, pal::kAmber);
        float y = panel.y + g * 0.8f;
        for (usize i = 0; i < lines.size(); ++i, y += g * 1.6f)
            out.text(panel.x + g, y, lines[i], i == 0 ? pal::kAmber : pal::kText, s * (i == 0 ? 1.0f : 0.8f));
        out.text(panel.x + g, panel.y + ph - g * 1.3f, "Right click or Esc to let go", pal::kDim, s * 0.7f);
    }
}

} // namespace ucbid::ui
