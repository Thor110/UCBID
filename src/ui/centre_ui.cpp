// ui: the First Centre (DESIGN.md §6; roadmap step 6): the pit drawn on the globe as dug so far (or as
// designed), its panel (the site, the rock, the benches, how much is dug, and the spoil: the first
// lesson), and its place in the cut-away.
#include "ui/screens.hpp"

#include "core/text.hpp"
#include "core/time.hpp"
#include "view/pit.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace ucbid::ui {

namespace pal = palette;

namespace {

// "33.1 billion t", "512 million t"
std::string tonnes_text(i64 t) {
    char buf[48];
    if (t >= 1'000'000'000) std::snprintf(buf, sizeof buf, "%.1f billion t", static_cast<double>(t) / 1e9);
    else if (t >= 1'000'000) std::snprintf(buf, sizeof buf, "%.0f million t", static_cast<double>(t) / 1e6);
    else std::snprintf(buf, sizeof buf, "%s t", group_thousands(t).c_str());
    return buf;
}

std::string km3_text(i64 m3) {
    char buf[32];
    if (m3 >= 100'000'000) std::snprintf(buf, sizeof buf, "%.1f km3", static_cast<double>(m3) / 1e9);
    else std::snprintf(buf, sizeof buf, "%s m3", group_thousands(m3).c_str());
    return buf;
}

std::string metres_dm(i64 dm) { return group_thousands((dm + 5) / 10) + " m"; }

} // namespace

void Interface::update_pit() {
    scene_.pit.reset();
    if (!centre_tried_ && geology_ && grid_) {
        centre_ = gen::first_centre(*geology_, *grid_);
        centre_tried_ = true;
    }
    if (!centre_ || !session_) return;
    const gen::FirstCentre& fc = *centre_;
    const i64 tonnes = pit_plan_ ? fc.design.tonnes : gen::tonnes_dug_after(fc.design, session_->world().time());
    if (tonnes != pit_tonnes_ || !pit_shape_) {
        pit_tonnes_ = tonnes;
        pit_dug_dm_ = gen::depth_for_tonnes(fc.design, fc.column, tonnes);
        pit_spoil_ = gen::pit_spoil(fc.design, fc.column, pit_dug_dm_);
    }
    const u64 key = (static_cast<u64>(pit_dug_dm_) << 8 | static_cast<u64>(layer_) << 1 | (pit_plan_ ? 1 : 0)) + 1;
    if (!pit_shape_ || pit_shape_->key != key) {
        auto shape = std::make_shared<view::PitShape>();
        const planet::LatLng ll = grid_->centre_latlng(fc.cell);
        shape->centre = view::unit_from(ll.lat, ll.lng);
        shape->east = view::normalise(view::cross(view::V3{0, 0, 1}, shape->centre));
        shape->north = view::cross(shape->centre, shape->east);
        shape->rim_km = fc.design.settings.radius_m / 1000.0;
        auto colour = [&](gen::Rock rock, gen::Provenance p, i32 depth_dm) {
            switch (layer_) {
            case view::Layer::Geology: return view::rock_colour(rock);
            case view::Layer::Heat: return view::temperature_colour(fc.column.temperature_mc(depth_dm / 10) / 1000.0);
            case view::Layer::Provenance: return view::provenance_colour(p);
            default: return view::natural_rock_colour(rock);
            }
        };
        i32 last = 0;
        for (const gen::ProfilePoint& p : gen::pit_profile(fc.design, pit_dug_dm_)) {
            shape->rings.push_back({p.radius_dm / 10000.0, p.depth_dm / 10000.0, colour(p.rock, p.provenance, (last + p.depth_dm) / 2)});
            last = p.depth_dm;
        }
        // the heap: all the spoil so far (none of it is used until there is building, step 7), coloured as
        // the rock most of it came from
        const view::HeapSize heap = view::heap_for(static_cast<double>(pit_spoil_.loose_m3));
        if (heap.height_km > 0) {
            const gen::Layer* most_dug = nullptr;
            i64 most = -1;
            for (const gen::Layer& l : fc.column.layers) {
                const i32 a = l.top * 10, b = std::min(l.bottom * 10, pit_dug_dm_);
                if (a >= pit_dug_dm_) break;
                const i64 v = gen::volume_between_m3(fc.design, a, b);
                if (v > most) most = v, most_dug = &l;
            }
            view::Rgb c = most_dug ? colour(most_dug->rock, most_dug->provenance, 0) : view::Rgb{0.5f, 0.5f, 0.5f};
            if (layer_ == view::Layer::Surface) c = {std::min(1.0f, c.r * 1.15f), std::min(1.0f, c.g * 1.15f), std::min(1.0f, c.b * 1.15f)};
            shape->heap_base_km = heap.base_km;
            shape->heap_top_km = heap.top_km;
            shape->heap_height_km = heap.height_km;
            shape->heap_offset_km = shape->rim_km + 1.0 + heap.base_km;
            shape->heap_colour = c;
        }
        shape->key = key;
        pit_shape_ = std::move(shape);
    }
    scene_.pit = pit_shape_;
}

void Interface::go_to_first_centre() {
    if (!centre_) {
        status(geology_ ? "The First Centre's site is not in the Earth anchor." : "The First Centre needs the Earth anchor (data/earth.anchor).");
        return;
    }
    const planet::LatLng ll = grid_->centre_latlng(centre_->cell);
    // close over the pit, looking across it at about 60° from straight down
    game_camera_.fly_to(ll.lat, ll.lng, 9, 1.6, 1.05);
    centre_open_ = true;
}

std::vector<std::string> Interface::pit_lines_at(planet::CellId cell) const {
    std::vector<std::string> lines;
    if (!centre_ || !grid_ || cell == planet::kNoCell) return lines;
    const view::V3 a = [&] {
        const planet::LatLng ll = grid_->centre_latlng(cell);
        return view::unit_from(ll.lat, ll.lng);
    }();
    const view::V3 b = [&] {
        const planet::LatLng ll = grid_->centre_latlng(centre_->cell);
        return view::unit_from(ll.lat, ll.lng);
    }();
    const double km = std::acos(std::clamp(view::dot(a, b), -1.0, 1.0)) * view::kEarthRadiusKm;
    if (km * 1000 > centre_->design.settings.radius_m) return lines;
    const i32 here = gen::dug_depth_at_dm(centre_->design, pit_dug_dm_, static_cast<i64>(km * 10000));
    const i32 plan = gen::dug_depth_at_dm(centre_->design, centre_->design.depth_dm, static_cast<i64>(km * 10000));
    lines.push_back("In the First Centre's pit: dug " + metres_dm(here) + " here, of " + metres_dm(plan) + " planned");
    return lines;
}

float Interface::draw_first_centre(const UiInput& in, float w, float h, DrawList& out) {
    (void)h;
    if (!centre_open_ || !centre_) return 0;
    const gen::FirstCentre& fc = *centre_;
    const gen::PitDesign& d = fc.design;
    const float s = text_scale();
    const float g = DrawList::kGlyph * s;
    const float ts = s * 0.7f;

    std::vector<std::pair<std::string, Colour>> lines;
    auto line = [&](std::string text, Colour c = pal::kText) { lines.emplace_back(std::move(text), c); };
    std::string place = "Kymenlaakso, Finland";
    if (earth_) {
        const planet::Earth& e = earth_->data();
        const u32 i = fc.anchor_index;
        if (e.country[i]) place = ascii_fold(e.region[i] ? e.regions[e.region[i]].name + ", " + e.countries[e.country[i]].name
                                                         : e.countries[e.country[i]].name);
    }
    line(place + ": the OLAP grid's first quad station (Easy)", pal::kDim);
    const gen::Layer* rock = nullptr;
    const gen::Layer* soil = nullptr;
    for (const gen::Layer& l : fc.column.layers) {
        if (l.rock == gen::Rock::Soil && !soil) soil = &l;
        else if (l.rock != gen::Rock::Ice && !rock) rock = &l;
    }
    if (rock)
        line("Rock " + std::string(gen::rock_info(rock->rock).name) + " (" + gen::provenance_name(rock->provenance) + ")" +
             (soil ? ", under " + group_thousands(soil->bottom) + " m of soil" : std::string()));
    line("Buildable to " + group_thousands(fc.column.buildable_m) + " m; heat flow " + std::to_string(fc.column.heat_flow) + " mW/m2");
    line("");
    line("The design", pal::kTeal);
    line(group_thousands(d.settings.radius_m) + " m in radius, " + metres_dm(d.depth_dm) + " deep, " +
         std::to_string(d.settings.overall_deg) + "\xC2\xB0" " overall; " + km3_text(d.volume_m3) + ", " + tonnes_text(d.tonnes));
    // the benches, rock by rock
    struct Group {
        gen::Rock rock;
        int count = 0, face = 0;
        i32 height = 0, berm = 0;
    };
    std::vector<Group> groups;
    for (const gen::Bench& b : d.benches) {
        if (groups.empty() || groups.back().rock != b.rock) groups.push_back({b.rock});
        Group& gr = groups.back();
        ++gr.count;
        gr.face = b.face_deg;
        gr.height = std::max(gr.height, b.bottom_dm - b.top_dm);
        gr.berm = std::max(gr.berm, b.berm_dm);
    }
    for (const Group& gr : groups) {
        char buf[160];
        if (gr.berm > 0)
            std::snprintf(buf, sizeof buf, "  %s: %d bench%s of %.0f m, faces at %d\xC2\xB0, berms %.1f m", gen::rock_info(gr.rock).name,
                          gr.count, gr.count == 1 ? "" : "es", gr.height / 10.0, gr.face, gr.berm / 10.0);
        else
            std::snprintf(buf, sizeof buf, "  %s: cut back at %d\xC2\xB0 in %.0f m lifts", gen::rock_info(gr.rock).name, gr.face,
                          gr.height / 10.0);
        line(buf);
    }
    line("");
    line(pit_plan_ ? "As designed (the plan, shown dug)" : "Dug so far", pal::kTeal);
    const i64 pct = d.tonnes > 0 ? pit_tonnes_ * 100 / d.tonnes : 0;
    line(metres_dm(pit_dug_dm_) + " deep; " + km3_text(pit_spoil_.bank_m3) + ", " + tonnes_text(pit_tonnes_) + " (" +
         std::to_string(pct) + "% of the design)");
    if (!pit_plan_ && session_) {
        const i64 left = d.tonnes - pit_tonnes_;
        if (left > 0) {
            char buf[160];
            std::snprintf(buf, sizeof buf, "Done in about %.1f years more, at the stand-in pace of 10 billion t a year",
                          static_cast<double>(left) / static_cast<double>(gen::kStandInTonnesPerYear));
            line(buf, pal::kDim);
            line("(construction proper comes with the proposals, step 7; J jumps)", pal::kDim);
        } else {
            line("Finished.", pal::kDim);
        }
    }
    line("");
    line("The spoil: the first lesson", pal::kTeal);
    for (usize u = 0; u < pit_spoil_.tonnes.size(); ++u) {
        if (pit_spoil_.tonnes[u] <= 0) continue;
        line("  " + std::string(gen::spoil_use_name(static_cast<gen::SpoilUse>(u))) + "  " + tonnes_text(pit_spoil_.tonnes[u]));
    }
    if (pit_spoil_.loose_m3 > 0) {
        const view::HeapSize heap = view::heap_for(static_cast<double>(pit_spoil_.loose_m3));
        char buf[200];
        std::snprintf(buf, sizeof buf, "Broken, it swells to %s: one heap %.1f km across, %.0f m high,", km3_text(pit_spoil_.loose_m3).c_str(),
                      heap.base_km * 2, heap.height_km * 1000);
        line(buf);
        line("until the city takes it: concrete, roads, fill. The rest must be placed.", pal::kDim);
    } else {
        line("Nothing dug yet.", pal::kDim);
    }

    float pw = g * 30;
    for (const auto& [text, c] : lines) pw = std::max(pw, DrawList::text_width(text, ts) + g * 2);
    pw = std::min(pw, w * 0.46f);
    const float lh = g * 1.1f;
    const float ph = g * 2.4f + lh * static_cast<float>(lines.size()) + g * 2.6f;
    const Rect panel{g, g * 4.4f, pw, ph};
    out.fill(panel, faded(pal::kPanel, 0.92f));
    out.outline(panel, pal::kAmber);
    out.text(panel.x + g, panel.y + g * 0.8f, "The First Centre", pal::kAmber, s);
    float y = panel.y + g * 2.4f;
    for (const auto& [text, c] : lines) {
        if (!text.empty()) out.text(panel.x + g, y, text, c, ts);
        y += lh;
    }
    // the switch: as dug, or the plan
    const std::string toggle = pit_plan_ ? "Show: as dug   (N)" : "Show: the plan, as designed   (N)";
    const float tw = DrawList::text_width(toggle, ts);
    const Rect tr{panel.x + g * 0.7f, y + g * 0.2f, tw + g * 0.6f, g * 1.3f};
    const bool over = tr.contains(in.mouse_x, in.mouse_y);
    out.fill(tr, over ? pal::kPanelHi : faded(pal::kPanel, 0.9f));
    out.outline(tr, over ? pal::kAmber : pal::kLine);
    out.text(tr.x + g * 0.3f, tr.y + g * 0.25f, toggle, over ? pal::kAmber : pal::kText, ts);
    if (over && in.left_click) pit_plan_ = !pit_plan_;
    out.text_right(panel.x + panel.w - g, tr.y + g * 0.3f, "G closes", pal::kDim, s * 0.7f);
    return panel.x + panel.w;
}

void Interface::draw_centre_label(const view::Frame& f, DrawList& out) const {
    if (!scene_.pit) return;
    const view::PitShape& p = *scene_.pit;
    if (!f.faces(p.centre)) return;
    const double dist_km = view::length(f.eye - p.centre) * view::kEarthRadiusKm;
    if (dist_km < 150) return; // close enough to see the pit itself
    const auto at = f.project(view::pit_point(p, p.rim_km, view::kPi / 4, 0));
    if (!at) return;
    const float s = text_scale();
    out.text(static_cast<float>(at->x) + 6, static_cast<float>(at->y) - DrawList::kGlyph * s * 0.7f - 4, "First Centre (G)",
             pal::kAmber, s * 0.7f);
}

} // namespace ucbid::ui
