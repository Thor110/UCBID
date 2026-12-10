// ui: the screens: main menu, settings, and the game's own screen (DESIGN.md §17, §18).
//
// The screens know nothing of SDL. Each frame the game hands them what the player did (UiInput: the
// mouse, and the inputs pressed, by name), and they fill a DrawList and say what the game should do
// (UiRequests: save the settings, change the window, quit...). Behind the panels they ask for a scene
// (view::Scene): the globe, its camera and the Sun, which the game's renderer draws first.
#pragma once

#include "civic/proposal.hpp"
#include "gen/geology.hpp"
#include "gen/pit.hpp"
#include "gen/architecture.hpp"
#include "gen/track.hpp"
#include "planet/earth.hpp"
#include "planet/grid.hpp"
#include "record/replay.hpp"
#include "ui/bindings.hpp"
#include "ui/draw.hpp"
#include "view/scene.hpp"

#include <deque>
#include <map>
#include <optional>

namespace ucbid::ui {

class Panel;

struct UiInput {
    float mouse_x = 0, mouse_y = 0;
    bool mouse_moved = false; // the pointer moved this frame: only then does hovering change a selection
    bool left_click = false;  // pressed this frame
    bool right_click = false; // pressed this frame
    float wheel = 0;          // notches, up positive
    std::vector<std::string> pressed; // inputs pressed this frame, by name (keys and mouse buttons)
    std::vector<std::string> held;    // inputs held down now, by name (keys and mouse buttons)
    bool double_click = false;        // the left button, twice quickly, this frame
    i64 real_ms = 0;                  // real time since the last frame
};

struct UiRequests {
    bool quit = false;
    bool settings_changed = false; // write the settings file
    bool display_changed = false;  // apply the display settings to the window
    bool new_game = false;
    bool new_planet = false; // a new game on a random planet (roadmap 15)
    bool quick_save = false;
    bool quick_load = false;
    bool screenshot = false;
};

struct UiContext {
    std::map<std::string, std::vector<std::string>> choices; // runtime choices for text settings
    std::string version;
    std::string renderer; // the graphics driver in use, shown on the settings screen
};

// What the start shows while the Earth loads (the app fills it in; the interface draws it).
struct LoadingView {
    std::vector<std::string> steps; // in order
    int step = 0;                   // the one under way; steps.size() when all are done
    double seconds = 0;             // since loading began
    double step_seconds = 0;        // since the step under way began
    bool debug_build = false;       // a note that a Debug build loads and draws more slowly
};

class Interface {
public:
    enum class Screen { MainMenu, Settings, Game };

    Interface(Settings& settings, Bindings& bindings);

    void set_session(record::Session* session);
    record::Session* session() const { return session_; }
    sim::Clock& clock() { return clock_; }

    Screen screen() const { return screen_; }
    void show(Screen s);
    // A line shown at the foot of the screen for a few seconds ("Saved.", "Could not load: ...").
    void status(const std::string& text);

    // True while the settings screen waits for a key to bind: send every input, even ones bound.
    bool capturing() const { return rebinding_; }
    // Pixels per font pixel, from the interface scale and text size, fitted to the window unless the
    // settings say not (as made for 1920 x 1080), in eighths, and never below 1.
    float text_scale() const;
    // Where the panels may go: the screen between the top bars and the readout along the bottom.
    Rect panel_room(float w, float h) const;

    // The globe (roadmap step 3). The grid is the game's, for picking cells under the cursor; the scene
    // is what the renderer draws behind this frame's panels.
    void set_grid(const planet::Grid* grid) { grid_ = grid; }
    // The Earth anchor (step 4), or a random planet's surface made in its format (roadmap 15), for the
    // names and heights of the places under the cursor; may be null.
    void set_earth(const planet::EarthMap* earth);
    // The world's geological columns (step 5), for the views beneath the surface, the selected cell's
    // column and the cut-away; may be null (no anchor).
    void set_geology(const gen::Geology* geology);
    // The First Centre (step 6): its site, column and pit, once the geology is set; null without.
    const gen::FirstCentre* first_centre() const { return centre_ ? &*centre_ : nullptr; }
    i32 pit_dug_dm() const { return pit_dug_dm_; }
    view::Layer layer() const { return layer_; }
    void set_layer(view::Layer layer);
    bool cut_away() const { return cut_away_; }
    const view::Scene& scene() const { return scene_; }
    view::GlobeCamera& camera() { return game_camera_; }
    // The opening (§18.4): the Earth turning out of the dark into the emblem's gear, which stays until
    // a key or a click; then it fades into the menu (a second key goes straight there).
    void start_opening();
    void leave_opening();
    // The screen shown while the Earth loads, before the opening.
    void loading_screen(const LoadingView& view, float width, float height, DrawList& out);
    bool opening() const { return intro_ms_ >= 0; }
    bool opening_waits() const { return intro_ms_ >= 0 && !intro_leaving_; }
    planet::CellId selected() const { return selected_; }
    // The seed of the stand-in planet shown on the menu when the Earth anchor is missing.
    static constexpr u64 kShowcaseSeed = 0x0E4A7F2126ull;

    void frame(const UiInput& in, const UiContext& ctx, float width, float height, DrawList& out,
               UiRequests& req);

private:
    void main_menu(const UiInput& in, float w, float h, DrawList& out, UiRequests& req);
    void settings_screen(const UiInput& in, const UiContext& ctx, float w, float h, DrawList& out,
                         UiRequests& req);
    void game_screen(const UiInput& in, float w, float h, DrawList& out, UiRequests& req);
    void game_actions(const UiInput& in, UiRequests& req);
    void jump_panel(const UiInput& in, float w, float h, DrawList& out);
    void run_world(const UiInput& in);
    void draw_status(float w, float h, DrawList& out);
    void update_scene(const UiInput& in, float w, float h);
    void globe_controls(const UiInput& in, float w, float h);
    void draw_opening(float w, float h, DrawList& out);
    void draw_globe_hud(const UiInput& in, float w, float h, DrawList& out);
    // the views beneath the surface (geology_ui.cpp)
    float draw_view_bar(const UiInput& in, float x, float y, DrawList& out); // its right edge
    void draw_legend(float w, float h, DrawList& out);
    void draw_cut_away(const UiInput& in, float w, float h, DrawList& out);
    std::vector<std::string> geology_lines(u32 anchor_index);
    const gen::Column* column_of(u32 anchor_index);
    // the First Centre (centre_ui.cpp)
    void update_pit();
    void go_to_first_centre();
    float draw_first_centre(const UiInput& in, float w, float h, DrawList& out); // its right edge, or 0
    void draw_centre_label(const view::Frame& f, DrawList& out) const;
    std::vector<std::string> pit_lines_at(planet::CellId cell) const;
    const civic::PitFacts& draft_facts(); // the AI's figures for the draft, worked out once per draft
    civic::PitDraft shown_pit() const;   // the pit drawn: the draft for the plan, else the deepest approved
    u32 propose_draft();                  // puts the draft to the committees; its id, or 0
    u32 propose_work(civic::Work kind);   // and another work (step 8)
    // the stocks and flows (flows_ui.cpp)
    float draw_flows(const UiInput& in, float x, float w, float h, DrawList& out); // its right edge, or 0
    // the people and the dividend (people_ui.cpp, step 10)
    float draw_people(const UiInput& in, float x, float w, float h, DrawList& out); // its right edge, or 0
    // the master plan: the OLAP grid and the ring lines (plan_ui.cpp, step 11)
    void draw_programme(Panel& p, const sim::World& world);
    float draw_master_plan(const UiInput& in, float x, float w, float h, DrawList& out); // its right edge, or 0
    void draw_rings(const view::Frame& f, DrawList& out) const;
    float draw_architecture(const UiInput& in, float x, float w, float h, DrawList& out); // its right edge, or 0
    float draw_scoreboard(const UiInput& in, float x, float w, float h, DrawList& out);   // its right edge, or 0
    float draw_meeting(const UiInput& in, float x, float w, float h, DrawList& out);      // its right edge, or 0
    float draw_world(const UiInput& in, float x, float w, float h, DrawList& out);        // its right edge, or 0
    float draw_research(const UiInput& in, float x, float w, float h, DrawList& out);     // its right edge, or 0
    const gen::Building& building_shown();
    const gen::Track* track(u8 arc, u8 from); // worked out once, from the Earth anchor; null without it
    u32 propose_line(u8 arc, u8 from);
    // the opening debate, where the First Centre starts (site_ui.cpp, step 9)
    bool debating() const; // a new game whose site is not yet chosen
    float draw_site_debate(const UiInput& in, float w, float h, DrawList& out); // its right edge, or 0
    const std::string& site_rock(u8 site); // the rock beneath a site, from the geology, in a line
    void choose_site(u8 site);
    // the tutorial (tutorial_ui.cpp, step 9)
    float draw_tutorial(const UiInput& in, float w, float h, DrawList& out); // its bottom, or 0
    // the proposal card (proposal_ui.cpp)
    void draw_proposal_card(const UiInput& in, float w, float h, DrawList& out);
    void adopt_counter(u32 id, const civic::PitDraft& counter);
    int pick_resolution() const;

    struct Row {
        enum class Kind { Setting, Binding, Reset } kind;
        std::string id; // setting id
        Action action = Action::Count;
    };
    std::vector<Row> rows_for(const std::string& group) const;

    Settings& settings_;
    Bindings& bindings_;
    record::Session* session_ = nullptr;
    sim::Clock clock_;
    Screen screen_ = Screen::MainMenu;
    Screen settings_return_ = Screen::MainMenu;

    int menu_row_ = 0;
    int group_ = 0;
    int row_ = 0;
    float scroll_ = 0;
    bool rebinding_ = false;
    int rebind_slot_ = 0;

    bool jump_open_ = false;
    int jump_row_ = 0;
    std::string jump_typed_; // years typed in

    // the globe
    const planet::Grid* grid_ = nullptr;
    const planet::EarthMap* earth_ = nullptr;
    view::Scene scene_;
    view::GlobeCamera game_camera_;
    view::GlobeCamera menu_camera_;
    double menu_seconds_ = 0; // the menu's own clock: its day and night pass in about forty seconds
    i64 intro_ms_ = -1;       // the opening's time, or -1 when it isn't playing
    bool intro_leaving_ = false; // asked to leave for the menu
    i64 hold_ms_ = 0;            // how long it has waited at the hold
    float menu_alpha() const;    // the menu's fade, in as the opening leaves
    bool dragging_ = false, orbiting_ = false, moved_while_down_ = false;
    view::V3 grabbed_;
    float press_x_ = 0, press_y_ = 0, last_x_ = 0, last_y_ = 0;
    planet::CellId hover_ = planet::kNoCell, selected_ = planet::kNoCell;
    std::optional<view::V3> cursor_on_globe_;

    // the views beneath the surface
    const gen::Geology* geology_ = nullptr;
    view::Layer layer_ = view::Layer::Surface;
    bool cut_away_ = false;
    bool cut_deep_ = false; // the cut-away down to the mantle, not just past the deepest buildable level
    std::optional<std::pair<u32, gen::Column>> column_; // the last column asked for, by anchor index
    struct Section {
        const gen::Geology* geology = nullptr;
        planet::CellId centre = planet::kNoCell;
        i32 span_km = 0;
        view::V3 c, east; // the section's centre and its direction, on the unit sphere
        std::vector<u32> index;          // the anchor cells along it, west to east
        std::vector<gen::Column> columns;
    };
    Section section_;

    // the First Centre (roadmap step 6)
    std::optional<gen::FirstCentre> centre_;
    bool centre_tried_ = false;
    bool centre_open_ = false; // its panel
    bool pit_plan_ = false;    // the pit shown as designed, not as dug
    i64 pit_tonnes_ = -1;      // dug so far (or the design's, for the plan)
    i32 pit_dug_dm_ = 0;
    civic::PitDraft draft_;                 // the pit being drafted (step 7)
    civic::PitFacts draft_facts_;
    std::optional<civic::PitDraft> facts_for_, design_for_;
    gen::PitDesign pit_design_;             // the design of the pit shown
    bool card_open_ = false;                // the proposal card
    u32 card_id_ = 0;                       // the proposal it shows; 0: the newest
    bool card_full_ = false;                // every team's assessment in full, not only the objections
    bool flows_open_ = false;               // the stocks and flows (B)
    bool people_open_ = false;              // the people and the dividend (H)
    bool plan_open_ = false;                // the master plan (M)
    std::map<u16, gen::Track> tracks_;      // the ring lines' routes, by arc and the station bored from
    bool arch_open_ = false;                // architecture: the shape grammars (K)
    gen::BuildingKind arch_kind_ = gen::BuildingKind::Terrace;
    int arch_rock_ = 0;                     // the rock round it: strong, fair or weak
    int arch_lod_ = 1;                      // in detail, or the massing
    u64 arch_number_ = 0;                   // which of its kind: its seed's address
    std::optional<std::pair<u64, gen::Building>> arch_building_; // the one shown, by its key
    u64 people_from_ = 0;                   // the first of the people shown close up, by index
    planet::CellId people_cell_ = planet::kNoCell; // the place they were shown for
    bool tutorial_open_ = true;             // the tutorial (T)
    u8 site_shown_ = 0;                     // the site under discussion in the opening debate
    int horizon_pick_ = 0;                  // and the horizon chosen with it, of sim::horizon_presets()
    bool dismissal_ends_pick_ = false;      // and whether dismissal ends the game (step 14)
    bool meeting_open_ = false;             // the committees and the General Meeting (U, step 14)
    bool world_open_ = false;               // the world: its regions and their hazards (I)
    int world_region_ = 0;                  // the region it shows in full
    bool research_open_ = false;            // the research tree (Y)
    bool score_open_ = false;               // the scoreboard and the time-lapse (L)
    bool ending_shown_ = false;             // the ending has opened the scoreboard once
    i64 lapse_at_ = -1;                     // the snapshot shown, by index; -1: the latest
    bool lapse_playing_ = false;
    i64 lapse_ms_ = 0;                      // real time since the shown snapshot came up
    u8 centre_site_ = 0;                    // the site centre_ was worked out for
    std::map<u8, std::string> site_rock_;
    gen::Spoil pit_spoil_;
    std::shared_ptr<view::PitShape> pit_shape_;
    std::vector<Rect> panels_; // the panels drawn last frame: a click on one is not a click on the globe
    std::map<std::string, PanelState> panel_states_; // each panel's place and scroll, by name
    float view_w_ = 0, view_h_ = 0;                  // the window, as of this frame
    float left_panel_ = 0; // the right edge of the panels down the left, so the next one goes beside

    std::deque<sim::Event> recent_;
    std::string status_;
    i64 status_ms_ = 0;
};

} // namespace ucbid::ui
