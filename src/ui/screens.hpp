// ui: the screens: main menu, settings, and the game's own screen (DESIGN.md §17, §18).
//
// The screens know nothing of SDL. Each frame the game hands them what the player did (UiInput: the
// mouse, and the inputs pressed, by name), and they fill a DrawList and say what the game should do
// (UiRequests: save the settings, change the window, quit...). The globe and the views take over the
// game screen from roadmap step 3; the time controls and jumps already work on it.
#pragma once

#include "record/replay.hpp"
#include "ui/bindings.hpp"
#include "ui/draw.hpp"

#include <deque>
#include <map>

namespace ucbid::ui {

struct UiInput {
    float mouse_x = 0, mouse_y = 0;
    bool mouse_moved = false; // the pointer moved this frame: only then does hovering change a selection
    bool left_click = false;  // pressed this frame
    bool right_click = false; // pressed this frame
    float wheel = 0;          // notches, up positive
    std::vector<std::string> pressed; // inputs pressed this frame, by name (keys and mouse buttons)
    i64 real_ms = 0;                  // real time since the last frame
};

struct UiRequests {
    bool quit = false;
    bool settings_changed = false; // write the settings file
    bool display_changed = false;  // apply the display settings to the window
    bool new_game = false;
    bool quick_save = false;
    bool quick_load = false;
    bool screenshot = false;
};

struct UiContext {
    std::map<std::string, std::vector<std::string>> choices; // runtime choices for text settings
    std::string version;
    std::string renderer; // the graphics driver in use, shown on the settings screen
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
    // Pixels per font pixel, from the interface scale and text size.
    float text_scale() const;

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

    std::deque<sim::Event> recent_;
    std::string status_;
    i64 status_ms_ = 0;
};

} // namespace ucbid::ui
