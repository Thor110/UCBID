// ui: the settings (DESIGN.md §18.2).
//
// Every setting is declared once, in a table (its group, key, kind, choices and default), and
// everything else is built from that table: the file, the settings screens, the defaults, the checks.
// The file is plain text in the player's own settings folder (SDL's preference path), readable and
// editable by hand; unknown or broken lines are kept out, with the default in their place.
#pragma once

#include "core/types.hpp"

#include <map>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace ucbid::ui {

enum class SettingKind { Choice, Number, Toggle, Text };

struct SettingDef {
    const char* group;  // "display", "graphics", ...
    const char* key;    // "window_mode"
    const char* label;  // shown on the settings screen
    SettingKind kind;
    std::vector<std::string> choices; // Choice: the values, in order
    i64 min = 0, max = 0, step = 1;   // Number
    std::string fallback;             // the default
    const char* unit = "";            // Number: "%", " Hz", ...
};

// The groups, in the order the settings screen shows them.
std::span<const char* const> setting_groups();
const char* group_label(const std::string& group);
const std::vector<SettingDef>& setting_defs();
const SettingDef* find_setting(const std::string& id); // id = "group.key"

// The graphics presets (§18.2): each sets the individual graphics settings.
void apply_graphics_preset(class Settings& s, const std::string& preset);

class Settings {
public:
    Settings(); // every setting at its default

    std::string get(const std::string& id) const;
    i64 get_int(const std::string& id) const;
    bool get_bool(const std::string& id) const;
    // Sets a value if it is valid for the setting; false (and no change) if not.
    bool set(const std::string& id, const std::string& value);

    // Choice: the next or previous choice; Number: up or down a step; Toggle: flip.
    void cycle(const std::string& id, int direction);

    void reset_group(const std::string& group);

    // The settings file. parse() keeps every valid line and reports the others in *problems.
    std::string to_text() const;
    static Settings parse(const std::string& text, std::vector<std::string>* problems = nullptr);

    // Extra values the settings table does not declare, by "group.key": the key bindings live here.
    const std::map<std::string, std::string>& extras() const { return extras_; }
    void set_extra(const std::string& id, const std::string& value) { extras_[id] = value; }
    void clear_extras(const std::string& group);

private:
    friend void apply_graphics_preset(Settings& s, const std::string& preset);
    std::map<std::string, std::string> values_;
    std::map<std::string, std::string> extras_;
};

bool valid_value(const SettingDef& def, const std::string& value);

} // namespace ucbid::ui
