// ui: a panel of lines, choices and buttons, laid out top to bottom (the First Centre's panel, the
// proposal card). The screens describe it first and then draw it, so the panel fits what it holds; a
// control's action runs after the drawing, so it never changes what this frame is laying out.
//
// It fits the room it is given: lines too long for its width are broken at spaces, and rows of buttons
// too wide are broken into more rows; a panel taller than its room (place) keeps its title in place and
// scrolls the rest, by the wheel over it or by its bar, and draws only the lines wholly in view. A
// placed panel can be moved by its title, within its room; a double click on the title puts it back.
#pragma once

#include "ui/draw.hpp"
#include "ui/screens.hpp"

#include <functional>
#include <string>
#include <vector>

namespace ucbid::ui {

class Panel {
public:
    struct Button {
        std::string label;
        bool enabled = true;
        std::function<void()> press;
        bool primary = false;
    };

    void title(std::string text, std::string right = {});
    void text(std::string text, Colour c = palette::kText, int indent = 0);
    // Text broken at spaces into lines of at most `chars` characters (0: the panel's own measure, set by
    // wrap_at), the later lines indented a step.
    void para(const std::string& text, Colour c = palette::kText, int indent = 0, usize chars = 0);
    void wrap_at(usize chars) { wrap_ = chars; }
    void heading(std::string text, std::string right = {}, Colour right_colour = palette::kDim);
    void gap();
    // A label, then a row of choices, one of them active.
    void choices(std::string label, std::vector<std::string> options, int active, std::function<void(int)> pick);
    void buttons(std::vector<Button> row);
    // A bar filled to a fraction, with a label beside it.
    void bar(double fraction, std::string label);
    // A space `w` by `h` glyphs for a drawing: `paint` draws it into the rectangle it is given, when it is in
    // view.
    void canvas(float w, float h, std::function<void(Rect, DrawList&)> paint);

    // Kept within `room` (the screen between the bars), moved and scrolled by `state`, which the caller
    // keeps between frames.
    void place(PanelState* state, Rect room) { state_ = state, room_ = room; }

    // Lays it out at (x, y), as wide as its widest line (within the bounds), draws it, and runs the action
    // of a control clicked this frame. `right`: x is the panel's right edge, not its left.
    Rect draw(const UiInput& in, DrawList& out, float x, float y, float min_w, float max_w, float scale, Colour border,
              bool right = false);

private:
    struct Item {
        enum class Kind { Title, Text, Heading, Gap, Choices, Buttons, Bar, Canvas } kind = Kind::Text;
        std::string text, right;
        Colour colour = palette::kText, right_colour = palette::kDim;
        int indent = 0;
        std::vector<std::string> options;
        int active = -1;
        int base = 0;  // choices: the index of the first on this row, when they take more than one
        usize wrap = 0; // text: broken at this many characters at most (a paragraph's measure)
        std::function<void(int)> pick;
        std::vector<Button> row;
        double fraction = 0;
        float cw = 0, chh = 0; // canvas: its size in glyphs
        std::function<void(Rect, DrawList&)> paint;
    };
    std::vector<Item> items_;
    usize wrap_ = 84;
    PanelState* state_ = nullptr;
    Rect room_{};
};

} // namespace ucbid::ui
