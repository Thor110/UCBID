// Names and logos for the named groups (the night's N14).
#include "test.hpp"

#include "civic/proposal.hpp"
#include "gen/logo.hpp"
#include "gen/names.hpp"
#include "gen/people.hpp"

#include <algorithm>
#include <set>

using namespace ucbid;
using namespace ucbid::gen;

namespace {
std::vector<Industry> team_industries() {
    std::vector<Industry> v;
    for (const auto& t : civic::teams()) v.push_back(static_cast<Industry>(t.committee));
    return v;
}
// Relative luminance, in thousandths (sRGB weights, no gamma: enough to tell ink from ground).
i32 luma(Rgb c) { return (2126 * c.r + 7152 * c.g + 722 * c.b) / 2550; }
} // namespace

TEST("logo", "a logo is the same from the same seed, and its parts are convex polygons inside its square") {
    const Seed s = Seed{77}.child("logo-test");
    for (u8 i = 0; i < 12; ++i) {
        const Industry ind = static_cast<Industry>(i);
        const Logo a = logo_for(s.child(u64{i}), ind), b = logo_for(s.child(u64{i}), ind);
        CHECK(a == b);
        CHECK(a.palette == palette_for(ind));
        CHECK(a.ground != a.ink);
        const auto shapes = logo_shapes(a);
        CHECK(shapes.size() >= 2);
        for (const auto& sh : shapes) {
            CHECK(sh.points.size() >= 3);
            for (const auto& p : sh.points) {
                CHECK(p[0] >= -1000 && p[0] <= 1000);
                CHECK(p[1] >= -1000 && p[1] <= 1000);
            }
            // convex: every turn the same way (or straight)
            i64 sign = 0;
            bool convex = true;
            for (usize k = 0; k < sh.points.size(); ++k) {
                const auto& p0 = sh.points[k];
                const auto& p1 = sh.points[(k + 1) % sh.points.size()];
                const auto& p2 = sh.points[(k + 2) % sh.points.size()];
                const i64 cross = i64{p1[0] - p0[0]} * (p2[1] - p1[1]) - i64{p1[1] - p0[1]} * (p2[0] - p1[0]);
                if (cross != 0) {
                    if (sign != 0 && (cross > 0) != (sign > 0)) convex = false;
                    sign = cross;
                }
            }
            CHECK(convex);
        }
    }
    // every mark, unturned, lies across the logo's centre: on both sides of it, left and right
    for (u8 m = 0; m < static_cast<u8>(LogoMark::Count); ++m) {
        Logo l;
        l.mark = static_cast<LogoMark>(m);
        const auto shapes = logo_shapes(l);
        i32 lo = 0, hi = 0;
        for (usize k = 1; k < shapes.size(); ++k)
            for (const auto& p : shapes[k].points) lo = std::min(lo, p[0]), hi = std::max(hi, p[0]);
        CHECK(lo <= -200);
        CHECK(hi >= 200);
    }
}

TEST("logo", "the 24 teams' logos differ from one another, in their industries' palettes, ink apart from ground") {
    const auto industries = team_industries();
    for (u64 w = 1; w <= 20; ++w) {
        const auto logos = distinct_logos(Seed{w}, industries);
        CHECK_EQ(logos.size(), industries.size());
        for (usize a = 0; a < logos.size(); ++a) {
            CHECK(logos[a].palette == palette_for(industries[a]));
            const i32 contrast = std::abs(luma(ink_colour(logos[a])) - luma(ground_colour(logos[a])));
            CHECK(contrast >= 150);
            for (usize b = 0; b < a; ++b) CHECK(logo_distance(logos[a], logos[b]) >= 2);
        }
        CHECK(distinct_logos(Seed{w}, industries) == logos);
    }
    // no red: the alarm colour is kept for alarms (§14)
    for (u8 p = 0; p < static_cast<u8>(Palette::Count); ++p)
        for (const Rgb& c : palette_colours(static_cast<Palette>(p))) CHECK(!(c.r > 180 && c.g < 100 && c.b < 100));
}

TEST("logo", "the groups' names: steady from the seed, flavoured by the tradition, different across the teams") {
    const Seed world = Seed{5}.child("names");
    const auto industries = team_industries();
    std::set<std::string> seen;
    for (u8 k = 0; k < industries.size(); ++k) {
        const TeamGroup g = team_group(world, k, industries[k], Tradition::Finnic);
        CHECK(!g.name.empty());
        CHECK(g.name == team_group(world, k, industries[k], Tradition::Finnic).name);
        seen.insert(g.name);
        for (unsigned char ch : g.name) CHECK(ch < 128); // the font is ASCII
    }
    CHECK(seen.size() >= industries.size() - 1);
    // together, no two share their first word
    std::set<std::string> firsts;
    for (const TeamGroup& g : team_groups(world, industries, Tradition::Finnic)) firsts.insert(g.name.substr(0, g.name.find(' ')));
    CHECK_EQ(firsts.size(), industries.size());
    // the same seed in two traditions sounds different
    i32 differ = 0;
    for (u8 k = 0; k < industries.size(); ++k)
        differ += team_group(world, k, industries[k], Tradition::Japanese).name !=
                  team_group(world, k, industries[k], Tradition::Arabic).name;
    CHECK(differ >= 20);
}
