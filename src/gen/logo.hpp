// gen: logos for the named groups (DESIGN.md §13.6, §14; the night's N14).
//
// Every named group has a logo drawn from its seed: a frame (a circle, a square, a hexagon, a triangle,
// a diamond, a shield), a mark within it (a bar, a ring, a chevron, dots, arcs, a cross, a wave, a stack
// of bars), turned to one of eight angles, filled or outlined, in two colours from the palette its
// industry belongs to (§14: cold teal, cyan and blue-black for operations, power and command; warm amber
// and sepia for transit, habitation, culture and the excavations; green for farms and wellness; orange
// for heat and industry). Red is kept for alarms and never used.
//
// A set of logos is checked against itself: each differs from every one before it in at least two of
// frame, mark, colours and angle, redrawn until it does, so no two look alike. No real company's logo
// is drawn on (§19): the parts are plain geometry.
//
// A logo comes out as convex polygons in thousandths of its half-width, centred on 0, y up: any renderer
// fills them in order.
#pragma once

#include "core/seed.hpp"
#include "gen/names.hpp"

#include <array>
#include <span>
#include <vector>

namespace ucbid::gen {

enum class LogoFrame : u8 { Circle, Square, Hexagon, Triangle, Diamond, Shield, Count };
enum class LogoMark : u8 { Bar, Ring, Chevron, Dots, Arcs, Cross, Wave, Stack, Count };
enum class Palette : u8 { Cold, Warm, Green, Orange, Count };

struct Rgb {
    u8 r = 0, g = 0, b = 0;
    bool operator==(const Rgb&) const = default;
};

struct Logo {
    LogoFrame frame = LogoFrame::Circle;
    LogoMark mark = LogoMark::Bar;
    u8 angle = 0;      // eighths of a turn
    bool filled = true; // the frame filled with the ground, the mark in ink; or outlined
    Palette palette = Palette::Cold;
    u8 ground = 0, ink = 0; // indices into the palette's colours
    bool operator==(const Logo&) const = default;
};

Palette palette_for(Industry i);
std::span<const Rgb> palette_colours(Palette p);
Rgb ground_colour(const Logo& l);
Rgb ink_colour(const Logo& l);

Logo logo_for(Seed seed, Industry industry);
// How many of frame, mark, colours and angle two logos differ in (0 to 4).
i32 logo_distance(const Logo& a, const Logo& b);
// Logos for a set of groups, each at least two apart from every one before it.
std::vector<Logo> distinct_logos(Seed seed, std::span<const Industry> industries);

struct LogoShape {
    std::vector<std::array<i32, 2>> points; // a convex polygon, thousandths
    Rgb colour;
};
std::vector<LogoShape> logo_shapes(const Logo& l);

} // namespace ucbid::gen
