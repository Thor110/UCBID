// ui: the views beneath the surface (DESIGN.md §9.6, roadmap step 5): which view the globe shows, its
// legend, the selected cell's column in words, and the cut-away: the crust in section beneath the
// selected cell, west to east, with the deepest buildable level drawn through it.
#include "ui/screens.hpp"

#include "core/text.hpp"
#include "core/time.hpp"
#include "view/look.hpp"
#include "gen/cavern.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <set>

namespace ucbid::ui {

namespace pal = palette;

namespace {

Colour colour_of(view::Rgb c, float a = 1) {
    auto b = [](float v) { return static_cast<u8>(std::clamp(v, 0.0f, 1.0f) * 255.0f + 0.5f); };
    return {b(c.r), b(c.g), b(c.b), static_cast<u8>(a * 255.0f + 0.5f)};
}

std::string metres(i64 m) { return group_thousands(m) + " m"; }

// Barton's Q, from thousandths: "0.03", "4.2", "35"
std::string q_text(i64 q_milli) {
    char buf[32];
    if (q_milli < 100) std::snprintf(buf, sizeof buf, "%.3f", static_cast<double>(q_milli) / 1000.0);
    else if (q_milli < 10'000) std::snprintf(buf, sizeof buf, "%.1f", static_cast<double>(q_milli) / 1000.0);
    else std::snprintf(buf, sizeof buf, "%lld", static_cast<long long>((q_milli + 500) / 1000));
    return buf;
}

std::string km_text(i64 m) {
    char buf[32];
    if (std::llabs(m) >= 10000) std::snprintf(buf, sizeof buf, "%lld km", static_cast<long long>((m + (m >= 0 ? 500 : -500)) / 1000));
    else std::snprintf(buf, sizeof buf, "%.1f km", static_cast<double>(m) / 1000.0);
    return buf;
}

std::string celsius(i32 mc) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%d\xC2\xB0" "C", static_cast<int>(std::lround(mc / 1000.0)));
    return buf;
}

// A gradient bar from a colour scale, lo to hi.
template <class Scale>
void gradient(DrawList& out, Rect r, double lo, double hi, const Scale& scale) {
    constexpr int kSteps = 48;
    for (int i = 0; i < kSteps; ++i) {
        const double v = lo + (hi - lo) * (i + 0.5) / kSteps;
        out.fill({r.x + r.w * static_cast<float>(i) / kSteps, r.y, r.w / kSteps + 0.5f, r.h}, colour_of(scale(v)));
    }
    out.outline(r, pal::kLine);
}

constexpr gen::Rock kSurfaceRocks[] = {gen::Rock::Sand,   gen::Rock::Sandstone, gen::Rock::Mudstone, gen::Rock::Limestone,
                                       gen::Rock::Evaporite, gen::Rock::Tuff,   gen::Rock::Basalt,   gen::Rock::Andesite,
                                       gen::Rock::Rhyolite, gen::Rock::Granite, gen::Rock::Diorite,  gen::Rock::Gabbro,
                                       gen::Rock::Gneiss,   gen::Rock::Ice};

} // namespace

void Interface::set_geology(const gen::Geology* geology) {
    geology_ = geology;
    column_.reset();
    section_ = {};
    centre_.reset();
    centre_tried_ = false;
    pit_shape_.reset();
    facts_for_.reset();
    design_for_.reset();
    pit_design_ = {};
    pit_tonnes_ = -1;
    if (!geology_) layer_ = view::Layer::Surface;
}

void Interface::set_layer(view::Layer layer) {
    if (layer != view::Layer::Surface && !geology_) {
        status("The views beneath the surface need the Earth anchor (data/earth.anchor).");
        return;
    }
    layer_ = layer;
}

const gen::Column* Interface::column_of(u32 i) {
    if (!geology_) return nullptr;
    if (!column_ || column_->first != i) column_.emplace(i, geology_->column(i));
    return &column_->second;
}

std::vector<std::string> Interface::geology_lines(u32 i) {
    std::vector<std::string> lines;
    const gen::Column* c = column_of(i);
    if (!c) return lines;
    const planet::Earth& e = geology_->earth().data();
    const gen::Summary sum = geology_->summary(i);
    const gen::Layer* first = nullptr; // the first rock beneath any soil or ice
    for (const gen::Layer& l : c->layers)
        if (l.rock != gen::Rock::Soil && l.rock != gen::Rock::Ice) {
            first = &l;
            break;
        }
    if (first)
        lines.push_back("Rock " + std::string(gen::rock_info(first->rock).name) + " (" +
                        gen::provenance_name(sum.surface_provenance) + ")");
    if (!c->layers.empty() && c->layers.front().rock == gen::Rock::Ice)
        lines.push_back("Ice " + metres(c->layers.front().bottom) + " thick (generated)");
    lines.push_back("Crust " + std::string(gen::crust_name(c->crust)) + ", " + km_text(c->crust_m) + " (generated)");
    if (c->age_myr10 >= 0) {
        char buf[64];
        std::snprintf(buf, sizeof buf, "Sea floor about %d million years old (inferred)", (c->age_myr10 + 5) / 10);
        lines.emplace_back(buf);
    }
    lines.push_back("Heat flow " + std::to_string(c->heat_flow) + " mW/m2 (inferred)");
    lines.push_back("Buildable to " + metres(c->buildable_m) + ", where the rock is " + std::to_string(gen::kBuildableC) +
                    "\xC2\xB0" "C");
    // the rock mass halfway to the buildable level (the night's N8 and N9)
    {
        const i32 at = std::max(c->buildable_m / 2, 100);
        const gen::RockMass m = gen::rock_mass_at(*c, geology_->seeds(i).cell, at);
        if (m.rock_mass) {
            const gen::Support hall = gen::design_support(m, gen::Opening::Hall, 300, 200);
            char buf[160];
            std::snprintf(buf, sizeof buf, "At %s: RMR %d (%s), Q %s, %s", metres(at).c_str(), m.rmr,
                          gen::rmr_class_name(m.rmr_class), q_text(m.q_milli).c_str(), gen::behaviour_name(m.behaviour));
            lines.emplace_back(buf);
            std::snprintf(buf, sizeof buf, "Stress %d MPa down, %d across; halls span up to %d m", (m.sv_kpa + 500) / 1000,
                          (m.sh_kpa + 500) / 1000, hall.most_dm / 10);
            lines.emplace_back(buf);
        } else {
            lines.push_back("At " + metres(at) + ": " + gen::rock_info(m.rock).name + ", " + gen::behaviour_about(m.behaviour));
        }
    }
    if (!e.plate.empty()) {
        lines.push_back("Plate " + e.plates[e.plate[i]].name);
        const planet::EarthBoundary& b = e.boundaries[e.edge[i]];
        if (b.kind != planet::BoundaryKind::None)
            lines.push_back("Nearest boundary " + std::string(planet::boundary_name(b.kind)) + ", " +
                            group_thousands(e.edge_km[i]) + " km");
    }
    return lines;
}

float Interface::draw_view_bar(const UiInput& in, float x, float y, DrawList& out) {
    const float s = text_scale();
    const float g = DrawList::kGlyph * s;
    const float ts = s * 0.75f;
    struct Item {
        std::string label;
        bool active, enabled;
        int what; // a layer, or -1 for the cut-away
    };
    std::vector<Item> items;
    const char* keys[] = {"F1", "F4", "F6", ""};
    for (int l = 0; l < static_cast<int>(view::Layer::Count); ++l) {
        const auto layer = static_cast<view::Layer>(l);
        std::string label = view::layer_name(layer);
        if (*keys[l]) label += std::string(" ") + keys[l];
        items.push_back({label, layer_ == layer, l == 0 || geology_ != nullptr, l});
    }
    items.push_back({"Cut-away C", cut_away_, geology_ != nullptr, -1});
    float cx = x;
    out.text(cx, y + g * 0.25f, "View", pal::kDim, ts);
    cx += DrawList::text_width("View ", ts) + g * 0.4f;
    for (const Item& it : items) {
        const float tw = DrawList::text_width(it.label, ts);
        const Rect r{cx - g * 0.3f, y, tw + g * 0.6f, g * 1.2f};
        const bool over = r.contains(in.mouse_x, in.mouse_y);
        out.fill(r, it.active ? pal::kPanelHi : faded(pal::kPanel, over ? 0.95f : 0.75f));
        if (it.active || over) out.outline(r, it.active ? pal::kAmber : pal::kLine);
        out.text(cx, y + g * 0.25f, it.label, !it.enabled ? faded(pal::kDim, 0.5f) : it.active ? pal::kAmber : pal::kText, ts);
        if (over && in.left_click) {
            if (it.what < 0) {
                if (geology_) cut_away_ = !cut_away_;
                else set_layer(view::Layer::Geology); // (says why not)
            } else {
                set_layer(static_cast<view::Layer>(it.what));
            }
        }
        cx += r.w + g * 0.4f;
    }
    return cx;
}

void Interface::draw_legend(float w, float h, DrawList& out) {
    if (layer_ == view::Layer::Surface || !geology_) return;
    const float s = text_scale();
    const float g = DrawList::kGlyph * s;
    const float ts = s * 0.7f;
    const float lh = g * 1.15f;
    const float lw = g * 34;
    float rows = 0;
    if (layer_ == view::Layer::Geology) rows = 7 + 4.2f;
    else if (layer_ == view::Layer::Heat) rows = 4.6f;
    else rows = 5.4f;
    const float ph = lh * rows + g * 1.6f;
    const float bottom = cut_away_ ? h - g * 3.6f - h * 0.38f - g * 0.8f : h - g * 3.8f;
    const Rect panel{w - lw - g, bottom - ph, lw, ph};
    out.fill(panel, faded(pal::kPanel, 0.9f));
    out.outline(panel, pal::kLine);
    float y = panel.y + g * 0.6f;
    const float x = panel.x + g * 0.8f;
    switch (layer_) {
    case view::Layer::Geology: {
        out.text(x, y, "Rock at the surface (GLiM)", pal::kTeal, ts);
        y += lh * 1.2f;
        for (usize k = 0; k < std::size(kSurfaceRocks); ++k) {
            const float cx = x + (k % 2 ? lw / 2 : 0), cy = y + lh * static_cast<float>(k / 2);
            out.fill({cx, cy, g * 0.9f, g * 0.8f}, colour_of(view::rock_colour(kSurfaceRocks[k])));
            out.text(cx + g * 1.3f, cy, gen::rock_info(kSurfaceRocks[k]).name, pal::kText, ts);
        }
        y += lh * 7 + g * 0.3f;
        out.text(x, y, "The sea floor's age (PB2002)", pal::kTeal, ts);
        y += lh;
        gradient(out, {x, y, lw - g * 1.6f, g * 0.7f}, 0, 180, [](double v) { return view::age_colour(v); });
        y += g * 0.9f;
        out.text(x, y, "0", pal::kDim, ts);
        out.text_right(x + lw - g * 1.6f, y, "180 million years", pal::kDim, ts);
        break;
    }
    case view::Layer::Heat: {
        out.text(x, y, "Heat flow at the surface (inferred)", pal::kTeal, ts);
        y += lh * 1.3f;
        gradient(out, {x, y, lw - g * 1.6f, g * 0.9f}, 30, 160, [](double v) { return view::heat_colour(v); });
        y += g * 1.2f;
        out.text(x, y, "30", pal::kDim, ts);
        out.text_centred({x, y, lw - g * 1.6f, g}, "95", pal::kDim, ts);
        out.text_right(x + lw - g * 1.6f, y, "160+ mW/m2", pal::kDim, ts);
        y += lh;
        out.text(x, y, "At sea from the sea floor's age; on land", pal::kDim, ts);
        y += lh * 0.9f;
        out.text(x, y, "from the nearest plate boundary's kind.", pal::kDim, ts);
        break;
    }
    default: {
        out.text(x, y, "Where the rock at the surface came from", pal::kTeal, ts);
        y += lh * 1.3f;
        const std::pair<gen::Provenance, const char*> kinds[] = {
            {gen::Provenance::Measured, "measured: GLiM at the cell"},
            {gen::Provenance::Inferred, "inferred: nearby GLiM; the sea floor's model"},
            {gen::Provenance::Generated, "generated: from the world's seed"}};
        for (const auto& [p, text] : kinds) {
            out.fill({x, y, g * 0.9f, g * 0.8f}, colour_of(view::provenance_colour(p)));
            out.text(x + g * 1.3f, y, text, pal::kText, ts);
            y += lh;
        }
        out.text(x, y + g * 0.2f, "Beneath it: the cut-away (C), layer by layer.", pal::kDim, ts);
        break;
    }
    }
}

void Interface::draw_cut_away(const UiInput& in, float w, float h, DrawList& out) {
    if (!cut_away_ || !geology_ || !grid_ || !earth_) return;
    const float s = text_scale();
    const float g = DrawList::kGlyph * s;
    const float ts = s * 0.7f;
    const float ph = h * 0.38f;
    const Rect panel{g, h - g * 3.6f - ph - g * 0.2f, w - g * 2, ph};
    out.fill(panel, faded(pal::kPanel, 0.95f));
    out.outline(panel, pal::kLine);
    // through the selected cell; or, with none, through the First Centre while its panel is open
    const planet::CellId through =
        selected_ != planet::kNoCell ? selected_ : centre_open_ && centre_ ? centre_->cell : planet::kNoCell;
    if (through == planet::kNoCell) {
        out.text_centred(panel, "Select a cell on the globe to cut away the ground beneath it.", pal::kDim, s * 0.8f);
        return;
    }

    // the section: west to east through the selected cell's centre, about as wide as the view
    static constexpr i32 kSpans[] = {12, 30, 60, 120, 200, 300, 500, 800, 1200, 2000, 3000, 4000};
    i32 span = kSpans[std::size(kSpans) - 1];
    for (i32 v : kSpans)
        if (v >= game_camera_.height_km * 0.8) {
            span = v;
            break;
        }
    constexpr int kColumns = 61;
    if (section_.geology != geology_ || section_.centre != through || section_.span_km != span) {
        section_ = {};
        section_.geology = geology_;
        section_.centre = through;
        section_.span_km = span;
        const planet::LatLng ll = grid_->centre_latlng(through);
        const view::V3 c = view::unit_from(ll.lat, ll.lng);
        view::V3 east = view::cross(view::V3{0, 0, 1}, c);
        east = view::length(east) < 1e-6 ? view::V3{1, 0, 0} : view::normalise(east);
        section_.c = c;
        section_.east = east;
        for (int k = 0; k < kColumns; ++k) {
            const double t = (static_cast<double>(k) / (kColumns - 1) - 0.5) * span / view::kEarthRadiusKm;
            const view::V3 p = c * std::cos(t) + east * std::sin(t);
            const auto i = earth_->index_of(grid_->cell_at({view::lat_of(p), view::lng_of(p)}, earth_->data().resolution));
            if (!i) continue;
            section_.index.push_back(*i);
            section_.columns.push_back(geology_->column(*i));
        }
    }
    const auto& cols = section_.columns;
    if (cols.empty()) return;

    // the frame: heights above the sea at the top, down to past the deepest buildable level (or the mantle)
    i64 up = 200, deep = 1000;
    for (const gen::Column& c : cols) {
        up = std::max<i64>(up, c.top_m);
        const i64 floor = cut_deep_ ? c.crust_m - c.top_m : c.buildable_m - c.top_m; // below the sea's level
        deep = std::max<i64>(deep, cut_deep_ ? floor * 108 / 100 : floor * 125 / 100);
        deep = std::max<i64>(deep, c.water_m + 500);
    }
    up = up * 115 / 100;
    // close by the First Centre, the section shows the pit: a few kilometres down, not ten
    bool pit_near = false;
    if (centre_ && span <= 30) {
        const planet::LatLng sl = grid_->centre_latlng(centre_->cell);
        const view::V3 su = view::unit_from(sl.lat, sl.lng);
        for (int k = 0; k <= 120 && !pit_near; ++k) {
            const double t = (k / 120.0 - 0.5) * span / view::kEarthRadiusKm;
            const view::V3 p = section_.c * std::cos(t) + section_.east * std::sin(t);
            pit_near = std::acos(std::clamp(view::dot(p, su), -1.0, 1.0)) * view::kEarthRadiusKm * 1000 <
                       pit_design_.settings.radius_m;
        }
    }
    if (pit_near && !cut_deep_) deep = std::max<i64>(1500, pit_design_.depth_dm / 10 * 3 - centre_->column.top_m);
    const float px0 = panel.x + g * 7, px1 = panel.x + panel.w - g * 17;
    const float py0 = panel.y + g * 2.2f, py1 = panel.y + panel.h - g * 1.8f;
    auto ys = [&](double alt) {
        const double f = (static_cast<double>(up) - alt) / static_cast<double>(up + deep);
        return py0 + static_cast<float>(std::clamp(f, 0.0, 1.0)) * (py1 - py0);
    };
    const float cw = (px1 - px0) / static_cast<float>(cols.size());
    const bool by_provenance = layer_ == view::Layer::Provenance;
    std::set<gen::Rock> shown;
    for (usize k = 0; k < cols.size(); ++k) {
        const gen::Column& c = cols[k];
        const float x0 = px0 + cw * static_cast<float>(k);
        if (c.water_m > 0) out.fill({x0, ys(0), cw + 0.6f, ys(c.top_m) - ys(0)}, {26, 64, 112, 255});
        for (const gen::Layer& l : c.layers) {
            const double a0 = static_cast<double>(c.top_m) - l.top, a1 = static_cast<double>(c.top_m) - l.bottom;
            if (a0 <= static_cast<double>(-deep)) break;
            const float y0 = ys(a0), y1 = ys(a1);
            if (y1 - y0 < 0.3f) continue;
            const view::Rgb rgb = by_provenance ? view::provenance_colour(l.provenance) : view::rock_colour(l.rock);
            out.fill({x0, y0, cw + 0.6f, y1 - y0}, colour_of(rgb));
            shown.insert(l.rock);
        }
        const double b = static_cast<double>(c.top_m) - c.buildable_m;
        if (b > static_cast<double>(-deep)) out.fill({x0, ys(b) - 1, cw + 0.6f, 2.5f}, pal::kAmber);
    }
    // the First Centre's pit where the section crosses it: the open air dug out, and the plan's outline
    const view::V3 site = [&] {
        if (!centre_) return view::V3{};
        const planet::LatLng ll = grid_->centre_latlng(centre_->cell);
        return view::unit_from(ll.lat, ll.lng);
    }();
    // how far from the pit's centre a point of the section is, in decimetres (or -1 off the section)
    auto pit_radius_dm = [&](float x) -> i64 {
        if (!centre_) return -1;
        const double t = ((x - px0) / (px1 - px0) - 0.5) * span / view::kEarthRadiusKm;
        const view::V3 p = section_.c * std::cos(t) + section_.east * std::sin(t);
        return static_cast<i64>(std::acos(std::clamp(view::dot(p, site), -1.0, 1.0)) * view::kEarthRadiusKm * 10000);
    };
    bool pit_shown = false;
    if (centre_) {
        const gen::PitDesign& pd = pit_design_;
        const double top = centre_->column.top_m;
        const float step = std::max(1.0f, (px1 - px0) / 600);
        int n = 0;
        for (float x = px0; x < px1; x += step, ++n) {
            const i64 rdm = pit_radius_dm(x + step / 2);
            if (rdm < 0 || rdm >= pd.settings.radius_m * 10) continue;
            pit_shown = true;
            const i32 dug = gen::dug_depth_at_dm(pd, pit_dug_dm_, rdm);
            const i32 plan = gen::dug_depth_at_dm(pd, pd.depth_dm, rdm);
            if (dug > 0) out.fill({x, ys(top), step + 0.4f, ys(top - dug / 10.0) - ys(top)}, {12, 20, 30, 255});
            if (plan > 0 && (n / 3) % 2 == 0) out.fill({x, ys(top - plan / 10.0) - 0.75f, step + 0.4f, 1.5f}, faded(pal::kAmber, 0.9f));
        }
    }
    out.fill({px0, ys(0), px1 - px0, 1}, faded(pal::kText, 0.35f)); // the sea's level
    const usize mid = cols.size() / 2;
    out.outline({px0 + cw * static_cast<float>(mid), py0, cw, py1 - py0}, faded(pal::kAmber, 0.8f));

    // the depth scale: a tick every 1, 2 or 5 of a power of ten, about six of them
    const double range = static_cast<double>(up + deep);
    double step = std::pow(10.0, std::floor(std::log10(range / 6)));
    if (range / step > 30) step *= 5;
    else if (range / step > 12) step *= 2;
    for (double a = std::ceil(-static_cast<double>(deep) / step) * step; a <= static_cast<double>(up); a += step) {
        const float y = ys(a);
        out.fill({px0 - g * 0.6f, y, g * 0.5f, 1}, pal::kDim);
        const i64 m = std::llround(a);
        out.text_right(px0 - g * 0.9f, y - g * 0.35f, m == 0 ? "sea" : (m > 0 ? "+" : "") + km_text(m), pal::kDim, ts);
    }

    // the title, the depth switch, and the edges' distances
    const std::string place = [&] {
        const planet::Earth& e = earth_->data();
        const u32 i = section_.index[std::min(mid, section_.index.size() - 1)];
        if (e.country[i] == 0) return std::string(e.land[i] ? "land" : "the open sea");
        return ascii_fold(e.region[i] ? e.regions[e.region[i]].name + ", " + e.countries[e.country[i]].name
                                      : e.countries[e.country[i]].name);
    }();
    out.text(panel.x + g, panel.y + g * 0.6f, "Cut-away, west to east through " + place, pal::kAmber, s * 0.8f);
    const std::string toggle = cut_deep_  ? "Showing: down to the mantle   (click: back)"
                               : pit_near ? "Showing: the First Centre's pit   (click: to the mantle)"
                                          : "Showing: past the deepest buildable level   (click: to the mantle)";
    const float tx = panel.x + panel.w - g - DrawList::text_width(toggle, ts);
    const Rect tr{tx - g * 0.3f, panel.y + g * 0.4f, DrawList::text_width(toggle, ts) + g * 0.6f, g * 1.2f};
    const bool over_toggle = tr.contains(in.mouse_x, in.mouse_y);
    if (over_toggle) out.outline(tr, pal::kLine);
    out.text(tx, panel.y + g * 0.6f, toggle, over_toggle ? pal::kText : pal::kDim, ts);
    if (over_toggle && in.left_click) cut_deep_ = !cut_deep_;
    out.text(px0, py1 + g * 0.5f, "W  " + group_thousands(span / 2) + " km", pal::kDim, ts);
    out.text_right(px1, py1 + g * 0.5f, group_thousands(span / 2) + " km  E", pal::kDim, ts);
    out.text_centred({px0, py1 + g * 0.5f, px1 - px0, g * 0.8f}, selected_ != planet::kNoCell ? "the selected cell" : "the First Centre",
                     pal::kAmber, ts);

    // the legend: the rocks in the section (or the provenances), and the buildable line
    float ly = py0;
    const float lx = px1 + g * 1.2f;
    if (by_provenance) {
        for (gen::Provenance p : {gen::Provenance::Measured, gen::Provenance::Inferred, gen::Provenance::Generated}) {
            out.fill({lx, ly, g * 0.9f, g * 0.8f}, colour_of(view::provenance_colour(p)));
            out.text(lx + g * 1.3f, ly, gen::provenance_name(p), pal::kText, ts);
            ly += g * 1.1f;
        }
    } else {
        for (gen::Rock r : shown) {
            if (ly > py1 - g * 2.4f) break;
            out.fill({lx, ly, g * 0.9f, g * 0.8f}, colour_of(view::rock_colour(r)));
            out.text(lx + g * 1.3f, ly, gen::rock_info(r).name, pal::kText, ts);
            ly += g * 1.1f;
        }
    }
    out.fill({lx, ly + g * 0.35f, g * 0.9f, 2.5f}, pal::kAmber);
    out.text(lx + g * 1.3f, ly, "buildable to " + std::to_string(gen::kBuildableC) + "\xC2\xB0" "C", pal::kText, ts);
    if (pit_shown) {
        ly += g * 1.1f;
        out.fill({lx, ly, g * 0.9f, g * 0.8f}, {12, 20, 30, 255});
        out.outline({lx, ly, g * 0.9f, g * 0.8f}, pal::kLine);
        out.text(lx + g * 1.3f, ly, "the pit, as dug", pal::kText, ts);
        ly += g * 1.1f;
        out.fill({lx, ly + g * 0.35f, g * 0.35f, 1.5f}, pal::kAmber);
        out.fill({lx + g * 0.55f, ly + g * 0.35f, g * 0.35f, 1.5f}, pal::kAmber);
        out.text(lx + g * 1.3f, ly, "the pit, as designed", pal::kText, ts);
    }

    // what is under the pointer
    if (in.mouse_x >= px0 && in.mouse_x < px1 && in.mouse_y >= py0 && in.mouse_y < py1) {
        const usize k = std::min(cols.size() - 1, static_cast<usize>((in.mouse_x - px0) / cw));
        const gen::Column& c = cols[k];
        const double alt = static_cast<double>(up) - (in.mouse_y - py0) / (py1 - py0) * static_cast<double>(up + deep);
        const i32 depth = static_cast<i32>(std::lround(static_cast<double>(c.top_m) - alt));
        std::string what;
        const i64 rdm = pit_radius_dm(in.mouse_x);
        const i32 pit_here = centre_ && rdm >= 0 ? gen::dug_depth_at_dm(pit_design_, pit_dug_dm_, rdm) : 0;
        const double pit_depth = centre_ ? centre_->column.top_m - alt : 0;
        if (pit_here > 0 && pit_depth >= 0 && pit_depth * 10 < pit_here)
            what = "the First Centre's pit, dug " + metres((pit_here + 5) / 10) + " deep here";
        else if (depth < 0) what = alt < 0 && c.water_m > 0 ? "the sea, " + metres(static_cast<i64>(-alt)) + " down" : "the air";
        else if (const gen::Layer* l = c.layer_at(depth); l)
        {
            what = metres(depth) + " down: " + gen::rock_info(l->rock).name + " (" + gen::provenance_name(l->provenance) +
                   "), " + celsius(c.temperature_mc(depth)) + (depth > c.buildable_m ? ", past the buildable level" : "");
            if (k < section_.index.size()) {
                const gen::RockMass m = gen::rock_mass_at(c, geology_->seeds(section_.index[k]).cell, depth);
                if (m.rock_mass)
                    what += "; RMR " + std::to_string(m.rmr) + ", Q " + q_text(m.q_milli) + ", " + gen::behaviour_name(m.behaviour);
            }
        }
        out.fill({px0 + cw * static_cast<float>(k), py0, cw, py1 - py0}, {255, 255, 255, 30});
        const float wy = panel.y + g * 1.5f;
        out.text(panel.x + g, wy, what, pal::kText, ts);
    }
}

} // namespace ucbid::ui
