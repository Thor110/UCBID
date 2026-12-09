#include "ui/panel.hpp"

#include <algorithm>

namespace ucbid::ui {

namespace pal = palette;

void Panel::title(std::string text, std::string right) {
    Item i;
    i.kind = Item::Kind::Title;
    i.text = std::move(text);
    i.right = std::move(right);
    items_.push_back(std::move(i));
}

void Panel::para(const std::string& text, Colour c, int indent, usize chars) {
    // counted in code points, so that a degree sign or a dash is one character
    auto width = [](const std::string& s) {
        usize n = 0;
        for (unsigned char ch : s) n += (ch & 0xC0) != 0x80;
        return n;
    };
    if (chars == 0) chars = wrap_;
    std::string line, word;
    bool first = true;
    auto flush = [&] {
        this->text(line, c, first ? indent : indent + 1);
        line.clear();
        first = false;
    };
    usize at = 0;
    while (at <= text.size()) {
        const usize space = std::min(text.find(' ', at), text.size());
        word = text.substr(at, space - at);
        const usize limit = first ? chars : chars - 2;
        if (!line.empty() && width(line) + 1 + width(word) > limit) flush();
        line += (line.empty() ? "" : " ") + word;
        at = space + 1;
    }
    if (!line.empty()) flush();
}

void Panel::text(std::string text, Colour c, int indent) {
    Item i;
    i.kind = Item::Kind::Text;
    i.text = std::move(text);
    i.colour = c;
    i.indent = indent;
    items_.push_back(std::move(i));
}

void Panel::heading(std::string text, std::string right, Colour right_colour) {
    Item i;
    i.kind = Item::Kind::Heading;
    i.text = std::move(text);
    i.right = std::move(right);
    i.right_colour = right_colour;
    items_.push_back(std::move(i));
}

void Panel::gap() {
    Item i;
    i.kind = Item::Kind::Gap;
    items_.push_back(std::move(i));
}

void Panel::choices(std::string label, std::vector<std::string> options, int active, std::function<void(int)> pick) {
    Item i;
    i.kind = Item::Kind::Choices;
    i.text = std::move(label);
    i.options = std::move(options);
    i.active = active;
    i.pick = std::move(pick);
    items_.push_back(std::move(i));
}

void Panel::buttons(std::vector<Button> row) {
    Item i;
    i.kind = Item::Kind::Buttons;
    i.row = std::move(row);
    items_.push_back(std::move(i));
}

void Panel::bar(double fraction, std::string label) {
    Item i;
    i.kind = Item::Kind::Bar;
    i.fraction = std::clamp(fraction, 0.0, 1.0);
    i.text = std::move(label);
    items_.push_back(std::move(i));
}

Rect Panel::draw(const UiInput& in, DrawList& out, float x, float y, float min_w, float max_w, float s, Colour border, bool right) {
    const float g = DrawList::kGlyph * s;
    const float ts = s * 0.7f;
    const float lh = g * 1.1f, ch = g * 1.45f;
    const float label_w = [&] {
        float w = 0;
        for (const Item& i : items_)
            if (i.kind == Item::Kind::Choices) w = std::max(w, DrawList::text_width(i.text, ts));
        return w + g;
    }();
    auto chip_w = [&](const std::string& t) { return DrawList::text_width(t, ts) + g * 0.9f; };

    // the width: the widest line, within the bounds
    float width = min_w;
    float height = g * 0.6f;
    for (const Item& i : items_) {
        float w = 0, h = lh;
        switch (i.kind) {
        case Item::Kind::Title:
            w = DrawList::text_width(i.text, s) + (i.right.empty() ? 0 : DrawList::text_width(i.right, ts) + g * 2);
            h = g * 1.7f;
            break;
        case Item::Kind::Text: w = DrawList::text_width(i.text, ts) + static_cast<float>(i.indent) * g * 1.2f; break;
        case Item::Kind::Heading:
            w = DrawList::text_width(i.text, ts) + (i.right.empty() ? 0 : DrawList::text_width(i.right, ts) + g * 2);
            h = lh * 1.15f;
            break;
        case Item::Kind::Gap: h = lh * 0.5f; break;
        case Item::Kind::Choices:
            w = label_w;
            for (const std::string& o : i.options) w += chip_w(o) + g * 0.3f;
            h = ch;
            break;
        case Item::Kind::Buttons:
            for (const Button& b : i.row) w += chip_w(b.label) + g * 0.5f;
            h = ch + g * 0.2f;
            break;
        case Item::Kind::Bar: w = g * 12 + DrawList::text_width(i.text, ts); break;
        }
        width = std::max(width, w + g * 2);
        height += h;
    }
    width = std::min(width, max_w);
    height += g * 0.5f;
    const Rect panel{right ? x - width : x, y, width, height};
    out.fill(panel, faded(pal::kPanel, 0.94f));
    out.outline(panel, border);

    std::function<void()> action;
    float cy = panel.y + g * 0.6f;
    const float left = panel.x + g;
    auto control = [&](Rect r, const std::string& label, bool active, bool enabled, bool primary) {
        const bool over = enabled && r.contains(in.mouse_x, in.mouse_y);
        out.fill(r, active ? pal::kPanelHi : over ? pal::kPanelHi : faded(pal::kNight, 0.9f));
        out.outline(r, active || over ? pal::kAmber : primary && enabled ? pal::kTeal : pal::kLine);
        const Colour c = !enabled ? faded(pal::kDim, 0.6f) : active || over ? pal::kAmber : primary ? pal::kTeal : pal::kText;
        out.text(r.x + g * 0.45f, r.y + (r.h - DrawList::kGlyph * ts) / 2, label, c, ts);
        return over && in.left_click;
    };
    for (const Item& i : items_) {
        switch (i.kind) {
        case Item::Kind::Title:
            out.text(left, cy, i.text, border, s);
            if (!i.right.empty()) out.text_right(panel.x + panel.w - g, cy + g * 0.2f, i.right, pal::kDim, ts);
            cy += g * 1.7f;
            break;
        case Item::Kind::Text:
            if (!i.text.empty()) out.text(left + static_cast<float>(i.indent) * g * 1.2f, cy, i.text, i.colour, ts);
            cy += lh;
            break;
        case Item::Kind::Heading:
            cy += lh * 0.15f;
            out.text(left, cy, i.text, pal::kTeal, ts);
            if (!i.right.empty()) out.text_right(panel.x + panel.w - g, cy, i.right, i.right_colour, ts);
            cy += lh;
            break;
        case Item::Kind::Gap: cy += lh * 0.5f; break;
        case Item::Kind::Choices: {
            out.text(left, cy + (ch - g * 0.2f - DrawList::kGlyph * ts) / 2, i.text, pal::kDim, ts);
            float cx = left + label_w;
            for (usize k = 0; k < i.options.size(); ++k) {
                const Rect r{cx, cy, chip_w(i.options[k]), ch - g * 0.2f};
                if (control(r, i.options[k], static_cast<int>(k) == i.active, true, false)) {
                    const auto pick = i.pick;
                    const int which = static_cast<int>(k);
                    action = [pick, which] { pick(which); };
                }
                cx += r.w + g * 0.3f;
            }
            cy += ch;
            break;
        }
        case Item::Kind::Buttons: {
            float cx = left;
            cy += g * 0.2f;
            for (const Button& b : i.row) {
                const Rect r{cx, cy, chip_w(b.label), ch - g * 0.2f};
                if (control(r, b.label, false, b.enabled, b.primary) && b.press) action = b.press;
                cx += r.w + g * 0.5f;
            }
            cy += ch;
            break;
        }
        case Item::Kind::Bar: {
            const Rect r{left, cy + g * 0.1f, g * 10, g * 0.7f};
            out.fill(r, faded(pal::kNight, 0.9f));
            out.fill({r.x, r.y, r.w * static_cast<float>(i.fraction), r.h}, pal::kTeal);
            out.outline(r, pal::kLine);
            out.text(r.x + r.w + g, cy, i.text, pal::kText, ts);
            cy += lh;
            break;
        }
        }
    }
    if (action) action();
    return panel;
}

} // namespace ucbid::ui
