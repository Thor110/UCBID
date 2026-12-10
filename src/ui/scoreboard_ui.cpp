// ui: the scoreboard and the time-lapse (DESIGN.md §5, §17.3; roadmap step 13), on L.
//
// The time-lapse first: the snapshot stone as each snapshot found it, drawn from the few numbers the
// world kept (the sky as bright as the Sun was, the ground round the stone from green to dry, and the
// crowd who came, down to a lone caretaker in a suit). Played, or stepped through, a snapshot at a time.
// Then the population over the whole game, and the score: the ending once there is one, the time
// survived, the lives saved and lost, the resources used, the grid. Open at any time as the scoreboard
// so far; the ending opens it by itself.
//
// The stone (§17.3) is made here from its parts, not from the image: the emblem (the Earth inside a
// gear) at the centre, concentric rings, six engraved circles for the tripods, a star chart round one
// of the outer rings, pictographs between, the degrees round the edge. Its stars and pictographs come
// from the world's seed, so every game's stone is its own, and the same each time it is drawn.
#include "ui/panel.hpp"
#include "ui/screens.hpp"

#include "core/random.hpp"
#include "core/text.hpp"
#include "gen/star.hpp"
#include "sim/score.hpp"

#include <algorithm>
#include <cmath>

namespace ucbid::ui {

namespace pal = palette;

std::string date_text(GameSeconds t); // centre_ui.cpp

namespace {

using Pt = std::pair<float, float>;
constexpr float kTau = 6.28318530718f;
constexpr float kTilt = 0.42f; // the stone seen from above at a slant: its circles are ellipses

Colour mix(Colour a, Colour b, float t) {
    auto m = [t](u8 x, u8 y) { return static_cast<u8>(static_cast<float>(x) + (static_cast<float>(y) - static_cast<float>(x)) * t); };
    return {m(a.r, b.r), m(a.g, b.g), m(a.b, b.b), m(a.a, b.a)};
}

struct Painter {
    std::vector<Vtx> tris;
    void tri(Pt a, Pt b, Pt c, Colour col) {
        tris.insert(tris.end(), {{a.first, a.second, col}, {b.first, b.second, col}, {c.first, c.second, col}});
    }
    void quad(Pt a, Pt b, Pt c, Pt d, Colour col) { tri(a, b, c, col), tri(a, c, d, col); }
    void rect(float x, float y, float w, float h, Colour col) { quad({x, y}, {x + w, y}, {x + w, y + h}, {x, y + h}, col); }
    // a line `w` pixels wide
    void line(Pt a, Pt b, float w, Colour col) {
        const float dx = b.first - a.first, dy = b.second - a.second;
        const float l = std::max(1e-4f, std::sqrt(dx * dx + dy * dy));
        const float nx = -dy / l * w / 2, ny = dx / l * w / 2;
        quad({a.first + nx, a.second + ny}, {b.first + nx, b.second + ny}, {b.first - nx, b.second - ny}, {a.first - nx, a.second - ny}, col);
    }
};

// The stone's frame: a point so far out (in stone radii) at an angle, seen at a slant.
struct Stone {
    float cx, cy, r;
    Pt at(float rad, float a) const { return {cx + rad * r * std::cos(a), cy + rad * r * kTilt * std::sin(a)}; }
    // a band between two radii, between two angles
    void band(Painter& p, float r0, float r1, Colour c, float a0 = 0, float a1 = kTau, int n = 96) const {
        for (int i = 0; i < n; ++i) {
            const float u = a0 + (a1 - a0) * static_cast<float>(i) / static_cast<float>(n);
            const float v = a0 + (a1 - a0) * static_cast<float>(i + 1) / static_cast<float>(n);
            p.quad(at(r0, u), at(r0, v), at(r1, v), at(r1, u), c);
        }
    }
    // a small engraved circle on the stone, round a point of it
    void ring_at(Painter& p, Pt c, float rad, float width, Colour col, int n = 24) const {
        for (int i = 0; i < n; ++i) {
            const float u = kTau * static_cast<float>(i) / static_cast<float>(n), v = kTau * static_cast<float>(i + 1) / static_cast<float>(n);
            auto pt = [&](float rr, float a) { return Pt{c.first + rr * r * std::cos(a), c.second + rr * r * kTilt * std::sin(a)}; };
            p.quad(pt(rad, u), pt(rad, v), pt(rad + width, v), pt(rad + width, u), col);
        }
    }
};

void draw_stone(Painter& p, const Stone& st, Seed seed) {
    const Colour face{200, 194, 182}, cut{148, 142, 132}, deep{118, 112, 104};
    st.band(p, 1.0f, 1.05f, Colour{92, 88, 82});           // its cut edge, in shadow
    st.band(p, 0, 1.0f, face);
    st.band(p, 0.92f, 1.0f, mix(face, cut, 0.35f));        // the degrees' ring
    for (int d = 0; d < 360; d += 5) {                     // the degrees of rotation round the edge
        const float a = kTau * static_cast<float>(d) / 360;
        p.line(st.at(d % 30 == 0 ? 0.925f : 0.955f, a), st.at(0.995f, a), d % 30 == 0 ? 1.6f : 1.0f, deep);
    }
    st.band(p, 0.78f, 0.9f, mix(face, Colour{70, 84, 104}, 0.35f)); // the star chart, the sky over the site
    Rng rng(seed.child("stone").child("stars"));
    for (int i = 0; i < 110; ++i) {
        const float a = kTau * static_cast<float>(rng.below(3600)) / 3600;
        const float rad = 0.79f + 0.10f * static_cast<float>(rng.below(1000)) / 1000;
        const float size = 0.6f + static_cast<float>(rng.below(3)) * 0.6f;
        const Pt c = st.at(rad, a);
        p.rect(c.first - size, c.second - size * 0.6f, size * 2, size * 1.2f, Colour{236, 236, 220});
    }
    for (float rad : {0.3f, 0.45f, 0.66f, 0.78f, 0.9f, 0.92f}) st.band(p, rad - 0.004f, rad + 0.004f, cut, 0, kTau, 120);
    // the six circles for the tripods
    for (int k = 0; k < 6; ++k) st.ring_at(p, st.at(0.555f, kTau * static_cast<float>(k) / 6 + kTau / 12), 0.05f, 0.012f, deep);
    // pictographs between the rings
    Rng glyphs(seed.child("stone").child("pictographs"));
    for (int k = 0; k < 12; ++k) {
        const Pt c = st.at(0.72f, kTau * static_cast<float>(k) / 12 + kTau / 24);
        const float s = st.r * 0.035f;
        switch (glyphs.below(4)) {
        case 0: p.line({c.first - s, c.second + s * 0.5f}, {c.first, c.second - s * 0.5f}, 1.4f, deep);
                p.line({c.first, c.second - s * 0.5f}, {c.first + s, c.second + s * 0.5f}, 1.4f, deep); break; // a peak
        case 1: p.line({c.first - s, c.second}, {c.first + s, c.second}, 1.4f, deep);
                p.line({c.first, c.second - s * 0.5f}, {c.first, c.second + s * 0.5f}, 1.4f, deep); break; // a cross
        case 2: for (int j = -1; j <= 1; ++j) p.rect(c.first + static_cast<float>(j) * s * 0.7f - 1.5f, c.second - 1, 3, 2, deep); break;
        default: p.line({c.first - s, c.second}, {c.first - s * 0.3f, c.second - s * 0.4f}, 1.4f, deep);
                 p.line({c.first - s * 0.3f, c.second - s * 0.4f}, {c.first + s * 0.3f, c.second}, 1.4f, deep);
                 p.line({c.first + s * 0.3f, c.second}, {c.first + s, c.second - s * 0.4f}, 1.4f, deep); break; // a wave
        }
    }
    // the emblem: the Earth inside a gear of twelve teeth
    st.band(p, 0.155f, 0.21f, Colour{120, 120, 116}, 0, kTau, 96);
    for (int t = 0; t < 12; ++t) {
        const float a = kTau * static_cast<float>(t) / 12;
        st.band(p, 0.21f, 0.245f, Colour{120, 120, 116}, a - 0.11f, a + 0.11f, 4);
    }
    st.band(p, 0, 0.14f, Colour{58, 104, 150});
    st.band(p, 0.02f, 0.1f, Colour{86, 134, 82}, 0.4f, 1.6f, 12);
    st.band(p, 0.04f, 0.12f, Colour{86, 134, 82}, 3.3f, 4.4f, 12);
}

// One person standing at (x, y), their feet there: `h` pixels tall.
void person(Painter& p, float x, float y, float h, Colour clothes, bool suit) {
    const float w = h * 0.32f;
    p.rect(x - w / 2, y - h * 0.78f, w, h * 0.78f, suit ? Colour{226, 226, 220} : clothes);
    p.rect(x - w * 0.36f, y - h, w * 0.72f, h * 0.24f, suit ? Colour{90, 140, 170} : Colour{196, 150, 116}); // the head, or the visor
}

void draw_snapshot(const sim::Snapshot& sn, Seed seed, Rect r, DrawList& out) {
    Painter p;
    // the sky, as bright as the Sun is, and the ground round the stone
    const float bright = std::clamp(static_cast<float>(sn.brightness_ppm - 1'000'000) / 210'000.0f, 0.0f, 1.0f);
    static const Colour kSky[] = {{96, 146, 204}, {140, 150, 170}, {176, 158, 132}, {214, 188, 150}};
    static const Colour kGround[] = {{70, 112, 62}, {128, 122, 72}, {122, 102, 82}, {170, 142, 110}};
    const usize g = static_cast<usize>(sn.ground);
    const float horizon = r.y + r.h * 0.36f;
    const Colour sky = mix(kSky[g], Colour{240, 236, 226}, bright * 0.5f);
    p.quad({r.x, r.y}, {r.x + r.w, r.y}, {r.x + r.w, horizon}, {r.x, horizon}, mix(sky, Colour{30, 50, 80}, 0.25f));
    p.quad({r.x, horizon - r.h * 0.12f}, {r.x + r.w, horizon - r.h * 0.12f}, {r.x + r.w, horizon}, {r.x, horizon}, sky);
    p.quad({r.x, horizon}, {r.x + r.w, horizon}, {r.x + r.w, r.y + r.h}, {r.x, r.y + r.h}, kGround[g]);
    // the Sun, its glare wider the brighter it is
    const float sx = r.x + r.w * 0.82f, sy = r.y + r.h * 0.12f, sr = r.h * 0.035f;
    const Stone sun{sx, sy, sr};
    sun.band(p, 1.0f, 2.2f + 5.0f * bright, Colour{255, 240, 200, static_cast<u8>(50 + 60 * bright)}, 0, kTau, 48);
    sun.band(p, 0, 1.0f, Colour{255, 250, 236}, 0, kTau, 48);
    // the stone, and the camera on its tripod
    const float rad = std::min(r.w * 0.33f, r.h * 0.5f / kTilt / 2);
    const Stone st{r.x + r.w * 0.5f, r.y + r.h * 0.68f, rad};
    draw_stone(p, st, seed);
    {
        const Pt c = st.at(0.555f, kTau / 12 + kTau / 6 * 3); // on the circle nearest the viewer's left
        const float th = rad * 0.22f;
        const Colour leg{40, 40, 44};
        p.line({c.first - th * 0.25f, c.second}, {c.first, c.second - th}, 1.4f, leg);
        p.line({c.first + th * 0.25f, c.second}, {c.first, c.second - th}, 1.4f, leg);
        p.line({c.first, c.second + th * 0.08f}, {c.first, c.second - th}, 1.4f, leg);
        p.rect(c.first - th * 0.14f, c.second - th * 1.12f, th * 0.28f, th * 0.16f, Colour{24, 24, 28});
    }
    // the crowd, round the stone and on its rim, the nearest last
    struct Who {
        float x, y;
        Colour c;
    };
    std::vector<Who> crowd;
    Rng rng(seed.child("crowd").child(static_cast<u64>(sn.time)));
    static const Colour kClothes[] = {{186, 92, 62}, {72, 96, 140}, {214, 170, 82}, {92, 120, 90}, {150, 80, 110}, {70, 70, 76}, {200, 200, 190}};
    for (i32 i = 0; i < sn.crowd; ++i) {
        const float a = kTau * static_cast<float>(rng.below(3600)) / 3600;
        float out_r = sn.crowd == 1 ? 0.62f : 0.96f + 0.7f * static_cast<float>(rng.below(1000)) / 1000;
        // kept in the picture: no further towards the viewer than its bottom edge allows
        const float room = (r.y + r.h - 3 - st.cy) / (rad * kTilt);
        if (std::sin(a) > 0) out_r = std::min(out_r, room / std::sin(a));
        const Pt at = st.at(out_r, a);
        crowd.push_back({at.first, at.second, kClothes[rng.below(std::size(kClothes))]});
    }
    std::sort(crowd.begin(), crowd.end(), [](const Who& a, const Who& b) { return a.y < b.y; });
    const bool caretaker = sn.crowd == 1 && sn.residents == 0;
    for (const Who& w : crowd) {
        // nearer is lower on the screen, and a little taller
        const float depth = (w.y - (st.cy - rad * kTilt)) / (2 * rad * kTilt);
        person(p, w.x, w.y, rad * (0.13f + 0.05f * depth), w.c, caretaker);
    }
    out.triangles(std::move(p.tris));
}

std::string tonnes_text(i64 t) {
    if (t >= 1'000'000'000) return group_thousands(t / 1'000'000) + " million t";
    return group_thousands(t) + " t";
}

std::string years_text(i64 years) {
    if (years >= 1'000'000) return group_thousands(years / 1'000'000) + " million years";
    return group_thousands(years) + (years == 1 ? " year" : " years");
}

// The population over the game, on a scale of the years since the start that gives each tenfold the
// same room (the first centuries would vanish beside the millions of years otherwise).
void draw_curve(const sim::Score& sc, Rect r, const UiInput& in, float ts, DrawList& out) {
    if (sc.curve.size() < 2) return;
    i64 most = 1;
    for (const auto& pt : sc.curve) most = std::max(most, pt.population);
    const double last_years = std::max(1.0, static_cast<double>(sc.curve.back().time) / kYear);
    const float g = DrawList::kGlyph * ts;
    const Rect plot{r.x + g * 0.8f, r.y + g * 1.6f, r.w - g * 1.6f, r.h - g * 3.4f};
    auto x_of = [&](GameSeconds t) {
        return plot.x + plot.w * static_cast<float>(std::log10(1 + static_cast<double>(t) / kYear) / std::log10(1 + last_years));
    };
    auto y_of = [&](i64 n) { return plot.y + plot.h * (1 - static_cast<float>(static_cast<double>(n) / static_cast<double>(most))); };
    Painter p;
    p.line({plot.x, plot.y + plot.h}, {plot.x + plot.w, plot.y + plot.h}, 1, pal::kLine); // the baseline
    // the tens of years, a tick each
    for (double y = 1; y <= last_years; y *= 10) {
        const float x = x_of(static_cast<GameSeconds>(y * kYear));
        p.line({x, plot.y + plot.h}, {x, plot.y + plot.h + g * 0.3f}, 1, pal::kLine);
    }
    for (usize i = 1; i < sc.curve.size(); ++i)
        p.line({x_of(sc.curve[i - 1].time), y_of(sc.curve[i - 1].population)}, {x_of(sc.curve[i].time), y_of(sc.curve[i].population)}, 2,
               pal::kTeal);
    // hovering: the nearest point, with its year and its people
    const usize hover_none = sc.curve.size();
    usize hover = hover_none;
    if (plot.contains(in.mouse_x, in.mouse_y) || Rect{plot.x, r.y, plot.w, r.h}.contains(in.mouse_x, in.mouse_y)) {
        float best = 1e9f;
        for (usize i = 0; i < sc.curve.size(); ++i) {
            const float d = std::fabs(x_of(sc.curve[i].time) - in.mouse_x);
            if (d < best) best = d, hover = i;
        }
    }
    if (hover != hover_none) {
        const float x = x_of(sc.curve[hover].time), y = y_of(sc.curve[hover].population);
        p.line({x, plot.y}, {x, plot.y + plot.h}, 1, pal::kDim);
        p.rect(x - 3, y - 3, 6, 6, pal::kAmber);
    }
    out.triangles(std::move(p.tris));
    // the scale's words: the most, and the decades at either end
    out.text(r.x + g * 0.8f, r.y + g * 0.4f, "People, all of humanity: at most " + group_thousands(most), pal::kDim, ts);
    const float base = plot.y + plot.h + g * 0.5f;
    out.text(plot.x, base, "the start", pal::kDim, ts);
    const std::string end = years_text(static_cast<i64>(last_years)) + " on";
    out.text_right(plot.x + plot.w, base, end, pal::kDim, ts);
    // the scale's note between them, where it fits
    const std::string note = "each tenfold of years the same width";
    const float nw = DrawList::text_width(note, ts), mid = plot.x + plot.w / 2;
    if (mid - nw / 2 > plot.x + DrawList::text_width("the start", ts) + g && mid + nw / 2 < plot.x + plot.w - DrawList::text_width(end, ts) - g)
        out.text(mid - nw / 2, base, note, pal::kDim, ts);
    // the last value, labelled where it ends; or the one hovered
    const auto& at = hover != hover_none ? sc.curve[hover] : sc.curve.back();
    const std::string label = (at.time < kYear * 10'000 ? date_text(at.time) : "year " + group_thousands(2126 + at.time / kYear)) + ": " +
                              group_thousands(at.population);
    const float lx = std::min(x_of(at.time) + g * 0.4f, plot.x + plot.w - DrawList::text_width(label, ts));
    const float above = y_of(at.population) - g * 1.4f;
    out.text(std::max(plot.x, lx), above >= plot.y ? above : y_of(at.population) + g * 0.6f, label, pal::kText, ts); // under it near the top
}

} // namespace

float Interface::draw_scoreboard(const UiInput& in, float x, float w, float h, DrawList& out) {
    if (!score_open_ || !session_) return 0;
    const float s = text_scale();
    const float g = DrawList::kGlyph * s;
    const float ts = s * 0.75f;
    const sim::World& world = session_->world();
    const sim::Score sc = sim::score(world);
    const auto& shots = world.snapshots();

    Panel p;
    p.wrap_at(70);
    p.title(sc.ending == sim::Ending::None ? "The scoreboard so far" : "The scoreboard", "L closes");
    if (sc.ending != sim::Ending::None)
        p.heading(sim::ending_name(sc.ending), "at " + date_text(world.ended_at()),
                  sc.ending == sim::Ending::LongWait || sc.ending == sim::Ending::WidenedOrbit || sc.ending == sim::Ending::Departure
                      ? pal::kTeal
                      : pal::kAlarm);

    // the time-lapse
    p.heading("The snapshot stone", shots.empty() ? std::string("not yet laid") : std::to_string(shots.size()) + " snapshots");
    if (shots.empty()) {
        p.para("The First Centre's founding stone is laid beside the pit when it first keeps its people on its own loops. "
               "From then a snapshot is taken from it every generation, and at every great moment.",
               pal::kDim);
    } else {
        const i64 n = static_cast<i64>(shots.size());
        if (lapse_at_ >= n) lapse_at_ = -1;
        if (lapse_playing_) {
            if (lapse_at_ < 0) lapse_at_ = 0;
            lapse_ms_ += in.real_ms;
            // the whole lapse in about half a minute, however many snapshots; none faster than 8 a second
            if (lapse_ms_ >= std::clamp<i64>(30'000 / n, 120, 700)) {
                lapse_ms_ = 0;
                if (++lapse_at_ >= n) lapse_at_ = n - 1, lapse_playing_ = false;
            }
        }
        const i64 at = lapse_at_ < 0 ? n - 1 : lapse_at_;
        const sim::Snapshot& sn = shots[static_cast<usize>(at)];
        const Seed seed = world.seed();
        p.canvas(60, 19, [sn, seed](Rect r, DrawList& o) { draw_snapshot(sn, seed, r, o); });
        p.text(date_text(sn.time) + ": " + sim::moment_name(sn.moment), pal::kAmber);
        std::string who = sn.crowd == 0 ? "no one comes to the stone"
                          : sn.crowd == 1 && sn.residents == 0 ? "a lone caretaker, in a suit"
                                                               : group_thousands(sn.crowd) + " at the stone";
        p.text("The Sun at " + sim::brightness_text(sn.brightness_ppm) + " of today's; " + who, pal::kText, 1);
        p.text(sn.residents > 0 ? group_thousands(sn.residents) + " live in the First Centre, its dividend " + std::to_string(sn.wellbeing)
                                : "No one lives in the First Centre",
               pal::kDim, 1);
        p.bar(n > 1 ? static_cast<double>(at) / static_cast<double>(n - 1) : 1.0,
              "Snapshot " + group_thousands(at + 1) + " of " + group_thousands(n));
        p.buttons({{"First", at > 0, [this] { lapse_at_ = 0, lapse_playing_ = false; }},
                   {"Earlier", at > 0, [this, at] { lapse_at_ = at - 1, lapse_playing_ = false; }},
                   {lapse_playing_ ? "Pause" : "Play", n > 1,
                    [this, at, n] {
                        if (!lapse_playing_ && at >= n - 1) lapse_at_ = 0;
                        lapse_playing_ = !lapse_playing_;
                        lapse_ms_ = 0;
                    },
                    true},
                   {"Later", at < n - 1, [this, at] { lapse_at_ = at + 1, lapse_playing_ = false; }},
                   {"Latest", at < n - 1, [this] { lapse_at_ = -1, lapse_playing_ = false; }}});
    }

    // the population over the game
    p.gap();
    p.canvas(60, 9, [&sc, &in, ts](Rect r, DrawList& o) { draw_curve(sc, r, in, ts, o); });

    // the numbers
    p.gap();
    p.heading("Time survived", format_duration(sc.time) + " of " + format_duration(sc.horizon));
    p.bar(static_cast<double>(sc.time) / static_cast<double>(std::max<GameSeconds>(1, sc.horizon)),
          "to the horizon, " + date_text(sc.horizon));
    char share[32];
    std::snprintf(share, sizeof share, "%lld.%04lld%%", static_cast<long long>(sc.saved_ppm / 10'000),
                  static_cast<long long>(sc.saved_ppm % 10'000));
    p.heading("Lives saved", group_thousands(sc.saved), sc.saved > 0 ? pal::kTeal : pal::kAmber);
    p.text(std::string(share) + " of the " + group_thousands(sc.alive) + " alive, in habitats that keep themselves", pal::kText, 1);
    p.heading("Lives lost", group_thousands(sc.lost_total), sc.lost_total > 0 ? pal::kAmber : pal::kDim);
    for (usize l = 0; l < sim::kLosses; ++l)
        if (sc.lost[l] > 0) p.text(std::string("to ") + sim::loss_name(static_cast<sim::Loss>(l)) + ": " + group_thousands(sc.lost[l]), pal::kText, 1);
    p.heading("Resources used");
    p.text("Rock dug: " + tonnes_text(sc.dug_t) + "; recovered and composted: " + tonnes_text(sc.recovered_t), pal::kText, 1);
    p.text("The old cities' stock: " + tonnes_text(sc.legacy_drawn_t) + " drawn, " + tonnes_text(sc.legacy_left_t) + " left", pal::kText, 1);
    p.heading("The OLAP grid", std::to_string(sc.arcs) + " of 72 arcs in service", sc.arcs > 0 ? pal::kTeal : pal::kDim);
    if (sc.passes > 0 || sc.colonists > 0) {
        // the far end-game (roadmap 16)
        auto au = [](i64 micro) {
            std::string f = std::to_string(micro % 1'000'000);
            while (f.size() < 6) f.insert(f.begin(), '0');
            return std::to_string(micro / 1'000'000) + "." + f + " AU";
        };
        p.heading("The asteroid programme", group_thousands(sc.passes) + " passes", pal::kTeal);
        p.text("The orbit " + (sc.far_micro_au != sc.orbit_micro_au ? "out to " + au(sc.far_micro_au) + " at its far end"
                                                                    : au(sc.orbit_micro_au)) +
                   "; the sunlight " + sim::brightness_text(sc.sunlight_ppm) + " of the start's",
               pal::kText, 1);
        if (sc.colonists > 0)
            p.text("Gone to the stars: " + group_thousands(sc.colonists) + ", saved only if a ship is known to arrive", pal::kText, 1);
    }
    p.heading(world.generated_planet() ? "Its star" : "The Sun", sim::brightness_text(sc.sun_ppm) + " of today's");
    const auto& stages = sim::end_stages();
    p.text(std::to_string(sc.stages) + " of the " + std::to_string(stages.size()) + " stages of the end passed", pal::kText, 1);
    if (sc.stages < stages.size()) {
        const GameSeconds when = world.stage_years(sc.stages) * kYear;
        p.text("Next: " + std::string(stages[sc.stages].title) + (when > sc.horizon ? ", after the horizon" : ", in " + format_duration(when - sc.time)),
               pal::kDim, 1);
    }
    {
        // the clock from the physics (gen/star.hpp; the night's N15): Earth's, and a planet from this seed
        auto myr = [](i64 years) { return group_thousands(years / 1'000'000) + " million years"; };
        auto celsius = [](i64 dk) {
            const i64 c = dk - 2732;
            return std::string(c < 0 ? "-" : "") + std::to_string(std::abs(c) / 10) + "." + std::to_string(std::abs(c) % 10) + " C";
        };
        const gen::PlanetClock earth = gen::planet_clock(gen::earth_params());
        p.para(std::string(world.generated_planet() ? "The Earth, for comparison" : "From the physics") + ": a " + gen::star_class(earth.star_kelvin) + " star of " + std::to_string(earth.star_kelvin) +
                   " K, " + myr(earth.left_myr * 1'000'000) + " left on the main sequence; an average " +
                   celsius(earth.surface_dk) + " at the surface; the oceans lost in " + myr(earth.stage_years[2]) + ".",
               pal::kDim, 1);
        const gen::PlanetParams other = world.planet() ? *world.planet() : gen::random_params(world.seed());
        const gen::PlanetClock oc = gen::planet_clock(other);
        auto milli = [](i64 m) { return std::to_string(m / 1000) + "." + std::to_string(m % 1000 / 100); };
        p.para((world.generated_planet() ? "This game's planet: " + world.planet_name()
                                         : "A planet from this seed (a new game on a random planet plays one): " +
                                               gen::planet_name(world.seed())) +
                   ", round a " +
                   gen::star_class(oc.star_kelvin) + " star of " + milli(other.star_milli) + " suns; its year " +
                   std::to_string(oc.year_days_milli / 1000) + " days, its gravity " + milli(oc.gravity_milli) + " g, " +
                   celsius(oc.surface_dk) + " on average, " + std::to_string(other.water_permille / 10) +
                   "% sea; its land plants would fail in " + myr(oc.stage_years[0]) + ", its oceans in " +
                   myr(oc.stage_years[2]) + ".",
               pal::kDim, 1);
    }
    p.heading("The AI's trust", std::to_string(sc.trust) + " of 100",
              sc.trust >= 60 ? pal::kTeal : sc.trust >= 35 ? pal::kAmber : pal::kAlarm);
    p.text(sc.meetings == 0 ? "The General Meeting has not sat yet; the committees' trust: " + std::to_string(sc.committee_trust)
                            : "The General Meeting's, after " + group_thousands(sc.meetings) + " meetings; the committees': " +
                                  std::to_string(sc.committee_trust),
           pal::kText, 1);
    p.text(std::string("The mandate: ") + civic::mandate_name(sc.mandate) +
               (sc.ais > 1 ? "; AI " + std::to_string(sc.ais) + ", after " + std::to_string(sc.ais - 1) + " dismissed" : ""),
           sc.ais > 1 ? pal::kAmber : pal::kText, 1);

    p.place(&panel_states_["score"], panel_room(w, h));
    const Rect r = p.draw(in, out, x, g * 4.4f, g * 30, w * 0.5f, s, sc.ending == sim::Ending::Lost || sc.ending == sim::Ending::Dismissed ? pal::kAlarm : pal::kTeal);
    panels_.push_back(r);
    return r.x + r.w;
}

} // namespace ucbid::ui
