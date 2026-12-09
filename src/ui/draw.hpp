// ui: what the interface asks to be drawn, kept apart from how (DESIGN.md §16.2).
//
// The screens fill a DrawList of rectangles and text; the game's renderer draws it with SDL. So the
// screens can be run and checked without a window. Text is drawn with SDL's built-in 8x8 font for now
// (no font files to ship or license); the real typeface comes with the interface's look (§14).
#pragma once

#include "core/types.hpp"

#include <string>
#include <string_view>
#include <vector>

namespace ucbid::ui {

struct Colour {
    u8 r = 0, g = 0, b = 0, a = 255;
};

// The two palettes of §14: cold where machines work, warm where people live; red for alarms.
namespace palette {
constexpr Colour kNight{8, 14, 20};          // blue-black: the backdrop
constexpr Colour kPanel{16, 28, 38, 255};    // panels (opaque: the placeholder text must not show through)
constexpr Colour kPanelHi{28, 48, 62, 245};  // a highlighted row
constexpr Colour kLine{44, 86, 100};         // rules and outlines
constexpr Colour kTeal{64, 196, 200};        // operations, data, command
constexpr Colour kText{214, 226, 228};       // body text
constexpr Colour kDim{120, 146, 152};        // secondary text
constexpr Colour kAmber{232, 168, 72};       // people, transit, the warm side; the selection
constexpr Colour kAlarm{220, 72, 60};        // alarms
} // namespace palette

// The same colour, its opacity multiplied (fading in and out).
constexpr Colour faded(Colour c, float opacity) {
    const float o = opacity < 0 ? 0 : opacity > 1 ? 1 : opacity;
    return {c.r, c.g, c.b, static_cast<u8>(static_cast<float>(c.a) * o + 0.5f)};
}

struct Rect {
    float x = 0, y = 0, w = 0, h = 0;
    bool contains(float px, float py) const { return px >= x && py >= y && px < x + w && py < y + h; }
};

// What a panel keeps between frames (its owner holds it): where it has been moved to, and how far it
// is scrolled when it is taller than its room.
struct PanelState {
    float dx = 0, dy = 0;     // moved from its own place, by its title
    bool moving = false;      // its title is held
    float move_x = 0, move_y = 0, move_w = 0; // where on the panel it was taken, and its width then
    float offset = 0;         // pixels of the content scrolled past the top
    bool dragging = false;    // the scroll bar's thumb is held
    float grab = 0;           // where on the thumb it was taken
};

// A corner of a triangle, for shapes the rectangles can't make (the emblem's gear, §18.4).
struct Vtx {
    float x = 0, y = 0;
    Colour colour;
};

struct DrawCmd {
    enum class Kind { Fill, Outline, Text, Triangles } kind = Kind::Fill;
    Rect rect;
    Colour colour;
    std::string text;
    float scale = 1;         // text: pixels per font pixel
    std::vector<Vtx> verts;  // triangles: three corners each
};

class DrawList {
public:
    static constexpr float kGlyph = 8; // the built-in font's cell, in font pixels

    void clear() { cmds_.clear(); }
    void fill(Rect r, Colour c) { cmds_.push_back({DrawCmd::Kind::Fill, r, c, {}, 1, {}}); }
    void outline(Rect r, Colour c) { cmds_.push_back({DrawCmd::Kind::Outline, r, c, {}, 1, {}}); }
    void text(float x, float y, std::string_view s, Colour c, float scale) {
        cmds_.push_back(
            {DrawCmd::Kind::Text, {x, y, text_width(s, scale), kGlyph * scale}, c, std::string(s), scale, {}});
    }
    void triangles(std::vector<Vtx> verts) {
        if (!verts.empty()) cmds_.push_back({DrawCmd::Kind::Triangles, {}, {}, {}, 1, std::move(verts)});
    }
    void text_centred(Rect r, std::string_view s, Colour c, float scale);
    void text_right(float right, float y, std::string_view s, Colour c, float scale);

    static float text_width(std::string_view s, float scale);

    const std::vector<DrawCmd>& commands() const { return cmds_; }

private:
    std::vector<DrawCmd> cmds_;
};

} // namespace ucbid::ui
