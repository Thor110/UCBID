#include "ui/settings.hpp"

#include "core/text.hpp"

#include <algorithm>
#include <array>

namespace ucbid::ui {

namespace {

using K = SettingKind;
const std::vector<std::string> kLevels{"low", "medium", "high", "ultra"};
const std::vector<std::string> kLevelsOff{"off", "low", "medium", "high", "ultra"};
const std::vector<std::string> kOnOff{"off", "on"};

SettingDef choice(const char* g, const char* k, const char* label, std::vector<std::string> c, const char* def) {
    return SettingDef{g, k, label, K::Choice, std::move(c), 0, 0, 1, def, ""};
}
SettingDef number(const char* g, const char* k, const char* label, i64 lo, i64 hi, i64 step, i64 def,
                  const char* unit = "") {
    return SettingDef{g, k, label, K::Number, {}, lo, hi, step, std::to_string(def), unit};
}
SettingDef toggle(const char* g, const char* k, const char* label, bool def) {
    return SettingDef{g, k, label, K::Toggle, kOnOff, 0, 0, 1, def ? "on" : "off", ""};
}
SettingDef text(const char* g, const char* k, const char* label, const char* def) {
    return SettingDef{g, k, label, K::Text, {}, 0, 0, 1, def, ""};
}

std::vector<SettingDef> build_defs() {
    std::vector<SettingDef> d;
    // the first start (§18.1); not shown on the settings screens
    d.push_back(toggle("meta", "first_start_done", "First start done", false));
    d.push_back(number("meta", "settings_version", "Settings version", 1, 1000, 1, 1));

    d.push_back(number("display", "screen", "Screen", 0, 7, 1, 0));
    d.push_back(choice("display", "window_mode", "Window mode", {"windowed", "borderless", "fullscreen"}, "borderless"));
    d.push_back(text("display", "resolution", "Resolution", "auto"));
    d.push_back(text("display", "refresh_rate", "Refresh rate", "auto"));
    d.push_back(toggle("display", "vsync", "Vertical sync", true));
    d.push_back(number("display", "frame_limit", "Frame limit (0: none)", 0, 360, 10, 0, " fps"));
    d.push_back(number("display", "menu_frame_limit", "Frame limit in menus", 15, 240, 15, 60, " fps"));
    d.push_back(number("display", "render_scale", "Render scale", 50, 200, 10, 100, "%"));
    d.push_back(number("display", "brightness", "Brightness", 50, 150, 5, 100, "%"));

    d.push_back(choice("graphics", "preset", "Preset", {"low", "medium", "high", "ultra", "custom"}, "high"));
    d.push_back(choice("graphics", "texture_detail", "Texture detail", kLevels, "high"));
    d.push_back(choice("graphics", "draw_distance", "Detail and draw distance", kLevels, "high"));
    d.push_back(choice("graphics", "shadows", "Shadows", kLevelsOff, "high"));
    d.push_back(choice("graphics", "ambient_occlusion", "Ambient occlusion", kLevelsOff, "medium"));
    d.push_back(choice("graphics", "anti_aliasing", "Anti-aliasing", kLevelsOff, "high"));
    d.push_back(choice("graphics", "atmosphere", "Atmosphere and clouds", kLevels, "high"));
    d.push_back(choice("graphics", "crowd_detail", "People shown close up", kLevels, "high"));
    d.push_back(choice("graphics", "night_lights", "Night lights and glow", kLevels, "high"));

    d.push_back(text("interface", "language", "Language", "auto"));
    d.push_back(number("interface", "ui_scale", "Interface scale", 50, 300, 10, 100, "%"));
    d.push_back(toggle("interface", "ui_fit", "Fit the interface to the window", true));
    d.push_back(number("interface", "text_size", "Text size", 75, 200, 5, 100, "%"));
    d.push_back(choice("interface", "colour_blind", "Colour-blind palette", {"off", "protanopia", "deuteranopia", "tritanopia"}, "off"));
    d.push_back(toggle("interface", "tooltips", "Tooltips", true));
    d.push_back(choice("interface", "units", "Units", {"metric", "imperial"}, "metric"));
    d.push_back(choice("interface", "date_format", "Date format", {"year-month-day", "day-month-year", "month-day-year"}, "year-month-day"));
    d.push_back(choice("interface", "proposal_detail", "Proposal card detail", {"brief", "standard", "full"}, "standard"));
    d.push_back(toggle("interface", "opening", "Play the opening", true));
    d.push_back(toggle("interface", "grid_lines", "Cell edges close up", true));

    d.push_back(number("audio", "master", "Master volume", 0, 100, 5, 80, "%"));
    d.push_back(number("audio", "music", "Music", 0, 100, 5, 70, "%"));
    d.push_back(number("audio", "ambience", "Ambience", 0, 100, 5, 70, "%"));
    d.push_back(number("audio", "effects", "Effects", 0, 100, 5, 80, "%"));
    d.push_back(number("audio", "voices", "Voices", 0, 100, 5, 90, "%"));
    d.push_back(text("audio", "output_device", "Output device", "default"));
    d.push_back(toggle("audio", "mute_unfocused", "Mute when not in front", true));

    d.push_back(number("controls", "camera_speed", "Camera speed", 10, 300, 10, 100, "%"));
    d.push_back(number("controls", "zoom_speed", "Zoom speed", 10, 300, 10, 100, "%"));
    d.push_back(toggle("controls", "edge_scrolling", "Edge scrolling", false));
    d.push_back(toggle("controls", "invert_x", "Invert horizontal turning", false));
    d.push_back(toggle("controls", "invert_y", "Invert vertical turning", false));

    d.push_back(number("gameplay", "autosave_minutes", "Autosave every (0: never)", 0, 60, 5, 10, " min"));
    d.push_back(number("gameplay", "autosave_keep", "Autosaves kept", 1, 20, 1, 5));
    d.push_back(choice("gameplay", "pause_on", "Pause the game for", {"everything", "critical", "nothing"}, "everything"));
    d.push_back(choice("gameplay", "jump_stops_on", "Stop a jump for", {"everything", "critical", "nothing"}, "everything"));
    d.push_back(toggle("gameplay", "tutorial_hints", "Tutorial hints", true));
    d.push_back(toggle("gameplay", "confirm_costly", "Confirm costly orders", true));

    d.push_back(toggle("accessibility", "reduced_motion", "Reduced motion", false));
    d.push_back(toggle("accessibility", "large_text", "Larger text", false));
    d.push_back(toggle("accessibility", "high_contrast", "High contrast", false));
    d.push_back(toggle("accessibility", "subtitles", "Subtitles for every voice", true));
    return d;
}

std::string id_of(const SettingDef& d) { return std::string(d.group) + "." + d.key; }

} // namespace

std::span<const char* const> setting_groups() {
    static constexpr std::array<const char*, 7> g{"display",  "graphics", "interface",    "audio",
                                                  "controls", "gameplay", "accessibility"};
    return g;
}

const char* group_label(const std::string& group) {
    if (group == "display") return "Display";
    if (group == "graphics") return "Graphics";
    if (group == "interface") return "Interface";
    if (group == "audio") return "Audio";
    if (group == "controls") return "Controls";
    if (group == "gameplay") return "Gameplay";
    if (group == "accessibility") return "Accessibility";
    return "Other";
}

const std::vector<SettingDef>& setting_defs() {
    static const std::vector<SettingDef> defs = build_defs();
    return defs;
}

const SettingDef* find_setting(const std::string& id) {
    for (const SettingDef& d : setting_defs())
        if (id_of(d) == id) return &d;
    return nullptr;
}

bool valid_value(const SettingDef& def, const std::string& value) {
    switch (def.kind) {
    case SettingKind::Choice:
    case SettingKind::Toggle:
        return std::find(def.choices.begin(), def.choices.end(), value) != def.choices.end();
    case SettingKind::Number: {
        const auto v = parse_i64(value);
        return v && *v >= def.min && *v <= def.max;
    }
    case SettingKind::Text: return value.find('\n') == std::string::npos && !value.empty();
    }
    return false;
}

Settings::Settings() {
    for (const SettingDef& d : setting_defs()) values_[id_of(d)] = d.fallback;
}

std::string Settings::get(const std::string& id) const {
    const auto it = values_.find(id);
    return it == values_.end() ? std::string() : it->second;
}

i64 Settings::get_int(const std::string& id) const { return parse_i64(get(id)).value_or(0); }

bool Settings::get_bool(const std::string& id) const { return get(id) == "on"; }

bool Settings::set(const std::string& id, const std::string& value) {
    const SettingDef* d = find_setting(id);
    if (!d || !valid_value(*d, value)) return false;
    values_[id] = value;
    // changing one graphics setting by hand makes the preset "custom"; choosing a preset sets them all
    if (id == "graphics.preset") apply_graphics_preset(*this, value);
    else if (std::string(d->group) == "graphics") values_["graphics.preset"] = "custom";
    return true;
}

void Settings::cycle(const std::string& id, int direction) {
    const SettingDef* d = find_setting(id);
    if (!d) return;
    const std::string cur = get(id);
    if (d->kind == SettingKind::Choice || d->kind == SettingKind::Toggle) {
        const auto& c = d->choices;
        auto it = std::find(c.begin(), c.end(), cur);
        i64 i = it == c.end() ? 0 : it - c.begin();
        const i64 n = static_cast<i64>(c.size());
        i = ((i + direction) % n + n) % n;
        set(id, c[static_cast<usize>(i)]);
    } else if (d->kind == SettingKind::Number) {
        i64 v = parse_i64(cur).value_or(d->min) + direction * d->step;
        v = std::clamp(v, d->min, d->max);
        set(id, std::to_string(v));
    }
}

void Settings::reset_group(const std::string& group) {
    for (const SettingDef& d : setting_defs())
        if (group == d.group) values_[id_of(d)] = d.fallback;
    clear_extras(group);
}

void Settings::clear_extras(const std::string& group) {
    const std::string prefix = group + ".";
    for (auto it = extras_.begin(); it != extras_.end();)
        it = it->first.rfind(prefix, 0) == 0 ? extras_.erase(it) : std::next(it);
}

void apply_graphics_preset(Settings& s, const std::string& preset) {
    struct Row {
        const char* key;
        std::array<const char*, 4> by_preset; // low, medium, high, ultra
    };
    static const Row rows[] = {
        {"texture_detail", {"low", "medium", "high", "ultra"}},
        {"draw_distance", {"low", "medium", "high", "ultra"}},
        {"shadows", {"off", "low", "high", "ultra"}},
        {"ambient_occlusion", {"off", "off", "medium", "high"}},
        {"anti_aliasing", {"low", "medium", "high", "ultra"}},
        {"atmosphere", {"low", "medium", "high", "ultra"}},
        {"crowd_detail", {"low", "medium", "high", "ultra"}},
        {"night_lights", {"low", "medium", "high", "ultra"}},
    };
    int p;
    if (preset == "low") p = 0;
    else if (preset == "medium") p = 1;
    else if (preset == "high") p = 2;
    else if (preset == "ultra") p = 3;
    else return; // custom: leave the parts as they are
    Settings copy = s;
    for (const Row& r : rows) copy.values_[std::string("graphics.") + r.key] = r.by_preset[static_cast<usize>(p)];
    copy.values_["graphics.preset"] = preset;
    s = copy;
}

std::string Settings::to_text() const {
    std::string s = "# UCBID settings.\n"
                    "# Edit by hand if you like: a line the game does not understand is ignored and the\n"
                    "# setting keeps its default. The game rewrites this file when settings change.\n";
    std::vector<std::string> groups{"meta"};
    for (const char* g : setting_groups()) groups.emplace_back(g);
    for (const std::string& g : groups) {
        s += "\n[" + g + "]\n";
        for (const SettingDef& d : setting_defs())
            if (g == d.group) s += std::string(d.key) + " = " + get(id_of(d)) + "\n";
        const std::string prefix = g + ".";
        for (const auto& [id, value] : extras_)
            if (id.rfind(prefix, 0) == 0) s += id.substr(prefix.size()) + " = " + value + "\n";
    }
    return s;
}

Settings Settings::parse(const std::string& text, std::vector<std::string>* problems) {
    Settings s;
    std::string group;
    const auto lines = split_lines(text);
    for (usize n = 0; n < lines.size(); ++n) {
        const std::string_view line = trim(lines[n]);
        if (line.empty() || line[0] == '#' || line[0] == ';') continue;
        auto problem = [&](const std::string& why) {
            if (problems) problems->push_back("line " + std::to_string(n + 1) + ": " + why);
        };
        if (line.front() == '[' && line.back() == ']') {
            group = to_lower(trim(line.substr(1, line.size() - 2)));
            continue;
        }
        const usize eq = line.find('=');
        if (eq == std::string_view::npos || group.empty()) {
            problem("not a setting");
            continue;
        }
        const std::string key = to_lower(trim(line.substr(0, eq)));
        const std::string value(trim(line.substr(eq + 1)));
        const std::string id = group + "." + key;
        if (const SettingDef* d = find_setting(id)) {
            if (!valid_value(*d, value)) problem(id + ": '" + value + "' is not allowed; the default is kept");
            else s.values_[id] = value; // directly: the file's preset and parts are taken as written
        } else if (key.rfind("bind.", 0) == 0 && group == "controls") {
            s.extras_[id] = value;
        } else {
            problem("unknown setting " + id);
        }
    }
    return s;
}

} // namespace ucbid::ui
