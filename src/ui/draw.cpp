#include "ui/draw.hpp"

namespace ucbid::ui {

float DrawList::text_width(std::string_view s, float scale) {
    // UTF-8: count code points, not bytes (the built-in font draws one cell per code point)
    usize n = 0;
    for (unsigned char c : s)
        if ((c & 0xC0) != 0x80) ++n;
    return static_cast<float>(n) * kGlyph * scale;
}

void DrawList::text_centred(Rect r, std::string_view s, Colour c, float scale) {
    const float w = text_width(s, scale);
    text(r.x + (r.w - w) / 2, r.y + (r.h - kGlyph * scale) / 2, s, c, scale);
}

void DrawList::text_right(float right, float y, std::string_view s, Colour c, float scale) {
    text(right - text_width(s, scale), y, s, c, scale);
}

} // namespace ucbid::ui
