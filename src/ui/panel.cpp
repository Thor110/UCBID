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
    // broken when the panel is laid out, at this measure or the panel's width, whichever is less
    this->text(text, c, indent);
    items_.back().wrap = chars ? chars : wrap_;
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

void Panel::canvas(float w, float h, std::function<void(Rect, DrawList&)> paint) {
    Item i;
    i.kind = Item::Kind::Canvas;
    i.cw = w, i.chh = h;
    i.paint = std::move(paint);
    items_.push_back(std::move(i));
}

void Panel::bar(double fraction, std::string label) {
    Item i;
    i.kind = Item::Kind::Bar;
    i.fraction = std::clamp(fraction, 0.0, 1.0);
    i.text = std::move(label);
    items_.push_back(std::move(i));
}

namespace {

// Breaks a line at spaces into lines of at most `first` code points, and the later ones of at most
// `rest` (they are indented a step); a word longer than a line is left whole.
std::vector<std::string> break_line(const std::string& text, usize first, usize rest) {
    auto width = [](const std::string& t) {
        usize n = 0;
        for (unsigned char ch : t) n += (ch & 0xC0) != 0x80;
        return n;
    };
    std::vector<std::string> out;
    if (width(text) <= first) {
        out.push_back(text);
        return out;
    }
    std::string line;
    usize at = 0;
    while (at <= text.size()) {
        const usize space = std::min(text.find(' ', at), text.size());
        const std::string word = text.substr(at, space - at);
        if (!line.empty() && width(line) + 1 + width(word) > (out.empty() ? first : rest)) {
            out.push_back(line);
            line.clear();
        }
        line += (line.empty() ? "" : " ") + word;
        at = space + 1;
    }
    if (!line.empty()) out.push_back(line);
    return out;
}

} // namespace

Rect Panel::draw(const UiInput& in, DrawList& out, float x, float y, float min_w, float max_w, float s, Colour border, bool right) {
    const float g = DrawList::kGlyph * s;
    const float ts = s * 0.7f;
    const float lh = g * 1.1f, ch = g * 1.45f;
    const float bar_w = g * 0.9f; // the room the scroll bar takes, when there is one
    const float label_w = [&] {
        float w = 0;
        for (const Item& i : items_)
            if (i.kind == Item::Kind::Choices) w = std::max(w, DrawList::text_width(i.text, ts));
        return w + g;
    }();
    auto chip_w = [&](const std::string& t) { return DrawList::text_width(t, ts) + g * 0.9f; };
    const bool held = std::find(in.held.begin(), in.held.end(), "Mouse Left") != in.held.end();

    // where it goes: its own place, moved as it was moved, kept in its room
    float max_h = 0;
    if (state_) {
        PanelState& st = *state_;
        if (st.moving) {
            if (held || in.left_click) {
                const float left_x = in.mouse_x - st.move_x;
                st.dx = (right ? left_x + st.move_w : left_x) - x;
                st.dy = in.mouse_y - st.move_y - y;
            } else {
                st.moving = false;
            }
        }
        x += st.dx;
        y += st.dy;
        const float lowest = room_.y + room_.h - g * 6;
        y = std::clamp(y, room_.y, std::max(room_.y, lowest));
        max_h = room_.y + room_.h - y;
        max_w = std::min(max_w, room_.w - g);
    }
    max_w = std::max(max_w, min_w);

    // the lines as they fit `inner` pixels: long text broken, long rows of buttons split
    auto lay_out = [&](float inner) {
        std::vector<Item> lines;
        // a line of text, broken to fit
        auto push_text = [&](const Item& i) {
            auto fits = [&](int indent) {
                const float room = inner - static_cast<float>(indent) * g * 1.2f;
                usize n = static_cast<usize>(std::max(8.0f, room / (DrawList::kGlyph * ts)));
                if (i.wrap > 0) n = std::min(n, indent > i.indent ? i.wrap - std::min<usize>(i.wrap, 2) : i.wrap);
                return std::max<usize>(n, 8);
            };
            bool first = true;
            for (std::string& part : break_line(i.text, fits(i.indent), fits(i.indent + 1))) {
                Item l = i;
                l.text = std::move(part);
                if (!first) l.indent = i.indent + 1;
                first = false;
                lines.push_back(std::move(l));
            }
        };
        for (const Item& i : items_) {
            if (i.kind == Item::Kind::Text) {
                push_text(i);
            } else if (i.kind == Item::Kind::Heading && !i.right.empty() &&
                       DrawList::text_width(i.text, ts) + DrawList::text_width(i.right, ts) + g * 2 > inner) {
                // too narrow for both: what goes to the right goes under it
                Item h = i;
                h.right.clear();
                lines.push_back(std::move(h));
                Item r;
                r.kind = Item::Kind::Text;
                r.text = i.right;
                r.colour = i.right_colour;
                r.indent = 1;
                push_text(r);
            } else if (i.kind == Item::Kind::Choices) {
                // as many choices to a row as fit, the label on the first
                Item row = i;
                row.options.clear();
                row.base = 0;
                float used = label_w;
                for (usize k = 0; k < i.options.size(); ++k) {
                    const float cw = chip_w(i.options[k]) + g * 0.3f;
                    if (!row.options.empty() && used + cw > inner + g * 0.3f) {
                        const int next = row.base + static_cast<int>(row.options.size());
                        lines.push_back(row);
                        row.options.clear();
                        row.text.clear();
                        row.base = next;
                        used = label_w;
                    }
                    row.options.push_back(i.options[k]);
                    used += cw;
                }
                lines.push_back(std::move(row));
            } else if (i.kind == Item::Kind::Buttons) {
                Item row = i;
                row.row.clear();
                float used = 0;
                for (const Button& b : i.row) {
                    const float bw = chip_w(b.label) + g * 0.5f;
                    if (!row.row.empty() && used + bw > inner + g * 0.5f) {
                        lines.push_back(row);
                        row.row.clear();
                        used = 0;
                    }
                    row.row.push_back(b);
                    used += bw;
                }
                lines.push_back(std::move(row));
            } else {
                lines.push_back(i);
            }
        }
        return lines;
    };
    auto measure = [&](const Item& i, float& w, float& h) {
        w = 0, h = lh;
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
        case Item::Kind::Canvas: w = i.cw * g, h = i.chh * g + g * 0.4f; break;
        }
    };

    // first as wide as it may be; if it is then too tall for its room, again with the bar beside it
    std::vector<Item> lines;
    float width = 0, height = 0;
    bool scrolls = false;
    for (int pass = 0; pass < 2; ++pass) {
        const float bar = scrolls ? bar_w : 0;
        lines = lay_out(max_w - g * 2 - bar);
        width = min_w;
        height = g * 0.6f;
        for (const Item& i : lines) {
            float w = 0, h = 0;
            measure(i, w, h);
            width = std::max(width, w + g * 2 + bar);
            height += h;
        }
        height += g * 0.5f;
        if (scrolls || max_h <= 0 || height <= max_h) break;
        scrolls = true;
    }
    width = std::min(width, max_w);
    const float content_h = height;
    if (scrolls) height = std::max(max_h, g * 6);
    float px = right ? x - width : x;
    if (state_) px = std::clamp(px, room_.x, std::max(room_.x, room_.x + room_.w - width));
    const Rect panel{px, y, width, height};
    out.fill(panel, faded(pal::kPanel, 0.94f));
    out.outline(panel, border);

    // the part that scrolls: everything under the title, when it is the first line
    const float title_h = !lines.empty() && lines.front().kind == Item::Kind::Title ? g * 1.7f : 0;
    const float view_top = panel.y + g * 0.6f + title_h;
    const float view_bottom = panel.y + panel.h - g * 0.5f;
    float offset = 0;
    Rect track{}, thumb{};
    if (scrolls && state_) {
        PanelState& st = *state_;
        const float view_h = view_bottom - view_top;
        const float most = content_h - panel.h;
        const float step = lh * 3;
        if (in.wheel != 0 && panel.contains(in.mouse_x, in.mouse_y)) st.offset -= in.wheel * step;
        track = {panel.x + panel.w - bar_w * 0.8f, view_top, bar_w * 0.5f, view_h};
        const float thumb_h = std::max(g, track.h * view_h / (view_h + most));
        auto thumb_at = [&](float off) { return Rect{track.x, track.y + (track.h - thumb_h) * off / most, track.w, thumb_h}; };
        st.offset = std::clamp(st.offset, 0.0f, most);
        const Rect hit{track.x - g * 0.3f, track.y, track.w + g * 0.6f, track.h};
        if (in.left_click && hit.contains(in.mouse_x, in.mouse_y)) {
            const Rect t = thumb_at(st.offset);
            st.dragging = true;
            // on the thumb: held where it was taken; on the track: the thumb's middle to the pointer
            st.grab = in.mouse_y >= t.y && in.mouse_y < t.y + t.h ? in.mouse_y - t.y : thumb_h / 2;
        } else if (!held && !in.left_click) {
            st.dragging = false;
        }
        if (st.dragging && track.h > thumb_h)
            st.offset = std::clamp((in.mouse_y - st.grab - track.y) / (track.h - thumb_h) * most, 0.0f, most);
        offset = st.offset;
        thumb = thumb_at(offset);
        out.fill(track, faded(pal::kNight, 0.9f));
        out.fill(thumb, st.dragging || hit.contains(in.mouse_x, in.mouse_y) ? pal::kAmber : pal::kLine);
    }

    // moved by its title: taken by a press on it, put back by a double click
    if (state_ && title_h > 0) {
        PanelState& st = *state_;
        const Rect handle{panel.x, panel.y, panel.w, view_top - panel.y};
        if (handle.contains(in.mouse_x, in.mouse_y)) {
            if (in.double_click) {
                st.dx = st.dy = 0;
                st.moving = false;
            } else if (in.left_click) {
                st.moving = true;
                st.move_x = in.mouse_x - panel.x;
                st.move_y = in.mouse_y - panel.y;
                st.move_w = panel.w;
            }
        }
        if (st.moving) out.outline({panel.x + 1, panel.y + 1, panel.w - 2, panel.h - 2}, pal::kAmber);
    }

    std::function<void()> action;
    float cy = panel.y + g * 0.6f;
    const float left = panel.x + g;
    const bool on_bar = scrolls && Rect{track.x - g * 0.3f, track.y, track.w + g * 0.6f, track.h}.contains(in.mouse_x, in.mouse_y);
    auto control = [&](Rect r, const std::string& label, bool active, bool enabled, bool primary) {
        const bool over = enabled && !on_bar && r.contains(in.mouse_x, in.mouse_y);
        out.fill(r, active ? pal::kPanelHi : over ? pal::kPanelHi : faded(pal::kNight, 0.9f));
        out.outline(r, active || over ? pal::kAmber : primary && enabled ? pal::kTeal : pal::kLine);
        const Colour c = !enabled ? faded(pal::kDim, 0.6f) : active || over ? pal::kAmber : primary ? pal::kTeal : pal::kText;
        out.text(r.x + g * 0.45f, r.y + (r.h - DrawList::kGlyph * ts) / 2, label, c, ts);
        return over && in.left_click;
    };
    for (usize n = 0; n < lines.size(); ++n) {
        const Item& i = lines[n];
        float iw = 0, ih = 0;
        measure(i, iw, ih);
        const bool pinned = n == 0 && title_h > 0;
        const float top = pinned ? cy : cy - offset;
        // drawn only when wholly in view; what scrolls past is not drawn at all
        if (!pinned && scrolls && (top < view_top - 0.5f || top + ih > view_bottom + 0.5f)) {
            cy += ih;
            continue;
        }
        const float ly = top;
        switch (i.kind) {
        case Item::Kind::Title:
            out.text(left, ly, i.text, border, s);
            if (!i.right.empty()) out.text_right(panel.x + panel.w - g, ly + g * 0.2f, i.right, pal::kDim, ts);
            break;
        case Item::Kind::Text:
            if (!i.text.empty()) out.text(left + static_cast<float>(i.indent) * g * 1.2f, ly, i.text, i.colour, ts);
            break;
        case Item::Kind::Heading:
            out.text(left, ly + lh * 0.15f, i.text, pal::kTeal, ts);
            if (!i.right.empty())
                out.text_right(panel.x + panel.w - g - (scrolls ? bar_w : 0), ly + lh * 0.15f, i.right, i.right_colour, ts);
            break;
        case Item::Kind::Gap: break;
        case Item::Kind::Choices: {
            out.text(left, ly + (ch - g * 0.2f - DrawList::kGlyph * ts) / 2, i.text, pal::kDim, ts);
            float cx = left + label_w;
            for (usize k = 0; k < i.options.size(); ++k) {
                const Rect r{cx, ly, chip_w(i.options[k]), ch - g * 0.2f};
                const int which = i.base + static_cast<int>(k);
                if (control(r, i.options[k], which == i.active, true, false)) {
                    const auto pick = i.pick;
                    action = [pick, which] { pick(which); };
                }
                cx += r.w + g * 0.3f;
            }
            break;
        }
        case Item::Kind::Buttons: {
            float cx = left;
            for (const Button& b : i.row) {
                const Rect r{cx, ly + g * 0.2f, chip_w(b.label), ch - g * 0.2f};
                if (control(r, b.label, false, b.enabled, b.primary) && b.press) action = b.press;
                cx += r.w + g * 0.5f;
            }
            break;
        }
        case Item::Kind::Bar: {
            const Rect r{left, ly + g * 0.1f, g * 10, g * 0.7f};
            out.fill(r, faded(pal::kNight, 0.9f));
            out.fill({r.x, r.y, r.w * static_cast<float>(i.fraction), r.h}, pal::kTeal);
            out.outline(r, pal::kLine);
            out.text(r.x + r.w + g, ly, i.text, pal::kText, ts);
            break;
        }
        case Item::Kind::Canvas: {
            const Rect r{left, ly + g * 0.2f, std::min(i.cw * g, panel.w - g * 2 - (scrolls ? bar_w : 0)), i.chh * g};
            out.fill(r, faded(pal::kNight, 0.95f));
            if (i.paint) i.paint(r, out);
            out.outline(r, pal::kLine);
            break;
        }
        }
        cy += ih;
    }
    if (action) action();
    return panel;
}

} // namespace ucbid::ui
