#include "ui/screens.hpp"

#include "core/text.hpp"
#include "sim/dividend.hpp"
#include "view/sun.hpp"

#include <algorithm>
#include <cmath>

namespace ucbid::ui {

namespace pal = palette;

namespace {

bool has(const UiInput& in, std::string_view name) {
    return std::find(in.pressed.begin(), in.pressed.end(), name) != in.pressed.end();
}

std::string speed_label(i64 speed) { return "x" + group_thousands(speed); }

sim::JumpStopsOn stops_from(const std::string& v) {
    if (v == "critical") return sim::JumpStopsOn::CriticalOnly;
    if (v == "nothing") return sim::JumpStopsOn::Nothing;
    return sim::JumpStopsOn::Everything;
}

std::string bound_text(const std::array<std::string, 2>& slots) {
    if (slots[0].empty() && slots[1].empty()) return "(none)";
    if (slots[1].empty()) return slots[0];
    if (slots[0].empty()) return slots[1];
    return slots[0] + " or " + slots[1];
}

} // namespace

Interface::Interface(Settings& settings, Bindings& bindings) : settings_(settings), bindings_(bindings) {}

void Interface::set_earth(const planet::EarthMap* earth) {
    if (earth == earth_) return;
    earth_ = earth;
    tracks_.clear();    // the ring lines' routes, over the old surface
    site_rock_.clear(); // and the rock beneath the old sites
    selected_ = hover_ = planet::kNoCell;
}

void Interface::set_session(record::Session* session) {
    session_ = session;
    recent_.clear();
    jump_open_ = false;
    clock_ = sim::Clock{};
    game_camera_ = view::GlobeCamera{};
    if (session_) {
        // start over the morning side, where the day is beginning
        const view::SunPlace sun = view::subsolar_point(session_->world().time());
        game_camera_.lat = 0.35;
        game_camera_.lng = sun.lng - 0.55;
        game_camera_.clamp_now();
    }
    selected_ = hover_ = planet::kNoCell;
    dragging_ = orbiting_ = false;
    facts_for_.reset();
    design_for_.reset();
    pit_design_ = {};
    card_open_ = false;
    card_id_ = 0;
    flows_open_ = false;
    people_open_ = false;
    plan_open_ = false;
    arch_open_ = false;
    score_open_ = false;
    meeting_open_ = false;
    world_open_ = false;
    research_open_ = false;
    ending_shown_ = false;
    horizon_pick_ = 0;
    dismissal_ends_pick_ = false;
    site_rock_.clear();
    lapse_at_ = -1;
    lapse_playing_ = false;
    tutorial_open_ = true;
    site_shown_ = civic::kDefaultSite; // the easiest: on the Earth, Kymenlaakso; on a random planet, its first
    if (session_ && session_->world().generated_planet()) site_shown_ = 0;
    centre_tried_ = false; // the First Centre is where this game's site is
    pit_tonnes_ = -1;
    pit_shape_.reset();
}

void Interface::show(Screen s) {
    if (s == Screen::Settings && screen_ != Screen::Settings) settings_return_ = screen_;
    screen_ = s;
    menu_row_ = 0;
    rebinding_ = false;
}

void Interface::status(const std::string& text) {
    status_ = text;
    status_ms_ = 4000;
}

float Interface::text_scale() const {
    float s = 2.0f * static_cast<float>(settings_.get_int("interface.ui_scale")) / 100.0f *
              static_cast<float>(settings_.get_int("interface.text_size")) / 100.0f;
    // fitted to the window: as made for 1920 x 1080, larger on a larger window and smaller on a smaller
    if (settings_.get_bool("interface.ui_fit") && view_w_ > 0 && view_h_ > 0)
        s *= std::min(view_w_ / 1920.0f, view_h_ / 1080.0f);
    if (settings_.get_bool("accessibility.large_text")) s *= 1.25f;
    s = std::floor(s * 8) / 8; // in eighths, so the 8-pixel font's pixels stay even
    return std::max(1.0f, s);
}

Rect Interface::panel_room(float w, float h) const {
    const float g = DrawList::kGlyph * text_scale();
    return {g * 0.5f, g * 4.4f, w - g, h - g * 3.6f - g * 4.4f};
}

void Interface::frame(const UiInput& in, const UiContext& ctx, float w, float h, DrawList& out, UiRequests& req) {
    out.clear();
    view_w_ = w;
    view_h_ = h;
    if (status_ms_ > 0) status_ms_ -= in.real_ms;
    if (screen_ == Screen::Game && session_) globe_controls(in, w, h);
    update_scene(in, w, h);
    if (!scene_.globe) out.fill({0, 0, w, h}, pal::kNight);
    switch (screen_) {
    case Screen::MainMenu: main_menu(in, w, h, out, req); break;
    case Screen::Settings: settings_screen(in, ctx, w, h, out, req); break;
    case Screen::Game: game_screen(in, w, h, out, req); break;
    }
    if (!rebinding_)
        for (const std::string& name : in.pressed)
            for (Action a : bindings_.actions_for(name))
                if (a == Action::Screenshot) req.screenshot = true;
    draw_status(w, h, out);
}

void Interface::draw_status(float w, float h, DrawList& out) {
    if (status_ms_ <= 0 || status_.empty()) return;
    const float s = text_scale();
    const float bh = DrawList::kGlyph * s * 2;
    const Rect bar{0, h - bh * 2.8f, w, bh}; // just above the readout and the key hints
    out.fill(bar, pal::kPanel);
    out.text_centred(bar, status_, pal::kAmber, s);
}

// ---------------------------------------------------------------- main menu

void Interface::main_menu(const UiInput& raw, float w, float h, DrawList& out, UiRequests& req) {
    const float s = text_scale();
    const float g = DrawList::kGlyph * s;

    // The opening (§18.4) waits, the emblem whole, for a key or a click; then the menu fades in over
    // the Earth. The input that ends it does nothing else.
    UiInput quiet;
    quiet.mouse_x = raw.mouse_x;
    quiet.mouse_y = raw.mouse_y;
    bool swallowed = false;
    if (intro_ms_ >= 0) {
        if (!raw.pressed.empty() || raw.left_click || raw.right_click) {
            leave_opening();
            swallowed = true;
        }
        draw_opening(w, h, out);
        if (menu_alpha() <= 0) return;
    }
    const UiInput& in = swallowed ? quiet : raw;
    const float menu_a = menu_alpha();

    out.text_centred({0, h * 0.12f, w, g * 4}, "UCBID", faded(pal::kTeal, menu_a), s * 4);
    out.text_centred({0, h * 0.12f + g * 5, w, g}, "Underground Civilisation Builder Idea", faded(pal::kDim, menu_a), s);

    struct Item {
        const char* label;
        int id;
    };
    std::vector<Item> items{{"New game on the Earth", 0}, {"New game on a random planet", 4}};
    if (session_) items.insert(items.begin(), {"Continue", 1});
    items.push_back({"Settings", 2});
    items.push_back({"Quit", 3});
    const int n = static_cast<int>(items.size());
    menu_row_ = std::clamp(menu_row_, 0, n - 1);

    const float bw = std::max(g * 18, w * 0.22f), bh = g * 2.4f;
    const float x = (w - bw) / 2, y0 = h * 0.46f;
    int activate = -1;
    for (int i = 0; i < n; ++i) {
        const Rect r{x, y0 + static_cast<float>(i) * (bh + g * 0.6f), bw, bh};
        if (r.contains(in.mouse_x, in.mouse_y) && (in.mouse_moved || in.left_click)) {
            menu_row_ = i;
            if (in.left_click) activate = i;
        }
        const bool sel = i == menu_row_;
        out.fill(r, faded(sel ? pal::kPanelHi : pal::kPanel, 0.88f * menu_a));
        out.outline(r, faded(sel ? pal::kAmber : pal::kLine, menu_a));
        out.text_centred(r, items[static_cast<usize>(i)].label, faded(sel ? pal::kAmber : pal::kText, menu_a), s);
    }
    if (has(in, "Up")) menu_row_ = (menu_row_ + n - 1) % n;
    if (has(in, "Down")) menu_row_ = (menu_row_ + 1) % n;
    if (has(in, "Return") || has(in, "Keypad Enter")) activate = menu_row_;
    if (has(in, "Escape") && session_) activate = 0; // back into the game

    if (activate >= 0) {
        switch (items[static_cast<usize>(activate)].id) {
        case 0: req.new_game = true; break;
        case 1: show(Screen::Game); break;
        case 2: show(Screen::Settings); break;
        case 3: req.quit = true; break;
        case 4: req.new_planet = true; break;
        }
    }
    out.text(g, h - g * 2, "Concept by Edward James Gordon", faded(pal::kDim, menu_a), s * 0.75f);
    // the Earth's sources, credited as they ask (docs/DATA-LICENCES.md)
    if (earth_)
        out.text_right(w - g, h - g * 2, "The Earth: NOAA ETOPO 2022 (not for navigation). Made with Natural Earth.",
                       faded(pal::kDim, menu_a), s * 0.75f);
}

// ---------------------------------------------------------------- settings

std::vector<Interface::Row> Interface::rows_for(const std::string& group) const {
    std::vector<Row> rows;
    for (const SettingDef& d : setting_defs())
        if (group == d.group) rows.push_back({Row::Kind::Setting, std::string(d.group) + "." + d.key});
    if (group == "controls")
        for (const ActionInfo& a : action_infos()) rows.push_back({Row::Kind::Binding, {}, a.action});
    rows.push_back({Row::Kind::Reset, {}});
    return rows;
}

void Interface::settings_screen(const UiInput& in, const UiContext& ctx, float w, float h, DrawList& out,
                                UiRequests& req) {
    const float s = text_scale();
    const float g = DrawList::kGlyph * s;
    if (scene_.globe) out.fill({0, 0, w, h}, faded(pal::kNight, 0.6f)); // the globe dimmed behind
    const auto groups = setting_groups();
    const int ng = static_cast<int>(groups.size());
    group_ = std::clamp(group_, 0, ng - 1);
    const std::string group = groups[static_cast<usize>(group_)];
    const auto rows = rows_for(group);
    const int nr = static_cast<int>(rows.size());
    row_ = std::clamp(row_, 0, nr - 1);

    auto changed = [&](const std::string& id) {
        req.settings_changed = true;
        if (id.rfind("display.", 0) == 0) req.display_changed = true;
    };
    auto cycle = [&](const Row& r, int dir) {
        if (r.kind != Row::Kind::Setting) return;
        const SettingDef* d = find_setting(r.id);
        if (!d) return;
        if (d->kind == SettingKind::Text) {
            const auto it = ctx.choices.find(r.id);
            if (it == ctx.choices.end() || it->second.empty()) return;
            const auto& c = it->second;
            auto at = std::find(c.begin(), c.end(), settings_.get(r.id));
            const i64 n = static_cast<i64>(c.size());
            i64 i = at == c.end() ? 0 : (at - c.begin()) + dir;
            i = (i % n + n) % n;
            settings_.set(r.id, c[static_cast<usize>(i)]);
        } else {
            settings_.cycle(r.id, dir);
        }
        changed(r.id);
    };
    auto activate = [&](const Row& r, int slot) {
        if (r.kind == Row::Kind::Setting) cycle(r, +1);
        else if (r.kind == Row::Kind::Binding) {
            rebinding_ = true;
            rebind_slot_ = slot;
        } else {
            settings_.reset_group(group);
            if (group == "controls") {
                bindings_.reset();
                bindings_.store(settings_);
            }
            changed(group + ".");
            status(std::string(group_label(group)) + " settings reset to their defaults.");
        }
    };

    // ---- input
    if (rebinding_) {
        const Row& r = rows[static_cast<usize>(row_)];
        if (has(in, "Escape")) rebinding_ = false;
        else if (has(in, "Backspace")) {
            bindings_.clear(r.action, rebind_slot_);
            rebinding_ = false;
        } else if (!in.pressed.empty()) {
            const std::string input = in.pressed.front();
            const auto lost = bindings_.bind(r.action, rebind_slot_, input);
            rebinding_ = false;
            if (!lost.empty()) status(input + " was taken from: " + action_info(lost.front()).label);
        }
        if (!rebinding_) {
            bindings_.store(settings_);
            req.settings_changed = true;
        }
    } else {
        if (has(in, "Escape")) {
            screen_ = settings_return_;
            return;
        }
        if (has(in, "Up")) row_ = (row_ + nr - 1) % nr;
        if (has(in, "Down")) row_ = (row_ + 1) % nr;
        if (has(in, "Tab") || has(in, "PageDown")) group_ = (group_ + 1) % ng, row_ = 0, scroll_ = 0;
        if (has(in, "PageUp")) group_ = (group_ + ng - 1) % ng, row_ = 0, scroll_ = 0;
        const Row& r = rows[static_cast<usize>(std::clamp(row_, 0, nr - 1))];
        if (has(in, "Left")) cycle(r, -1);
        if (has(in, "Right")) cycle(r, +1);
        if (has(in, "Return") || has(in, "Keypad Enter")) activate(r, 0);
    }

    // ---- layout: tabs down the left, rows on the right
    const float pad = g;
    const float tab_w = g * 16, tab_h = g * 2.2f;
    out.text(pad, pad, "Settings", pal::kTeal, s * 2);
    const float top = pad * 2 + g * 2;
    for (int i = 0; i < ng; ++i) {
        const Rect r{pad, top + static_cast<float>(i) * (tab_h + g * 0.4f), tab_w, tab_h};
        const bool sel = i == group_;
        if (r.contains(in.mouse_x, in.mouse_y) && in.left_click && !rebinding_) {
            group_ = i;
            row_ = 0;
            scroll_ = 0;
        }
        out.fill(r, sel ? pal::kPanelHi : pal::kPanel);
        out.outline(r, sel ? pal::kAmber : pal::kLine);
        out.text(r.x + g * 0.8f, r.y + (tab_h - g) / 2, group_label(groups[static_cast<usize>(i)]),
                 sel ? pal::kAmber : pal::kText, s);
    }

    const float lx = pad * 2 + tab_w, lw = w - lx - pad;
    const float row_h = g * 2.0f;
    const float list_top = top, list_bottom = h - g * 5;
    const int visible = std::max(1, static_cast<int>((list_bottom - list_top) / row_h));
    scroll_ -= in.wheel * 3;
    // keep the selected row in view
    if (row_ < static_cast<int>(scroll_)) scroll_ = static_cast<float>(row_);
    if (row_ >= static_cast<int>(scroll_) + visible) scroll_ = static_cast<float>(row_ - visible + 1);
    scroll_ = std::clamp(scroll_, 0.0f, static_cast<float>(std::max(0, nr - visible)));
    const int first = static_cast<int>(scroll_);

    const float value_x = lx + lw * 0.55f;
    for (int i = first; i < std::min(nr, first + visible); ++i) {
        const Row& r = rows[static_cast<usize>(i)];
        const Rect rr{lx, list_top + static_cast<float>(i - first) * row_h, lw, row_h - 2};
        const bool hover = rr.contains(in.mouse_x, in.mouse_y);
        if (hover && !rebinding_ && (in.left_click || in.right_click)) {
            row_ = i;
            if (r.kind == Row::Kind::Binding) {
                const int slot = in.mouse_x >= value_x + (lw * 0.45f) / 2 ? 1 : 0;
                if (in.left_click) activate(r, slot);
            } else if (in.left_click) {
                activate(r, 0);
            } else {
                cycle(r, -1);
            }
        }
        const bool sel = i == row_;
        out.fill(rr, sel ? pal::kPanelHi : pal::kPanel);
        if (sel) out.outline(rr, pal::kAmber);
        const float ty = rr.y + (rr.h - g) / 2;
        const Colour tc = sel ? pal::kAmber : pal::kText;
        switch (r.kind) {
        case Row::Kind::Setting: {
            const SettingDef* d = find_setting(r.id);
            out.text(rr.x + g, ty, d->label, tc, s);
            std::string v = settings_.get(r.id) + d->unit;
            const bool editable = d->kind != SettingKind::Text || ctx.choices.count(r.id);
            out.text(value_x, ty, editable ? "< " + v + " >" : v, editable ? pal::kTeal : pal::kDim, s);
            break;
        }
        case Row::Kind::Binding: {
            const ActionInfo& a = action_info(r.action);
            out.text(rr.x + g, ty, std::string(a.group) + ": " + a.label, tc, s);
            if (rebinding_ && sel) {
                out.text(value_x, ty, std::string("press an input for slot ") + (rebind_slot_ ? "2" : "1") +
                                          "  (Esc cancels, Backspace clears)",
                         pal::kAmber, s);
            } else {
                out.text(value_x, ty, bound_text(bindings_.inputs(r.action)), pal::kTeal, s);
            }
            break;
        }
        case Row::Kind::Reset: out.text(rr.x + g, ty, "Reset this page to its defaults", tc, s); break;
        }
    }

    const std::string hint = rebinding_ ? "Press the key or mouse button to bind."
                                        : "Up/Down choose   Left/Right change   Enter set or rebind   "
                                          "Tab next page   Esc back";
    out.text(pad, h - g * 2.5f, hint, pal::kDim, s * 0.85f);
    if (!ctx.renderer.empty()) out.text_right(w - pad, pad, "graphics: " + ctx.renderer, pal::kDim, s * 0.75f);
}

// ---------------------------------------------------------------- the game

void Interface::run_world(const UiInput& in) {
    if (!session_) return;
    if (session_->jumping()) {
        sim::Event stop{};
        stop.region = -2;
        const bool ended =
            session_->continue_jump(400, stops_from(settings_.get("gameplay.jump_stops_on")), &stop);
        if (ended && stop.region != -2) status("Jump stopped at " + format_game_time(stop.time) + ": " + stop.text);
        else if (ended) status("Jump finished: " + format_game_time(session_->world().time()));
    } else {
        session_->tick(clock_.advance(in.real_ms));
    }
    const std::string pause_on = settings_.get("gameplay.pause_on");
    for (auto& e : session_->take_events()) {
        const bool pause = (pause_on == "everything" && e.kind != sim::EventKind::Notice) ||
                           (pause_on == "critical" && e.kind == sim::EventKind::Critical);
        if (pause && !clock_.paused()) {
            clock_.set_paused(true);
            status("Paused: " + e.text);
        }
        recent_.push_front(std::move(e));
        if (recent_.size() > 12) recent_.pop_back();
    }
}

void Interface::game_actions(const UiInput& in, UiRequests& req) {
    for (const std::string& name : in.pressed) {
        for (Action a : bindings_.actions_for(name)) {
            switch (a) {
            case Action::Pause: clock_.toggle_pause(); break;
            case Action::Slower: clock_.slower(); break;
            case Action::Faster: clock_.faster(); break;
            case Action::SpeedNormal: clock_.set_speed_index(0), clock_.set_paused(false); break;
            case Action::Jump:
                if (!session_->jumping()) jump_open_ = true, jump_row_ = 0, jump_typed_.clear();
                break;
            case Action::QuickSave: req.quick_save = true; break;
            case Action::QuickLoad: req.quick_load = true; break;
            case Action::View1: set_layer(view::Layer::Surface); break;
            case Action::View4: set_layer(view::Layer::Geology); break;
            case Action::View5: set_layer(view::Layer::Heat); break;
            case Action::View11: set_layer(view::Layer::Provenance); break;
            case Action::Views:
                set_layer(static_cast<view::Layer>((static_cast<int>(layer_) + 1) % static_cast<int>(view::Layer::Count)));
                break;
            case Action::View2:
            case Action::CutAway:
                if (geology_) cut_away_ = !cut_away_;
                else set_layer(view::Layer::Geology); // (says why not)
                break;
            case Action::FirstCentre:
                if (centre_open_) centre_open_ = false;
                else go_to_first_centre();
                break;
            case Action::PitPlan:
                if (centre_) pit_plan_ = !pit_plan_;
                break;
            case Action::Proposals: card_open_ = !card_open_; break;
            case Action::Flows: flows_open_ = !flows_open_; break;
            case Action::People: people_open_ = !people_open_; break;
            case Action::MasterPlan:
            case Action::View10: plan_open_ = !plan_open_; break;
            case Action::Architecture: arch_open_ = !arch_open_; break;
            case Action::Meeting: meeting_open_ = !meeting_open_; break;
            case Action::World: world_open_ = !world_open_; break;
            case Action::Research: research_open_ = !research_open_; break;
            case Action::Ledger:
                score_open_ = !score_open_;
                lapse_at_ = -1;
                break;
            case Action::Tutorial: tutorial_open_ = !tutorial_open_; break;
            case Action::Menu:
                if (cut_away_) {
                    cut_away_ = false;
                } else if (card_open_) {
                    card_open_ = false;
                } else if (flows_open_) {
                    flows_open_ = false;
                } else if (people_open_) {
                    people_open_ = false;
                } else if (score_open_) {
                    score_open_ = false;
                } else if (meeting_open_) {
                    meeting_open_ = false;
                } else if (world_open_) {
                    world_open_ = false;
                } else if (research_open_) {
                    research_open_ = false;
                } else if (arch_open_) {
                    arch_open_ = false;
                } else if (plan_open_) {
                    plan_open_ = false;
                } else if (centre_open_) {
                    centre_open_ = false;
                } else if (selected_ != planet::kNoCell) {
                    selected_ = planet::kNoCell;
                } else if (session_->jumping()) {
                    session_->cancel_jump();
                    status("Jump cancelled at " + format_game_time(session_->world().time()));
                } else {
                    show(Screen::MainMenu);
                }
                break;
            default:
                if (a >= Action::Speed1 && a <= Action::Speed9) {
                    clock_.set_speed_index(static_cast<int>(a) - static_cast<int>(Action::Speed1) + 1);
                    clock_.set_paused(false);
                }
                break;
            }
        }
    }
}

void Interface::jump_panel(const UiInput& in, float w, float h, DrawList& out) {
    const float s = text_scale();
    const float g = DrawList::kGlyph * s;
    const auto& presets = sim::Jump::presets();
    const int n = static_cast<int>(presets.size()) + 1; // + the typed amount
    jump_row_ = std::clamp(jump_row_, 0, n - 1);

    for (const std::string& name : in.pressed) {
        if (name.size() == 1 && name[0] >= '0' && name[0] <= '9' && jump_typed_.size() < 10) {
            jump_typed_ += name;
            jump_row_ = n - 1;
        }
    }
    if (has(in, "Backspace") && !jump_typed_.empty()) jump_typed_.pop_back();
    if (has(in, "Up")) jump_row_ = (jump_row_ + n - 1) % n;
    if (has(in, "Down")) jump_row_ = (jump_row_ + 1) % n;
    bool go = has(in, "Return") || has(in, "Keypad Enter");
    if (has(in, "Escape")) {
        jump_open_ = false;
        return;
    }

    const float pw = g * 30, rh = g * 2;
    const float ph = rh * static_cast<float>(n + 2);
    const Rect panel{(w - pw) / 2, (h - ph) / 2, pw, ph};
    out.fill(panel, pal::kPanel);
    out.outline(panel, pal::kTeal);
    out.text(panel.x + g, panel.y + g * 0.6f, "Jump forward by", pal::kTeal, s);
    for (int i = 0; i < n; ++i) {
        const Rect r{panel.x + g, panel.y + rh * static_cast<float>(i + 1), pw - g * 2, rh - 2};
        if (r.contains(in.mouse_x, in.mouse_y) && (in.mouse_moved || in.left_click)) {
            jump_row_ = i;
            if (in.left_click) go = true;
        }
        const bool sel = i == jump_row_;
        if (sel) out.fill(r, pal::kPanelHi);
        const std::string label =
            i < n - 1 ? format_duration(presets[static_cast<usize>(i)])
                      : "Type an amount: " + (jump_typed_.empty() ? std::string("_") : jump_typed_) + " years";
        out.text(r.x + g * 0.5f, r.y + (rh - g) / 2, label, sel ? pal::kAmber : pal::kText, s);
    }
    out.text(panel.x + g, panel.y + ph - rh * 0.8f, "Enter to jump, Esc to close", pal::kDim, s * 0.8f);

    if (go) {
        GameSeconds amount = 0;
        if (jump_row_ < n - 1) amount = presets[static_cast<usize>(jump_row_)];
        else if (const auto y = parse_i64(jump_typed_); y && *y > 0 && *y <= 2000000000) amount = *y * kYear;
        if (amount > 0) {
            session_->start_jump(amount);
            jump_open_ = false;
        }
    }
}

void Interface::game_screen(const UiInput& in, float w, float h, DrawList& out, UiRequests& req) {
    if (!session_) {
        show(Screen::MainMenu);
        return;
    }
    // The jump panel takes the keys while it is open; it is drawn last, over everything else. A panel
    // opened this frame sees no input until the next, so the key that opened it does nothing more.
    const bool panel_was_open = jump_open_;
    if (!panel_was_open) game_actions(in, req);
    if (screen_ != Screen::Game) return;
    run_world(in);

    const float s = text_scale();
    const float g = DrawList::kGlyph * s;
    const sim::World& world = session_->world();

    // top bar: the date, the speed, the people
    const Rect bar{0, 0, w, g * 2.6f};
    out.fill(bar, pal::kPanel);
    out.text(g, g * 0.8f, format_game_time(world.time()), pal::kText, s);
    std::string speed = session_->jumping() ? "JUMPING"
                        : clock_.paused()   ? "PAUSED"
                                            : speed_label(clock_.speed());
    out.text(g * 22, g * 0.8f, speed, clock_.paused() ? pal::kAlarm : pal::kAmber, s);
    out.text_right(w - g, g * 0.8f,
                   "people: " + group_thousands(world.total_population()) + "   dividend: " +
                       std::to_string(sim::planet_dividend(world).total(world.weights())),
                   pal::kTeal, s);

    // the views (§9.6), under the top bar
    const float views_end = draw_view_bar(in, g, bar.h + g * 0.3f, out);

    // the world's seed and state, small, under the top bar (for checking replays by eye), where there is room
    const std::string seed_line = "seed " + hex_u64(world.seed().value) + "   state " + hex_u64(world.state_hash());
    if (w - g - DrawList::text_width(seed_line, s * 0.6f) > views_end + g)
        out.text_right(w - g, bar.h + g * 0.4f, seed_line, faded(pal::kDim, 0.8f), s * 0.6f);

    panels_.clear();
    // the tutorial at the top right (step 9), and under it the events, newest first (where the proposal
    // card goes, when it is open)
    float y = bar.h + g * 1.8f;
    if (const float below = draw_tutorial(in, w, h, out); below > 0) y = below + g * 1.2f;
    if (!card_open_) {
    const float ew = std::min(g * 44, w * 0.45f);
    // as many as fit above the readout, newest first
    const Rect room = panel_room(w, h);
    const float fit = std::floor((room.y + room.h - y - g * 1.2f) / (g * 1.4f));
    const usize shown = std::min(recent_.size(), static_cast<usize>(std::max(0.0f, fit)));
    const float eh = g * (2.2f + 1.4f * static_cast<float>(std::max<usize>(shown, 1)));
    if (fit >= 1) {
    out.fill({w - ew - g, y - g * 0.5f, ew, eh}, faded(pal::kPanel, 0.75f));
    out.text(w - ew, y, "Events", pal::kTeal, s);
    if (recent_.empty()) out.text(w - ew, y + g * 1.4f, "Nothing yet.", pal::kDim, s * 0.75f);
    for (usize k = 0; k < shown; ++k) {
        const sim::Event& e = recent_[k];
        y += g * 1.4f;
        const Colour c = e.kind == sim::EventKind::Critical ? pal::kAlarm
                         : e.kind == sim::EventKind::Warning ? pal::kAmber
                                                             : pal::kText;
        // cut to the panel: the whole of it is in the log, and in the line along the bottom when it happens
        std::string line = format_game_time(e.time) + "  " + e.text;
        if (DrawList::text_width(line, s * 0.75f) > ew - g * 0.5f) {
            while (!line.empty() && DrawList::text_width(line + "...", s * 0.75f) > ew - g * 0.5f) {
                // a whole character at a time
                while (!line.empty() && (static_cast<unsigned char>(line.back()) & 0xC0) == 0x80) line.pop_back();
                if (!line.empty()) line.pop_back();
            }
            line += "...";
        }
        out.text(w - ew, y, line, c, s * 0.75f);
    }
    }
    }

    draw_centre_label(scene_.frame(w, h), out);
    draw_rings(scene_.frame(w, h), out);
    // the ending opens the scoreboard, once (step 13)
    if (session_ && session_->world().ending() != sim::Ending::None && !ending_shown_) {
        ending_shown_ = true;
        score_open_ = true;
        lapse_at_ = -1;
        status(std::string("The game is over: ") + sim::ending_name(session_->world().ending()));
    }
    left_panel_ = debating() ? draw_site_debate(in, w, h, out) : draw_first_centre(in, w, h, out);
    if (const float right = draw_flows(in, left_panel_ > 0 ? left_panel_ + g * 0.6f : g, w, h, out); right > 0) left_panel_ = right;
    if (const float right = draw_people(in, left_panel_ > 0 ? left_panel_ + g * 0.6f : g, w, h, out); right > 0) left_panel_ = right;
    if (const float right = draw_master_plan(in, left_panel_ > 0 ? left_panel_ + g * 0.6f : g, w, h, out); right > 0) left_panel_ = right;
    if (const float right = draw_architecture(in, left_panel_ > 0 ? left_panel_ + g * 0.6f : g, w, h, out); right > 0) left_panel_ = right;
    if (const float right = draw_meeting(in, left_panel_ > 0 ? left_panel_ + g * 0.6f : g, w, h, out); right > 0) left_panel_ = right;
    if (const float right = draw_world(in, left_panel_ > 0 ? left_panel_ + g * 0.6f : g, w, h, out); right > 0) left_panel_ = right;
    if (const float right = draw_research(in, left_panel_ > 0 ? left_panel_ + g * 0.6f : g, w, h, out); right > 0) left_panel_ = right;
    if (const float right = draw_scoreboard(in, left_panel_ > 0 ? left_panel_ + g * 0.6f : g, w, h, out); right > 0) left_panel_ = right;
    draw_globe_hud(in, w, h, out);
    draw_cut_away(in, w, h, out);
    draw_legend(w, h, out);
    draw_proposal_card(panel_was_open ? UiInput{} : in, w, h, out);
    out.fill({0, h - g * 1.8f, w, g * 1.8f}, faded(pal::kPanel, 0.85f));
    {
        // the keys, as many as fit, the most needed first
        static const char* kHints[] = {"Space pause", "0-9 speed",  "J jump",     "G First Centre", "P proposals",
                                       "B flows",     "H people",   "M plan",     "K buildings", "U meeting", "I world", "Y research", "L scoreboard", "T tutorial",     "Esc menu",
                                       "Drag turn",   "Wheel zoom", "WASD move",  "Home globe",     "V views",
                                       "C cut-away",  "F5 save"};
        std::string line;
        for (const char* k : kHints) {
            const std::string next = line.empty() ? std::string(k) : line + "  " + k;
            if (DrawList::text_width(next, s * 0.7f) > w - g * 2) break;
            line = next;
        }
        out.text(g, h - g * 1.4f, line, pal::kDim, s * 0.7f);
    }

    if (jump_open_) {
        UiInput quiet;
        quiet.mouse_x = in.mouse_x;
        quiet.mouse_y = in.mouse_y;
        jump_panel(panel_was_open ? in : quiet, w, h, out);
    }

    // a jump under way: drawn last, on a box of its own, so it shows over every panel and the tutorial
    if (const sim::Jump* j = session_->jump()) {
        const Rect track{w * 0.25f, h * 0.55f, w * 0.5f, g * 1.2f};
        const Rect box{track.x - g, track.y - g, track.w + g * 2, track.h + g * 4};
        out.fill(box, pal::kPanel);
        out.outline(box, pal::kTeal);
        out.outline(track, pal::kLine);
        const float f = static_cast<float>(static_cast<double>(j->done()) / static_cast<double>(j->requested()));
        out.fill({track.x, track.y, track.w * f, track.h}, pal::kTeal);
        out.text_centred({0, track.y + g * 2, w, g},
                         "Jumping " + format_duration(j->requested()) + "   Esc cancels", pal::kText, s);
    }
}

} // namespace ucbid::ui
