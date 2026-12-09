#include "ui/bindings.hpp"

#include "core/text.hpp"

namespace ucbid::ui {

namespace {
using A = Action;
constexpr const char* kTime = "Time";
constexpr const char* kCamera = "Camera";
constexpr const char* kViews = "Views";
constexpr const char* kGame = "Game";
constexpr const char* kMouse = "Mouse";

constexpr ActionInfo kInfos[] = {
    {A::Pause, "pause", "Pause / resume", kTime, {"Space", ""}},
    {A::Slower, "slower", "Slower", kTime, {"-", ","}},
    {A::Faster, "faster", "Faster", kTime, {"=", "."}},
    {A::SpeedNormal, "speed_normal", "Normal speed (x1)", kTime, {"0", ""}},
    {A::Speed1, "speed_1", "Speed x2", kTime, {"1", ""}},
    {A::Speed2, "speed_2", "Speed x5", kTime, {"2", ""}},
    {A::Speed3, "speed_3", "Speed x10", kTime, {"3", ""}},
    {A::Speed4, "speed_4", "Speed x20", kTime, {"4", ""}},
    {A::Speed5, "speed_5", "Speed x50", kTime, {"5", ""}},
    {A::Speed6, "speed_6", "Speed x100", kTime, {"6", ""}},
    {A::Speed7, "speed_7", "Speed x200", kTime, {"7", ""}},
    {A::Speed8, "speed_8", "Speed x500", kTime, {"8", ""}},
    {A::Speed9, "speed_9", "Speed x1,000", kTime, {"9", ""}},
    {A::Jump, "jump", "Jump forward", kTime, {"J", ""}},
    {A::MoveForward, "move_forward", "Move forward", kCamera, {"W", "Up"}},
    {A::MoveBack, "move_back", "Move back", kCamera, {"S", "Down"}},
    {A::MoveLeft, "move_left", "Move left", kCamera, {"A", "Left"}},
    {A::MoveRight, "move_right", "Move right", kCamera, {"D", "Right"}},
    {A::TurnLeft, "turn_left", "Turn left", kCamera, {"Q", ""}},
    {A::TurnRight, "turn_right", "Turn right", kCamera, {"E", ""}},
    {A::TiltUp, "tilt_up", "Tilt up", kCamera, {"Z", ""}},
    {A::TiltDown, "tilt_down", "Tilt down", kCamera, {"X", ""}},
    {A::ZoomIn, "zoom_in", "Zoom in", kCamera, {"R", ""}},
    {A::ZoomOut, "zoom_out", "Zoom out", kCamera, {"F", ""}},
    {A::Globe, "globe", "Back out to the globe", kCamera, {"Home", ""}},
    {A::Views, "views", "The list of views", kViews, {"V", ""}},
    {A::View1, "view_1", "View: surface", kViews, {"F1", ""}},
    {A::View2, "view_2", "View: cut-away", kViews, {"F2", ""}},
    {A::View3, "view_3", "View: resources", kViews, {"F3", ""}},
    {A::View4, "view_4", "View: geology", kViews, {"F4", ""}},
    {A::View5, "view_5", "View: heat", kViews, {"F6", ""}},
    {A::View6, "view_6", "View: water", kViews, {"F7", ""}},
    {A::View7, "view_7", "View: hazards", kViews, {"F8", ""}},
    {A::View8, "view_8", "View: people", kViews, {"F10", ""}},
    {A::View9, "view_9", "View: transport", kViews, {"F11", ""}},
    {A::View10, "view_10", "View: master plan", kViews, {"", ""}},
    {A::View11, "view_11", "View: provenance", kViews, {"", ""}},
    {A::CutAway, "cut_away", "Cut-away", kGame, {"C", ""}},
    {A::FirstCentre, "first_centre", "The First Centre", kGame, {"G", ""}},
    {A::PitPlan, "pit_plan", "The pit: as dug, or as designed", kGame, {"N", ""}},
    {A::Proposals, "proposals", "Proposals and committees", kGame, {"P", ""}},
    {A::Flows, "flows", "Stocks and flows", kGame, {"B", ""}},
    {A::People, "people", "The people and the dividend", kGame, {"H", ""}},
    {A::MasterPlan, "master_plan", "The master plan: the OLAP grid and the ring lines", kGame, {"M", ""}},
    {A::Architecture, "architecture", "Architecture: the shape grammars", kGame, {"K", ""}},
    {A::Meeting, "meeting", "The committees and the General Meeting", kGame, {"U", ""}},
    {A::World, "world", "The world: its regions and their hazards", kGame, {"I", ""}},
    {A::Research, "research", "The research tree", kGame, {"Y", ""}},
    {A::Tutorial, "tutorial", "The tutorial", kGame, {"T", ""}},
    {A::Ledger, "ledger", "The orbit ledger and the scoreboard", kGame, {"L", ""}},
    {A::DecisionLog, "decision_log", "The decision log", kGame, {"O", ""}},
    {A::QuickSave, "quick_save", "Quick save", kGame, {"F5", ""}},
    {A::QuickLoad, "quick_load", "Quick load", kGame, {"F9", ""}},
    {A::Screenshot, "screenshot", "Screenshot", kGame, {"F12", ""}},
    {A::Menu, "menu", "The menu / back", kGame, {"Escape", ""}},
    {A::TurnGlobe, "turn_globe", "Turn the globe / pan (drag)", kMouse, {"Mouse Left", ""}},
    {A::OrbitCamera, "orbit_camera", "Turn and tilt the camera (drag)", kMouse, {"Mouse Middle", ""}},
    {A::Select, "select", "Select", kMouse, {"Mouse Left", ""}},
    {A::ContextMenu, "context_menu", "Context menu / cancel", kMouse, {"Mouse Right", ""}},
};
static_assert(std::size(kInfos) == static_cast<usize>(Action::Count), "every action needs its row");

// Actions that are meant to share an input: dragging and clicking the left button are told apart by
// movement, not by the button.
bool may_share(Action a, Action b) {
    auto pair = [&](Action x, Action y) { return (a == x && b == y) || (a == y && b == x); };
    return pair(Action::TurnGlobe, Action::Select);
}
} // namespace

std::span<const ActionInfo> action_infos() { return kInfos; }

const ActionInfo& action_info(Action a) { return kInfos[static_cast<usize>(a)]; }

std::optional<Action> action_by_id(const std::string& id) {
    for (const ActionInfo& i : kInfos)
        if (id == i.id) return i.action;
    return std::nullopt;
}

Bindings::Bindings() { reset(); }

void Bindings::reset() {
    for (const ActionInfo& i : kInfos) {
        map_[static_cast<usize>(i.action)][0] = i.defaults[0];
        map_[static_cast<usize>(i.action)][1] = i.defaults[1];
    }
}

std::vector<Action> Bindings::actions_for(const std::string& input) const {
    std::vector<Action> out;
    if (input.empty()) return out;
    for (usize a = 0; a < map_.size(); ++a)
        if (map_[a][0] == input || map_[a][1] == input) out.push_back(static_cast<Action>(a));
    return out;
}

std::vector<Action> Bindings::bind(Action a, int slot, const std::string& input) {
    std::vector<Action> lost;
    if (!input.empty()) {
        for (usize b = 0; b < map_.size(); ++b) {
            const auto other = static_cast<Action>(b);
            if (other == a || may_share(a, other)) continue;
            for (auto& s : map_[b])
                if (s == input) {
                    s.clear();
                    lost.push_back(other);
                }
        }
    }
    map_[static_cast<usize>(a)][static_cast<usize>(slot & 1)] = input;
    return lost;
}

void Bindings::clear(Action a, int slot) { map_[static_cast<usize>(a)][static_cast<usize>(slot & 1)].clear(); }

void Bindings::load(const Settings& s) {
    reset();
    for (const auto& [id, value] : s.extras()) {
        const std::string prefix = "controls.bind.";
        if (id.rfind(prefix, 0) != 0) continue;
        const auto a = action_by_id(id.substr(prefix.size()));
        if (!a) continue;
        // "Space", "W or Up", or "none" (" or " because "," is itself a key)
        auto& slots = map_[static_cast<usize>(*a)];
        slots = {"", ""};
        const usize at = value.find(" or ");
        const std::string first(trim(value.substr(0, at)));
        const std::string second = at == std::string::npos ? "" : std::string(trim(value.substr(at + 4)));
        if (first != "none") slots[0] = first;
        if (second != "none") slots[1] = second;
    }
}

void Bindings::store(Settings& s) const {
    s.clear_extras("controls.bind");
    for (const ActionInfo& i : kInfos) {
        const auto& slots = map_[static_cast<usize>(i.action)];
        if (slots[0] == i.defaults[0] && slots[1] == i.defaults[1]) continue; // only what differs
        std::string v = slots[0].empty() ? "none" : slots[0];
        if (!slots[1].empty()) v += " or " + slots[1];
        s.set_extra(std::string("controls.bind.") + i.id, v);
    }
}

} // namespace ucbid::ui
