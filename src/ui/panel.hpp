// ui: a panel of lines, choices and buttons, laid out top to bottom (the First Centre's panel, the
// proposal card). The screens describe it first and then draw it, so the panel fits what it holds; a
// control's action runs after the drawing, so it never changes what this frame is laying out.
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

    // Lays it out at (x, y), as wide as its widest line (within the bounds), draws it, and runs the action
    // of a control clicked this frame. `right`: x is the panel's right edge, not its left.
    Rect draw(const UiInput& in, DrawList& out, float x, float y, float min_w, float max_w, float scale, Colour border,
              bool right = false);

private:
    struct Item {
        enum class Kind { Title, Text, Heading, Gap, Choices, Buttons, Bar } kind = Kind::Text;
        std::string text, right;
        Colour colour = palette::kText, right_colour = palette::kDim;
        int indent = 0;
        std::vector<std::string> options;
        int active = -1;
        std::function<void(int)> pick;
        std::vector<Button> row;
        double fraction = 0;
    };
    std::vector<Item> items_;
    usize wrap_ = 84;
};

} // namespace ucbid::ui
