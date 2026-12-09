// ui: the controls (DESIGN.md §18.3).
//
// Every action has up to two inputs, rebindable. An input is named as text, the way the settings file
// and the settings screen show it: a key by SDL's name for it ("Space", "F5", "Keypad 1"), a mouse
// button as "Mouse Left", "Mouse Middle", "Mouse Right", "Mouse 4", "Mouse 5". This module knows
// nothing of SDL; the game turns SDL's events into these names.
#pragma once

#include "ui/settings.hpp"

#include <array>
#include <optional>
#include <span>
#include <string>

namespace ucbid::ui {

enum class Action {
    Pause, Slower, Faster, SpeedNormal,
    Speed1, Speed2, Speed3, Speed4, Speed5, Speed6, Speed7, Speed8, Speed9,
    Jump,
    MoveForward, MoveBack, MoveLeft, MoveRight, TurnLeft, TurnRight, TiltUp, TiltDown, ZoomIn, ZoomOut,
    Globe, Views,
    View1, View2, View3, View4, View5, View6, View7, View8, View9, View10, View11,
    CutAway, FirstCentre, PitPlan, Proposals, Flows, People, MasterPlan, Architecture, Meeting, World, Research, Tutorial, Ledger, DecisionLog, QuickSave, QuickLoad, Screenshot, Menu,
    // the mouse (§18.3): what each button does on the globe and close up
    TurnGlobe, OrbitCamera, Select, ContextMenu,
    Count
};

struct ActionInfo {
    Action action;
    const char* id;    // "pause": the key in the settings file ("bind.pause")
    const char* label; // "Pause / resume"
    const char* group; // the heading on the controls screen
    std::array<const char*, 2> defaults;
};

std::span<const ActionInfo> action_infos();
const ActionInfo& action_info(Action a);
std::optional<Action> action_by_id(const std::string& id);

class Bindings {
public:
    Bindings(); // the defaults

    const std::array<std::string, 2>& inputs(Action a) const { return map_[static_cast<usize>(a)]; }
    // The actions an input triggers (an input may be bound to more than one; the screens decide).
    std::vector<Action> actions_for(const std::string& input) const;

    // Binds `input` to slot 0 or 1 of `a`. Any other action holding the same input loses it, so one
    // key never does two things by surprise; the actions that lost it are returned.
    std::vector<Action> bind(Action a, int slot, const std::string& input);
    void clear(Action a, int slot);
    void reset();

    void load(const Settings& s); // from the settings' "controls.bind.*" lines
    void store(Settings& s) const;

private:
    std::array<std::array<std::string, 2>, static_cast<usize>(Action::Count)> map_;
};

} // namespace ucbid::ui
