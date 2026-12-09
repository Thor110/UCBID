#include "gen/logo.hpp"

#include "core/random.hpp"
#include "core/trig.hpp"

#include <algorithm>

namespace ucbid::gen {

namespace {

constexpr Rgb kCold[] = {{16, 26, 36}, {38, 140, 140}, {90, 200, 215}, {70, 110, 140}, {200, 230, 235}};
constexpr Rgb kWarm[] = {{70, 48, 30}, {230, 160, 50}, {190, 130, 60}, {240, 225, 190}, {170, 90, 60}};
constexpr Rgb kGreen[] = {{20, 60, 40}, {80, 160, 80}, {120, 140, 60}, {180, 225, 180}};
constexpr Rgb kOrange[] = {{40, 28, 24}, {235, 120, 40}, {170, 80, 40}, {235, 200, 150}};

i32 luma(Rgb c) { return (c.r * 299 + c.g * 587 + c.b * 114) / 1000; }

using Pt = std::array<i32, 2>;

// r times a Q60 fraction, back to a whole number (rounded towards zero, either sign)
i32 times(i64 q60, i32 r) {
    const bool negative = (q60 < 0) != (r < 0);
    const i64 m = mul_div(q60 < 0 ? -q60 : q60, r < 0 ? -i64{r} : i64{r}, kQ60);
    return static_cast<i32>(negative ? -m : m);
}

Pt at(i64 degrees_milli, i32 r) {
    const SinCos sc = sin_cos(degrees_milli * 1'000'000);
    return {times(sc.cos, r), times(sc.sin, r)};
}

std::vector<Pt> regular(i32 n, i32 r, i64 start_milli) {
    std::vector<Pt> p;
    for (i32 k = 0; k < n; ++k) p.push_back(at(start_milli + i64{k} * 360'000 / n, r));
    return p;
}

std::vector<Pt> frame_points(LogoFrame f, i32 r) {
    switch (f) {
    case LogoFrame::Circle: return regular(32, r, 0);
    case LogoFrame::Square: return regular(4, r, 45'000);
    case LogoFrame::Hexagon: return regular(6, r, 0);
    case LogoFrame::Triangle: return regular(3, r, 90'000);
    case LogoFrame::Diamond: return regular(4, r, 90'000);
    case LogoFrame::Shield:
        return {{-r * 8 / 10, r * 8 / 10}, {r * 8 / 10, r * 8 / 10}, {r * 8 / 10, 0}, {0, -r}, {-r * 8 / 10, 0}};
    default: return regular(32, r, 0);
    }
}

std::vector<Pt> rect(i32 x0, i32 y0, i32 x1, i32 y1) { return {{x0, y0}, {x1, y0}, {x1, y1}, {x0, y1}}; }

// a band between two radii from one angle to another, as quads
void band(std::vector<std::vector<Pt>>& out, i32 r0, i32 r1, i64 from_milli, i64 to_milli, i32 pieces) {
    for (i32 k = 0; k < pieces; ++k) {
        const i64 a = from_milli + (to_milli - from_milli) * k / pieces, b = from_milli + (to_milli - from_milli) * (k + 1) / pieces;
        out.push_back({at(a, r0), at(a, r1), at(b, r1), at(b, r0)});
    }
}

std::vector<std::vector<Pt>> mark_parts(LogoMark m) {
    std::vector<std::vector<Pt>> out;
    switch (m) {
    case LogoMark::Bar: out.push_back(rect(-600, -120, 600, 120)); break;
    case LogoMark::Ring: band(out, 330, 520, 0, 360'000, 24); break;
    case LogoMark::Chevron:
        out.push_back({{-560, 260}, {-420, 380}, {0, 0}, {0, -200}});
        out.push_back({{0, -200}, {0, 0}, {420, 380}, {560, 260}});
        break;
    case LogoMark::Dots:
        for (i32 x : {-400, 0, 400}) {
            std::vector<Pt> d = regular(8, 130, 22'500);
            for (Pt& p : d) p[0] += x;
            out.push_back(std::move(d));
        }
        break;
    case LogoMark::Arcs:
        band(out, 250, 380, 0, 180'000, 12);
        band(out, 480, 610, 0, 180'000, 12);
        break;
    case LogoMark::Cross:
        out.push_back(rect(-560, -110, 560, 110));
        out.push_back(rect(-110, -560, -0, 560));
        out.push_back(rect(0, -560, 110, 560));
        break;
    case LogoMark::Wave:
        for (i32 k = 0; k < 12; ++k) {
            const i32 x0 = -600 + k * 100, x1 = x0 + 100;
            const i32 y0 = times(sin_cos(i64{k} * 60 * kNanodegreesPerDegree).sin, 220);
            const i32 y1 = times(sin_cos(i64{k + 1} * 60 * kNanodegreesPerDegree).sin, 220);
            out.push_back({{x0, y0 - 90}, {x1, y1 - 90}, {x1, y1 + 90}, {x0, y0 + 90}});
        }
        break;
    case LogoMark::Stack:
        out.push_back(rect(-560, -380, 560, -230));
        out.push_back(rect(-420, -75, 420, 75));
        out.push_back(rect(-280, 230, 280, 380));
        break;
    default: break;
    }
    return out;
}

Pt turn(Pt p, u8 eighths, i32 scale_permille) {
    const SinCos sc = sin_cos(i64{eighths} * 45 * kNanodegreesPerDegree);
    const i32 x = times(sc.cos, p[0]) - times(sc.sin, p[1]);
    const i32 y = times(sc.sin, p[0]) + times(sc.cos, p[1]);
    return {x * scale_permille / 1000, y * scale_permille / 1000};
}

} // namespace

Palette palette_for(Industry i) {
    switch (i) {
    case Industry::Energy: case Industry::Water: case Industry::Research: case Industry::Resilience: return Palette::Cold;
    case Industry::Food: case Industry::Ecology: case Industry::Health: return Palette::Green;
    case Industry::Materials: return Palette::Orange;
    default: return Palette::Warm; // transit, habitation, culture, the excavations
    }
}

std::span<const Rgb> palette_colours(Palette p) {
    switch (p) {
    case Palette::Cold: return kCold;
    case Palette::Warm: return kWarm;
    case Palette::Green: return kGreen;
    default: return kOrange;
    }
}

Rgb ground_colour(const Logo& l) { return palette_colours(l.palette)[l.ground]; }
Rgb ink_colour(const Logo& l) { return palette_colours(l.palette)[l.ink]; }

Logo logo_for(Seed seed, Industry industry) {
    Rng rng(seed.child("logo"));
    Logo l;
    l.frame = static_cast<LogoFrame>(rng.below(static_cast<u64>(LogoFrame::Count)));
    l.mark = static_cast<LogoMark>(rng.below(static_cast<u64>(LogoMark::Count)));
    l.angle = static_cast<u8>(rng.below(8));
    l.filled = rng.below(3) != 0;
    l.palette = palette_for(industry);
    const auto colours = palette_colours(l.palette);
    l.ground = static_cast<u8>(rng.below(colours.size()));
    // the ink: the colour furthest in lightness from the ground, of two drawn
    const u8 a = static_cast<u8>(rng.below(colours.size())), b = static_cast<u8>(rng.below(colours.size()));
    const i32 g = luma(colours[l.ground]);
    l.ink = std::abs(luma(colours[a]) - g) >= std::abs(luma(colours[b]) - g) ? a : b;
    if (std::abs(luma(colours[l.ink]) - g) < 80) {
        // too close: the darkest or the lightest, whichever is further
        u8 dark = 0, light = 0;
        for (u8 k = 0; k < colours.size(); ++k) {
            if (luma(colours[k]) < luma(colours[dark])) dark = k;
            if (luma(colours[k]) > luma(colours[light])) light = k;
        }
        l.ink = std::abs(luma(colours[dark]) - g) > std::abs(luma(colours[light]) - g) ? dark : light;
    }
    return l;
}

i32 logo_distance(const Logo& a, const Logo& b) {
    return (a.frame != b.frame) + (a.mark != b.mark) + (a.palette != b.palette || a.ground != b.ground || a.ink != b.ink) +
           (a.angle % 4 != b.angle % 4);
}

std::vector<Logo> distinct_logos(Seed seed, std::span<const Industry> industries) {
    std::vector<Logo> out;
    for (usize i = 0; i < industries.size(); ++i) {
        Logo l;
        for (u64 attempt = 0;; ++attempt) {
            l = logo_for(seed.child(i).child(attempt), industries[i]);
            bool ok = true;
            for (const Logo& o : out) ok = ok && logo_distance(l, o) >= 2;
            if (ok || attempt >= 200) break;
        }
        out.push_back(l);
    }
    return out;
}

std::vector<LogoShape> logo_shapes(const Logo& l) {
    std::vector<LogoShape> out;
    const Rgb ground = ground_colour(l), ink = ink_colour(l);
    if (l.filled) {
        out.push_back({frame_points(l.frame, 1000), ground});
    } else {
        out.push_back({frame_points(l.frame, 1000), ink});
        out.push_back({frame_points(l.frame, 850), ground});
    }
    // marks sit lower in the narrow frames
    const i32 scale = l.frame == LogoFrame::Triangle ? 500 : l.frame == LogoFrame::Shield || l.frame == LogoFrame::Diamond ? 700 : 850;
    for (std::vector<Pt>& part : mark_parts(l.mark)) {
        LogoShape s;
        s.colour = ink;
        for (const Pt& p : part) {
            Pt q = turn(p, l.angle, scale);
            if (l.frame == LogoFrame::Triangle) q[1] -= 180;
            s.points.push_back(q);
        }
        out.push_back(std::move(s));
    }
    return out;
}

} // namespace ucbid::gen
