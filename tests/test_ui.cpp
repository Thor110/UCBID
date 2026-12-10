#include "test.hpp"

#include "record/scenario.hpp"
#include "ui/screens.hpp"

using namespace ucbid;
using namespace ucbid::ui;

TEST("ui", "settings: defaults, the file and back") {
    Settings s;
    CHECK_EQ(s.get("display.window_mode"), std::string("borderless"));
    CHECK(!s.get_bool("meta.first_start_done"));
    CHECK(s.set("audio.music", "35"));
    CHECK(!s.set("audio.music", "101"));     // out of range
    CHECK(!s.set("display.window_mode", "x")); // not a choice
    CHECK(!s.set("nothing.here", "1"));
    std::vector<std::string> problems;
    const Settings t = Settings::parse(s.to_text(), &problems);
    CHECK(problems.empty());
    CHECK_EQ(t.to_text(), s.to_text());
    CHECK_EQ(t.get_int("audio.music"), i64{35});
}

TEST("ui", "settings: a hand-edited file keeps what it can") {
    std::vector<std::string> problems;
    const Settings s = Settings::parse("[audio]\nmusic = 40\nvolume_of_the_sea = 11\nmaster = loud\n"
                                       "nonsense line\n[DISPLAY]\nVsync = off\n",
                                       &problems);
    CHECK_EQ(s.get_int("audio.music"), i64{40});
    CHECK_EQ(s.get_int("audio.master"), i64{80}); // "loud" is not a number: the default stays
    CHECK_EQ(s.get("display.vsync"), std::string("off"));
    CHECK_EQ(problems.size(), usize{3});
}

TEST("ui", "settings: graphics presets and custom") {
    Settings s;
    CHECK(s.set("graphics.preset", "low"));
    CHECK_EQ(s.get("graphics.shadows"), std::string("off"));
    CHECK(s.set("graphics.shadows", "ultra"));
    CHECK_EQ(s.get("graphics.preset"), std::string("custom"));
    s.cycle("graphics.preset", 1); // custom -> low (wraps)
    CHECK_EQ(s.get("graphics.preset"), std::string("low"));
    s.cycle("audio.music", 1);
    CHECK_EQ(s.get_int("audio.music"), i64{75});
}

TEST("ui", "controls: defaults, rebinding, the file") {
    Bindings b;
    CHECK_EQ(b.inputs(Action::Pause)[0], std::string("Space"));
    CHECK_EQ(b.inputs(Action::SpeedNormal)[0], std::string("0"));
    CHECK_EQ(b.inputs(Action::Speed9)[0], std::string("9"));
    CHECK_EQ(b.inputs(Action::TiltUp)[0], std::string("Z"));
    CHECK(b.actions_for("Mouse Left").size() == 2); // turning the globe and selecting share it
    const auto lost = b.bind(Action::Jump, 0, "Space"); // Space is taken from pause
    CHECK_EQ(lost.size(), usize{1});
    CHECK(lost[0] == Action::Pause);
    CHECK(b.inputs(Action::Pause)[0].empty());
    b.bind(Action::Faster, 1, ","); // a key whose name is a comma survives the file
    Settings s;
    b.store(s);
    Bindings c;
    c.load(Settings::parse(s.to_text()));
    CHECK_EQ(c.inputs(Action::Jump)[0], std::string("Space"));
    CHECK_EQ(c.inputs(Action::Faster)[1], std::string(","));
    CHECK(c.inputs(Action::Pause)[0].empty());
    c.reset();
    CHECK_EQ(c.inputs(Action::Pause)[0], std::string("Space"));
}

namespace {
UiInput press(std::initializer_list<const char*> names) {
    UiInput in;
    in.real_ms = 16;
    for (const char* n : names) in.pressed.emplace_back(n);
    return in;
}
} // namespace

TEST("ui", "the screens: menu, settings, rebinding") {
    Settings s;
    Bindings b;
    Interface ui(s, b);
    UiContext ctx;
    DrawList dl;
    UiRequests req;
    ui.frame(press({}), ctx, 1920, 1080, dl, req);
    CHECK(!dl.commands().empty());
    ui.frame(press({"Down"}), ctx, 1920, 1080, dl, req); // New game on the Earth -> on a random planet
    ui.frame(press({"Down"}), ctx, 1920, 1080, dl, req); // -> Settings
    ui.frame(press({"Return"}), ctx, 1920, 1080, dl, req);
    CHECK(ui.screen() == Interface::Screen::Settings);
    // display page, first row: the screen number; Right raises it
    ui.frame(press({"Right"}), ctx, 1920, 1080, dl, req);
    CHECK_EQ(s.get_int("display.screen"), i64{1});
    CHECK(req.settings_changed && req.display_changed);
    // to the controls page (Tab x4), down past its five settings to the first binding: pause
    for (int i = 0; i < 4; ++i) ui.frame(press({"Tab"}), ctx, 1920, 1080, dl, req);
    for (int i = 0; i < 5; ++i) ui.frame(press({"Down"}), ctx, 1920, 1080, dl, req);
    ui.frame(press({"Return"}), ctx, 1920, 1080, dl, req);
    CHECK(ui.capturing());
    ui.frame(press({"P"}), ctx, 1920, 1080, dl, req); // P was "proposals": it moves to pause
    CHECK(!ui.capturing());
    CHECK_EQ(b.inputs(Action::Pause)[0], std::string("P"));
    CHECK(b.inputs(Action::Proposals)[0].empty());
    ui.frame(press({"Escape"}), ctx, 1920, 1080, dl, req);
    CHECK(ui.screen() == Interface::Screen::MainMenu);
}

TEST("ui", "the game screen: speeds, pause and a jump") {
    Settings s;
    Bindings b;
    Interface ui(s, b);
    record::Session session(Seed{5}, 16);
    ui.set_session(&session);
    ui.show(Interface::Screen::Game);
    UiContext ctx;
    DrawList dl;
    UiRequests req;
    ui.frame(press({"7"}), ctx, 1280, 720, dl, req);
    CHECK_EQ(ui.clock().speed(), i64{200});
    ui.frame(press({"0"}), ctx, 1280, 720, dl, req);
    CHECK_EQ(ui.clock().speed(), i64{1});
    ui.frame(press({"Space"}), ctx, 1280, 720, dl, req);
    CHECK(ui.clock().paused());
    ui.frame(press({"J"}), ctx, 1280, 720, dl, req); // the jump panel
    ui.frame(press({"Return"}), ctx, 1280, 720, dl, req); // the first preset: a year
    for (int i = 0; i < 100 && session.jumping(); ++i) ui.frame(press({}), ctx, 1280, 720, dl, req);
    CHECK(!session.jumping());
    CHECK(session.world().time() >= kYear);
    CHECK(session.log().entries.back().verb == record::Verb::Jump);
}

TEST("ui", "a resting pointer does not steal the keyboard's selection") {
    Settings s;
    Bindings b;
    Interface ui(s, b);
    UiContext ctx;
    DrawList dl;
    UiRequests req;
    // the pointer sits in the middle of the screen, over "New game", and never moves
    auto at_rest = [](std::initializer_list<const char*> names) {
        UiInput in = press(names);
        in.mouse_x = 960;
        in.mouse_y = 510; // inside the first button (from 46% of the height)
        return in;
    };
    ui.frame(at_rest({}), ctx, 1920, 1080, dl, req);
    ui.frame(at_rest({"Down"}), ctx, 1920, 1080, dl, req);
    ui.frame(at_rest({}), ctx, 1920, 1080, dl, req);
    ui.frame(at_rest({"Down"}), ctx, 1920, 1080, dl, req);
    ui.frame(at_rest({}), ctx, 1920, 1080, dl, req);
    ui.frame(at_rest({"Return"}), ctx, 1920, 1080, dl, req);
    CHECK(!req.new_game);
    CHECK(!req.new_planet);
    CHECK(ui.screen() == Interface::Screen::Settings);
}

TEST("ui", "the menu's second row starts a game on a random planet") {
    Settings s;
    Bindings b;
    Interface ui(s, b);
    UiContext ctx;
    DrawList dl;
    UiRequests req;
    ui.frame(press({}), ctx, 1920, 1080, dl, req);
    ui.frame(press({"Down"}), ctx, 1920, 1080, dl, req);
    ui.frame(press({"Return"}), ctx, 1920, 1080, dl, req);
    CHECK(req.new_planet);
    CHECK(!req.new_game);
}
