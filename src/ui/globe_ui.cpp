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

// The opening's moments, in milliseconds (§18.4). It plays up to the hold and stays there, the emblem
// whole, until a key or a click; then it leaves for the menu.
constexpr i64 kIntroFadeIn = 1600;   // the Earth turns out of the dark
constexpr i64 kGearIn0 = 900, kGearIn1 = 3300; // the gear turns into place round it
constexpr i64 kTitleIn = 2800;
constexpr i64 kHold = 4800;          // the emblem, whole: it waits here
constexpr i64 kOut1 = 6400;          // everything but the Earth gone, the camera in the menu's place
constexpr i64 kIntroEnd = 7100;      // the menu fully in
constexpr i64 kReducedHold = 900;    // with reduced motion: a fade in, the emblem still...
constexpr i64 kReducedEnd = 1900;    // ...and a fade out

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

// The gear of the emblem (§14, §18.4): one shape, a ring whose outer edge rises into twelve teeth with
// rounded tips and rounded roots, round a circle of radius r. Its outline is a radius for every angle,
// so the shape is filled as one band from the inner circle out to that outline.
constexpr float kGearInner = 1.07f, kGearRoot = 1.19f, kGearTip = 1.33f; // radii, in globe radii
constexpr int kGearTeeth = 12;

float gear_radius(float angle, float turn) {
    const float pitch = 2 * static_cast<float>(view::kPi) / kGearTeeth;
    // the angle from the nearest tooth's middle (a tooth stands at every pitch from `turn`), 0 to half a pitch
    float a = std::fmod(angle - turn, pitch);
    if (a < 0) a += pitch;
    const float from_mid = std::min(a, pitch - a);
    // full height across the tip, easing down the flank to the root: the ease rounds both the tip's
    // corners and the root's
    const float tip = 0.15f * pitch, root = 0.31f * pitch;
    const float k = 1 - static_cast<float>(view::smoothstep(tip, root, from_mid));
    return kGearRoot + (kGearTip - kGearRoot) * k;
}

void gear(DrawList& out, float cx, float cy, float r, float turn, float scale, Colour c) {
    std::vector<Vtx> v;
    constexpr int kSteps = 12 * 64; // 64 points a tooth: smooth curves at any size
    const Colour inner = c;
    const Colour outer{static_cast<u8>(c.r * 0.62f), static_cast<u8>(c.g * 0.62f), static_cast<u8>(c.b * 0.62f), c.a};
    auto point = [&](float rad, float a) { return std::pair{cx + rad * r * scale * std::cos(a), cy + rad * r * scale * std::sin(a)}; };
    auto shade = [&](float rad) {
        const float k = (rad - kGearInner) / (kGearTip - kGearInner);
        return Colour{static_cast<u8>(inner.r + (outer.r - inner.r) * k), static_cast<u8>(inner.g + (outer.g - inner.g) * k),
                      static_cast<u8>(inner.b + (outer.b - inner.b) * k), c.a};
    };
    for (int i = 0; i < kSteps; ++i) {
        const float a0 = 2 * static_cast<float>(view::kPi) * static_cast<float>(i) / kSteps;
        const float a1 = 2 * static_cast<float>(view::kPi) * static_cast<float>(i + 1) / kSteps;
        const float r0 = gear_radius(a0, turn), r1 = gear_radius(a1, turn);
        auto [x0, y0] = point(kGearInner, a0);
        auto [x1, y1] = point(kGearInner, a1);
        auto [x2, y2] = point(r1, a1);
        auto [x3, y3] = point(r0, a0);
        v.insert(v.end(), {{x0, y0, inner}, {x1, y1, inner}, {x2, y2, shade(r1)},
                           {x0, y0, inner}, {x2, y2, shade(r1)}, {x3, y3, shade(r0)}});
    }
    out.triangles(std::move(v));
}

// The opening's camera height, so that the gear's tips keep clear of the screen's edges (a fifth of the
// height above and below them, room for the title beneath) whatever the window's shape.
double opening_height_km(const view::GlobeCamera& cam, float w, float h) {
    const double tips = std::min(0.31 * h, 0.40 * w); // the gear's outer radius, in pixels
    const double r = tips / kGearTip;                  // the globe's
    const double focal = (h / 2.0) / std::tan(cam.fov / 2);
    // the globe looks r pixels in radius from a distance e (in globe radii) when tan(asin(1/e)) = r/focal
    const double e = 1.0 / std::sin(std::atan(r / focal));
    return (e - 1) * view::kEarthRadiusKm;
}

// How big the globe looks in a frame: its centre and radius in pixels (near enough off the axis).
void globe_disc(const view::Frame& f, float& cx, float& cy, float& r) {
    const double e = view::length(f.eye);
    cx = static_cast<float>(f.width / 2);
    cy = static_cast<float>(f.height / 2);
    if (auto p = f.project({0, 0, 0})) {
        cx = static_cast<float>(p->x);
        cy = static_cast<float>(p->y);
    }
    r = static_cast<float>(f.focal * std::tan(std::asin(std::min(1.0, 1 / e))));
}

} // namespace

void Interface::start_opening() {
    intro_ms_ = settings_.get_bool("interface.opening") ? 0 : -1;
    intro_leaving_ = false;
    hold_ms_ = 0;
    menu_camera_ = view::GlobeCamera{};
}

void Interface::loading_screen(const LoadingView& v, float w, float h, DrawList& out) {
    out.clear();
    out.fill({0, 0, w, h}, pal::kNight);
    const float s = text_scale();
    const float g = DrawList::kGlyph * s;
    const float top = h * 0.30f;
    out.text_centred({0, top, w, g * 4}, "UCBID", pal::kTeal, s * 4);
    out.text_centred({0, top + g * 4.6f, w, g}, "Underground Civilisation Builder Idea", pal::kDim, s);

    // the steps, done ones ticked, the one under way in amber with its dots running
    const float lx = w * 0.5f - g * 22;
    float y = top + g * 9;
    const int dots = static_cast<int>(v.seconds * 3) % 4;
    for (usize i = 0; i < v.steps.size(); ++i, y += g * 1.8f) {
        const bool done = static_cast<int>(i) < v.step, now = static_cast<int>(i) == v.step;
        const std::string mark = done ? "[x] " : now ? "[ ] " : "    ";
        const std::string text = mark + v.steps[i] + (now ? std::string(static_cast<usize>(dots), '.') : "");
        out.text(lx, y, text, done ? pal::kDim : now ? pal::kAmber : faded(pal::kDim, 0.5f), s * 0.85f);
    }

    // the bar: a share for each step, with the step under way creeping on while it lasts
    const float n = static_cast<float>(std::max<usize>(1, v.steps.size()));
    const float within = 1 - std::exp(-static_cast<float>(v.step_seconds) * 0.8f);
    const float f = std::min(1.0f, (static_cast<float>(v.step) + 0.85f * within * (v.step < static_cast<int>(n) ? 1 : 0)) / n);
    const Rect bar{w * 0.5f - g * 22, y + g, g * 44, g * 0.8f};
    out.outline(bar, pal::kLine);
    out.fill({bar.x + 2, bar.y + 2, (bar.w - 4) * f, bar.h - 4}, pal::kTeal);
    char secs[32];
    std::snprintf(secs, sizeof secs, "%.1f s", v.seconds);
    out.text_right(bar.x + bar.w, bar.y + g * 1.6f, secs, pal::kDim, s * 0.75f);
    if (v.debug_build)
        out.text_centred({0, h - g * 4, w, g},
                         "A Debug build: loading and drawing are several times slower than in RelWithDebInfo or Release.",
                         pal::kDim, s * 0.75f);
}

void Interface::leave_opening() {
    if (intro_ms_ < 0) return;
    if (intro_leaving_) intro_ms_ = -1; // a second key: straight to the menu
    else intro_leaving_ = true;
}

float Interface::menu_alpha() const {
    if (intro_ms_ < 0) return 1;
    const bool reduced = settings_.get_bool("accessibility.reduced_motion");
    return reduced ? ramp(intro_ms_, kReducedEnd - 500, kReducedEnd) : ramp(intro_ms_, kOut1, kIntroEnd);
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
    scene_.detail.new_shape_ms = 6; // so panning never waits for the detail to be made
    scene_.highlight = planet::kNoCell;
    scene_.grid_lines = false;
    scene_.layer = view::Layer::Surface;
    scene_.pit.reset();

    const bool in_game = session_ && (screen_ == Screen::Game || (screen_ == Screen::Settings && settings_return_ == Screen::Game));
    if (in_game) {
        scene_.globe = true;
        scene_.fade = screen_ == Screen::Game ? 1.0f : 0.55f;
        scene_.camera = game_camera_;
        scene_.free.reset();
        scene_.sun = view::sun_direction(session_->world().time());
        scene_.sky_turn = view::lng_of(scene_.sun);
        scene_.planet_seed = session_->world().seed().value;
        scene_.grid_lines = settings_.get_bool("interface.grid_lines") && game_camera_.height_km < 1500;
        scene_.highlight = screen_ == Screen::Game ? (selected_ != planet::kNoCell ? selected_ : hover_) : planet::kNoCell;
        scene_.layer = geology_ ? layer_ : view::Layer::Surface;
        update_pit();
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

    // The camera keeps still against the Sun and the stars while the Earth turns beneath it, and swings
    // slowly round: most of the time over the day side with the terminator in view, and every couple of
    // minutes round to the night side, where the Sun comes over the edge of the planet, passes behind
    // it, and comes out again as the camera swings back.
    const V3 sun = scene_.sun;
    const V3 pole{0, 0, 1};
    const V3 east = view::normalise(view::cross(pole, sun)); // across the Sun's direction
    const V3 north = view::cross(sun, east);
    const double swing = reduced ? 1.0 : 1.30 + 1.42 * std::sin(2 * view::kPi * menu_seconds_ / 150.0);
    const double dist = 1 + 12500 / view::kEarthRadiusKm;
    const double above = 0.30; // radians above the plane of the Sun's apparent path
    const V3 eye_dir = view::normalise((sun * std::cos(swing) + east * std::sin(swing)) * std::cos(above) + north * std::sin(above));
    view::FreeView menu;
    menu.eye = eye_dir * dist;
    // the Earth to the right of the screen, clear of the menu's buttons
    const V3 right = view::normalise(view::cross(-eye_dir, north));
    menu.target = right * -0.55;
    menu.up = north;
    scene_.sky_turn = view::lng_of(sun); // the stars turn with the Sun, as seen from the turning Earth
    scene_.free = menu;

    if (intro_ms_ >= 0) {
        const i64 hold = reduced ? kReducedHold : kHold;
        const i64 end = reduced ? kReducedEnd : kIntroEnd;
        if (intro_leaving_) {
            // asked to leave before the emblem was whole: it hurries there, then leaves
            intro_ms_ += intro_ms_ < hold ? in.real_ms * 4 : in.real_ms;
        } else {
            intro_ms_ = std::min(intro_ms_ + in.real_ms, hold);
            if (intro_ms_ == hold) hold_ms_ += in.real_ms;
        }
        if (intro_ms_ >= end) intro_ms_ = -1;
    }
    if (intro_ms_ >= 0 && !reduced) {
        // turning out of the dark, slowing into place over the point beneath the menu's camera; then
        // easing into the menu's view
        view::GlobeCamera open;
        open.limit_tilt = false;
        const double spin = std::pow(1 - ramp(intro_ms_, 0, kGearIn1), 2.0);
        open.lat = view::lat_of(eye_dir);
        open.lng = view::lng_of(eye_dir) + 2.6 * spin;
        open.height_km = opening_height_km(open, w, h) + 30000 * spin;
        open.clamp_now();
        scene_.camera = open; // (the gear is fitted to this)
        const view::Frame o = open.frame(w, h);
        const double k = ramp(intro_ms_, kHold, kOut1);
        const double d0 = view::length(o.eye), d1 = view::length(menu.eye);
        const V3 dir = view::normalise(o.eye * (1 - k) + menu.eye * k);
        view::FreeView c;
        c.eye = dir * (d0 + (d1 - d0) * k);
        c.target = (o.eye + o.forward * d0) * (1 - k) + menu.target * k;
        c.up = view::normalise(o.up * (1 - k) + menu.up * k);
        scene_.free = c;
        scene_.fade = ramp(intro_ms_, 0, kIntroFadeIn);
        // in the opening the Sun lights the face turned to us
        if (k < 1) {
            const V3 lit = view::normalise(o.eye + o.up * 0.6 - o.right * 0.9);
            scene_.sun = view::normalise(lit * (1 - k) + scene_.sun * k);
        }
    } else {
        scene_.fade = intro_ms_ >= 0 ? ramp(intro_ms_, 0, kReducedHold) : 1.0f;
    }
    if (screen_ == Screen::Settings) scene_.fade *= 0.55f;
}

void Interface::draw_opening(float w, float h, DrawList& out) {
    if (intro_ms_ < 0) return;
    const bool reduced = settings_.get_bool("accessibility.reduced_motion");
    float cx, cy, r;
    if (reduced) {
        globe_disc(scene_.frame(w, h), cx, cy, r);
    } else {
        // the gear is fitted round the Earth as it is at the hold, so it doesn't swim as the camera moves
        view::GlobeCamera c = scene_.camera;
        c.tilt = 0;
        c.heading = 0;
        c.height_km = opening_height_km(c, w, h);
        globe_disc(c.frame(w, h), cx, cy, r);
    }
    float alpha, turn, scale;
    if (reduced) {
        alpha = ramp(intro_ms_, 0, 600) * (1 - ramp(intro_ms_, kReducedHold, kReducedEnd - 300));
        turn = 0;
        scale = 1;
    } else {
        alpha = ramp(intro_ms_, kGearIn0, kGearIn1) * (1 - ramp(intro_ms_, kHold, kOut1 - 400));
        const float in = ramp(intro_ms_, kGearIn0, kGearIn1);
        turn = -1.4f * (1 - in) * (1 - in);
        scale = 1 + 0.25f * (1 - in);
    }
    gear(out, cx, cy, r, turn, scale, faded({150, 176, 186}, alpha));
    const float s = text_scale();
    const float title_a = reduced ? alpha : ramp(intro_ms_, kTitleIn, kTitleIn + 900) * (1 - ramp(intro_ms_, kHold, kOut1 - 600));
    const float g = DrawList::kGlyph * s;
    const float below = cy + r * kGearTip + g * 1.2f;
    out.text_centred({0, below, w, g * 4}, "UCBID", faded(pal::kTeal, title_a), s * 4);
    out.text_centred({0, below + g * 4.6f, w, g}, "Underground Civilisation Builder Idea", faded(pal::kDim, title_a), s);

    // waiting at the hold: a quiet prompt, breathing slowly, after a moment
    if (!intro_leaving_ && hold_ms_ > 0) {
        const double breathe = 0.55 + 0.45 * std::cos(static_cast<double>(hold_ms_) / 1000.0 * 2.2);
        const float a = ramp(hold_ms_, 800, 1800) * static_cast<float>(breathe) * title_a;
        out.text_centred({0, h - g * 4, w, g}, "Press any key", faded(pal::kDim, a), s);
    }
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
    // a drag may start anywhere below the top bar, on the globe or off it, and go anywhere
    bool on_panel = false;
    for (const Rect& r : panels_) on_panel = on_panel || r.contains(in.mouse_x, in.mouse_y);
    if (pressed(in, bindings_, Action::TurnGlobe) && in.mouse_y > top && !jump_open_ && !on_panel) {
        dragging_ = true;
        grabbed_ = f.grab(in.mouse_x, in.mouse_y);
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
    if (in.wheel != 0 && in.mouse_y > top && !jump_open_ && !on_panel)
        cam.zoom_at(std::pow(0.82, static_cast<double>(in.wheel) * zoom_speed), in.mouse_x, in.mouse_y, w, h);
    if (in.double_click && cursor_on_globe_ && !jump_open_ && !on_panel)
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
    const planet::Earth* earth = earth_ ? &earth_->data() : nullptr;
    // A place's name from the anchor: the region and country, or the open sea.
    auto place = [&](u32 i) -> std::string {
        const planet::EarthRegion& r = earth->regions[earth->region[i]];
        const planet::EarthCountry& c = earth->countries[earth->country[i]];
        if (earth->country[i] == 0) return earth->land[i] ? "land" : "the open sea";
        std::string name = earth->region[i] ? r.name + ", " + c.name : c.name;
        if (!earth->land[i]) name += " (coastal waters)";
        return ascii_fold(name);
    };
    auto metres = [](i64 m) { return group_thousands(m) + " m"; };

    // the readout above the key hints: where the cursor is, what is there, and the camera's height
    std::string where = "height " + group_thousands(static_cast<i64>(game_camera_.height_km)) + " km";
    if (cursor_on_globe_ && grid_) {
        const V3 u = *cursor_on_globe_;
        std::string what;
        if (earth)
            if (const auto i = earth_->index_of(hover_))
                what = place(*i) + ", " + metres(earth->elevation[*i]) + "   ";
        where = degrees(view::lat_of(u), 'N', 'S') + " " + degrees(view::lng_of(u), 'E', 'W') + "   " + what +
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
        };
        const auto at = earth ? earth_->index_of(selected_) : std::nullopt;
        if (at) {
            const u32 i = *at;
            // The anchor's values: its cell's, for this cell and finer; its centre cell's, for coarser.
            const planet::EarthRegion& r = earth->regions[earth->region[i]];
            const planet::EarthCountry& k = earth->countries[earth->country[i]];
            const i64 mean = earth->elevation[i];
            lines.push_back((mean >= 0 ? "Ground " : "Sea floor ") + metres(mean) + " (" + metres(earth->lowest[i]) +
                            " to " + metres(earth->highest[i]) + ")");
            lines.push_back(earth->country[i] ? "Country " + ascii_fold(k.name) + " (" +
                                                     ascii_fold(earth->continents[k.continent]) + ")"
                                               : std::string(earth->land[i] ? "Country none" : "The open sea"));
            if (earth->region[i]) lines.push_back(ascii_fold(r.kind.empty() ? "Region" : r.kind) + " " + ascii_fold(r.name));
            const u32 sector = earth_->sector_of(i);
            lines.push_back("Sector " + std::to_string(sector) + " (" +
                            group_thousands(earth_->sectors()[sector].cells) + " cells of ~252 km2)");
            for (std::string& line : geology_lines(i)) lines.push_back(std::move(line));
            for (std::string& line : pit_lines_at(selected_)) lines.push_back(std::move(line));
            if (res < earth->resolution) lines.push_back("(values at the cell's centre)");
        } else {
            lines.push_back("Ground " + group_thousands(static_cast<i64>(look.height_m(u))) + " m (stand-in planet)");
        }
        lines.push_back("Neighbours " + std::to_string(grid_->neighbours(selected_).size()));
        float pw = g * 34;
        for (const std::string& line : lines) pw = std::max(pw, DrawList::text_width(line, s * 0.8f) + g * 2);
        const float ph = g * (1.6f * static_cast<float>(lines.size()) + 2.4f);
        const Rect panel{left_panel_ > 0 ? left_panel_ + g * 0.6f : g, g * 4.4f, pw, ph};
        out.fill(panel, faded(pal::kPanel, 0.92f));
        out.outline(panel, pal::kAmber);
        float y = panel.y + g * 0.8f;
        for (usize i = 0; i < lines.size(); ++i, y += g * 1.6f)
            out.text(panel.x + g, y, lines[i], i == 0 ? pal::kAmber : pal::kText, s * (i == 0 ? 1.0f : 0.8f));
        out.text(panel.x + g, panel.y + ph - g * 1.3f, "Right click or Esc to let go", pal::kDim, s * 0.7f);
    }
}

} // namespace ucbid::ui
