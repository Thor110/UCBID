// ui: the First Centre (DESIGN.md §6; roadmap steps 6 and 7): the pit drawn on the globe as dug so far
// (or the draft, as designed), its panel (the site, the rock, what is dug, the draft and its figures,
// the spoil: the first lesson), and its place in the cut-away. Since step 7 nothing is dug until the
// committees approve it: the panel drafts the pit, freely, and puts it to them; the proposal card
// (proposal_ui.cpp) follows it from there.
#include "ui/panel.hpp"
#include "ui/screens.hpp"

#include "core/text.hpp"
#include "core/time.hpp"
#include "gen/architecture.hpp"
#include "view/pit.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace ucbid::ui {

namespace pal = palette;

std::string tonnes_text(i64 t) {
    char buf[48];
    if (t >= 1'000'000'000) std::snprintf(buf, sizeof buf, "%.1f billion t", static_cast<double>(t) / 1e9);
    else if (t >= 1'000'000) std::snprintf(buf, sizeof buf, "%.0f million t", static_cast<double>(t) / 1e6);
    else std::snprintf(buf, sizeof buf, "%s t", group_thousands(t).c_str());
    return buf;
}

std::string years_text(i64 tonnes, i64 pace) {
    if (pace <= 0) return "never";
    const double y = static_cast<double>(tonnes) / static_cast<double>(pace);
    char buf[48];
    std::snprintf(buf, sizeof buf, y < 2 ? "about %.1f year%s" : "about %.0f years%s", y, y < 2 && std::fabs(y - 1) > 0.05 ? "s" : "");
    return buf;
}

std::string pace_text(i64 pace) {
    char buf[48];
    std::snprintf(buf, sizeof buf, "%g billion t a year", static_cast<double>(pace) / 1e9);
    return buf;
}

std::string date_text(GameSeconds t) {
    const std::string s = format_game_time(t);
    return s.rfind("year ", 0) == 0 ? s : s.substr(0, 10); // a date, or past 10,000 years in, the year alone
}

namespace {

std::string km3_text(i64 m3) {
    char buf[32];
    if (m3 >= 100'000'000) std::snprintf(buf, sizeof buf, "%.1f km3", static_cast<double>(m3) / 1e9);
    else std::snprintf(buf, sizeof buf, "%s m3", group_thousands(m3).c_str());
    return buf;
}

std::string metres_dm(i64 dm) { return group_thousands((dm + 5) / 10) + " m"; }

} // namespace

const civic::PitFacts& Interface::draft_facts() {
    if (centre_ && (!facts_for_ || *facts_for_ != draft_)) {
        draft_facts_ = gen::pit_facts(centre_->column, draft_);
        facts_for_ = draft_;
    }
    return draft_facts_;
}

civic::PitDraft Interface::shown_pit() const {
    if (pit_plan_ || !session_) return draft_;
    // the deepest work approved so far, begun or not: the pit being dug
    const civic::PitDraft* best = nullptr;
    for (const civic::Proposal& p : session_->world().proposals()) {
        const bool approved = p.stage == civic::Stage::Scheduled || p.stage == civic::Stage::Construction ||
                              p.stage == civic::Stage::InService ||
                              (p.stage == civic::Stage::Withdrawn && !p.verdicts.empty() && p.outcome <= civic::Recommendation::Amend);
        if (approved && (!best || p.work.depth_m >= best->depth_m)) best = &p.work;
    }
    return best ? *best : draft_;
}

void Interface::update_pit() {
    scene_.pit.reset();
    const u8 site = session_ ? session_->world().site_index() : civic::kDefaultSite;
    if ((!centre_tried_ || centre_site_ != site) && geology_ && grid_ && session_ &&
        site < session_->world().site_table().sites.size()) {
        // where this game's site is (step 9): its column, its pit
        centre_ = gen::first_centre(*geology_, *grid_, {}, session_->world().site_table().sites[site].cell);
        centre_tried_ = true;
        centre_site_ = site;
        facts_for_.reset();
        design_for_.reset();
        pit_shape_.reset();
        pit_tonnes_ = -1;
    }
    if (!centre_ || !session_) return;
    const gen::FirstCentre& fc = *centre_;
    const civic::PitDraft shown = shown_pit();
    if (!design_for_ || *design_for_ != shown) {
        pit_design_ = gen::design_pit(fc.column, gen::settings_of(shown));
        design_for_ = shown;
        pit_shape_.reset();
        pit_tonnes_ = -1;
    }
    const gen::PitDesign& design = pit_design_;
    const i64 tonnes = pit_plan_ ? design.tonnes : session_->world().pit_tonnes();
    if (tonnes != pit_tonnes_ || !pit_shape_) {
        pit_tonnes_ = tonnes;
        pit_dug_dm_ = gen::depth_for_tonnes(design, fc.column, tonnes);
        pit_spoil_ = gen::pit_spoil(design, fc.column, pit_dug_dm_);
    }
    const i32 housed = pit_plan_ ? 0 : session_->world().works_count(civic::Work::Terraces); // terrace levels in service
    const u64 key = (static_cast<u64>(pit_dug_dm_) << 16 | static_cast<u64>(housed) << 8 | static_cast<u64>(layer_) << 1 |
                     (pit_plan_ ? 1 : 0)) + 1;
    if (!pit_shape_ || pit_shape_->key != key) {
        auto shape = std::make_shared<view::PitShape>();
        const planet::LatLng ll = grid_->centre_latlng(fc.cell);
        shape->centre = view::unit_from(ll.lat, ll.lng);
        shape->east = view::normalise(view::cross(view::V3{0, 0, 1}, shape->centre));
        shape->north = view::cross(shape->centre, shape->east);
        shape->rim_km = design.settings.radius_m / 1000.0;
        auto colour = [&](gen::Rock rock, gen::Provenance p, i32 depth_dm) {
            switch (layer_) {
            case view::Layer::Geology: return view::rock_colour(rock);
            case view::Layer::Heat: return view::temperature_colour(fc.column.temperature_mc(depth_dm / 10) / 1000.0);
            case view::Layer::Provenance: return view::provenance_colour(p);
            default: return view::natural_rock_colour(rock);
            }
        };
        i32 last = 0;
        const auto profile = gen::pit_profile(design, pit_dug_dm_);
        for (const gen::ProfilePoint& p : profile) {
            shape->rings.push_back({p.radius_dm / 10000.0, p.depth_dm / 10000.0, colour(p.rock, p.provenance, (last + p.depth_dm) / 2)});
            last = p.depth_dm;
        }
        // the housing on the terrace levels in service: on each berm of a level's 100 m of wall, a row of
        // terrace blocks, their massing grown by the terrace grammar for the berm's width and the bench
        // above it (step 12)
        for (usize i = 2; i < profile.size(); ++i) {
            const gen::ProfilePoint &face_top = profile[i - 2], &toe = profile[i - 1], &crest = profile[i];
            if (crest.depth_dm != toe.depth_dm || crest.radius_dm >= toe.radius_dm) continue; // not a berm
            const i32 level = (toe.depth_dm - 1) / (civic::kTerraceEveryM * 10);
            if (level >= housed) continue;
            gen::Brief brief = gen::default_brief(gen::BuildingKind::Terrace);
            brief.depth_cm = std::min(brief.depth_cm, (toe.radius_dm - crest.radius_dm) * 10 - 200);
            brief.height_cm = std::min(brief.height_cm, (toe.depth_dm - face_top.depth_dm) * 10);
            brief.rock_mpa = gen::rock_info(toe.rock).strength;
            if (brief.depth_cm < 900 || brief.height_cm < gen::kPlinthCm + gen::kStoreyCm + gen::kRoofCm) continue;
            const gen::Building mass =
                gen::design_building(brief, session_->world().seed().child("terraces").child(static_cast<u64>(i)), 0);
            shape->terraces.push_back({toe.radius_dm / 10000.0, toe.depth_dm / 10000.0, mass.bounds.d / 100'000.0,
                                       mass.bounds.h / 100'000.0});
        }
        // the heap: all the spoil so far (none of it is used until there is building to use it), coloured
        // as the rock most of it came from
        const view::HeapSize heap = view::heap_for(static_cast<double>(pit_spoil_.loose_m3));
        if (heap.height_km > 0) {
            const gen::Layer* most_dug = nullptr;
            i64 most = -1;
            for (const gen::Layer& l : fc.column.layers) {
                const i32 a = l.top * 10, b = std::min(l.bottom * 10, pit_dug_dm_);
                if (a >= pit_dug_dm_) break;
                const i64 v = gen::volume_between_m3(design, a, b);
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

u32 Interface::propose_draft() {
    if (!session_ || !centre_) return 0;
    if (const civic::Proposal* open = session_->world().open_proposal()) {
        status("Proposal " + std::to_string(open->id) + " is still " + civic::stage_name(open->stage) + ".");
        return 0;
    }
    const u32 id = session_->propose(draft_, draft_facts());
    if (!id) {
        status("The committees cannot take this draft.");
        return 0;
    }
    const civic::Proposal* p = session_->world().proposal(id);
    status("Proposal " + std::to_string(id) + " put to the committees: the teams report by " + date_text(p->assessed) + ".");
    card_open_ = true;
    card_id_ = id;
    return id;
}

u32 Interface::propose_work(civic::Work kind) {
    if (!session_) return 0;
    const u32 id = session_->propose_work(kind);
    if (!id) {
        status("The committees cannot take " + std::string(civic::work_info(kind).name) + " now.");
        return 0;
    }
    const civic::Proposal* p = session_->world().proposal(id);
    status("Proposal " + std::to_string(id) + ", " + std::string(civic::work_info(kind).name) +
           ", put to the committees: the teams report by " + date_text(p->assessed) + ".");
    card_open_ = true;
    card_id_ = id;
    return id;
}

std::vector<std::string> Interface::pit_lines_at(planet::CellId cell) const {
    std::vector<std::string> lines;
    if (!centre_ || !grid_ || cell == planet::kNoCell || pit_design_.benches.empty()) return lines;
    const view::V3 a = [&] {
        const planet::LatLng ll = grid_->centre_latlng(cell);
        return view::unit_from(ll.lat, ll.lng);
    }();
    const view::V3 b = [&] {
        const planet::LatLng ll = grid_->centre_latlng(centre_->cell);
        return view::unit_from(ll.lat, ll.lng);
    }();
    const double km = std::acos(std::clamp(view::dot(a, b), -1.0, 1.0)) * view::kEarthRadiusKm;
    if (km * 1000 > pit_design_.settings.radius_m) return lines;
    const i32 here = gen::dug_depth_at_dm(pit_design_, pit_dug_dm_, static_cast<i64>(km * 10000));
    const i32 plan = gen::dug_depth_at_dm(pit_design_, pit_design_.depth_dm, static_cast<i64>(km * 10000));
    lines.push_back("In the First Centre's pit: dug " + metres_dm(here) + " here, of " + metres_dm(plan) + " planned");
    return lines;
}

float Interface::draw_first_centre(const UiInput& in, float w, float h, DrawList& out) {
    (void)h;
    if (!centre_open_ || !centre_ || !session_) return 0;
    const gen::FirstCentre& fc = *centre_;
    const sim::World& world = session_->world();
    const civic::Proposal* open = world.open_proposal();
    Panel p;
    p.wrap_at(76);
    p.title("The First Centre", "G closes");

    // the site
    const civic::SiteInfo& where = world.site_info();
    std::string place(where.place);
    if (earth_) {
        const planet::Earth& e = earth_->data();
        const u32 i = fc.anchor_index;
        if (e.country[i]) place = ascii_fold(e.region[i] ? e.regions[e.region[i]].name + ", " + e.countries[e.country[i]].name
                                                         : e.countries[e.country[i]].name);
    }
    p.text(place + ": an OLAP land station" + (where.difficulty.empty() ? std::string() : " (" + std::string(where.difficulty) + ")"),
           pal::kDim);
    const gen::Layer* rock = nullptr;
    const gen::Layer* soil = nullptr;
    for (const gen::Layer& l : fc.column.layers) {
        if (l.rock == gen::Rock::Soil && !soil) soil = &l;
        else if (l.rock != gen::Rock::Ice && !rock) rock = &l;
    }
    if (rock)
        p.text("Rock " + std::string(gen::rock_info(rock->rock).name) + " (" + gen::provenance_name(rock->provenance) + ")" +
               (soil ? ", under " + group_thousands(soil->bottom) + " m of soil" : std::string()) + "; buildable to " +
               group_thousands(fc.column.buildable_m) + " m");

    // what is dug
    p.gap();
    const i64 dug = world.pit_tonnes();
    p.heading("The pit", open ? "proposal " + std::to_string(open->id) + ", " + civic::stage_name(open->stage) : std::string(),
              open ? pal::kAmber : pal::kDim);
    if (dug <= 0) {
        p.text(open && open->stage == civic::Stage::Scheduled
                   ? (open->starts < 0 ? "Nothing dug yet: the first blast waits for " + std::string(civic::work_info(open->waits_for).name) + "."
                                       : "Nothing dug yet: the first blast is on " + date_text(open->starts) + ".")
                   : "Nothing dug: nothing is built until the committees approve it.",
               pal::kDim);
    } else {
        const i32 depth = gen::depth_for_tonnes(pit_design_, fc.column, dug);
        p.text("Dug " + metres_dm(depth) + " deep: " + tonnes_text(dug) + ", " +
               km3_text(gen::volume_between_m3(pit_design_, 0, depth)));
    }
    if (open && open->stage == civic::Stage::Construction && open->target_tonnes > 0) {
        const i64 left = std::max<i64>(0, open->target_tonnes - dug);
        p.bar(static_cast<double>(dug) / static_cast<double>(open->target_tonnes),
              "to " + group_thousands(open->work.depth_m) + " m: " + years_text(left, open->pace_now) + " more");
        if (open->pace_now < open->work.pace_tpy)
            p.text(open->pace_now > 0 ? "Held to " + pace_text(open->pace_now) + " by the power (B)" : "Stopped: no power to dig (B)",
                   pal::kAlarm);
    }

    // the draft, or the proposal's card
    p.gap();
    if (!open) {
        p.heading("A draft", "free to change: nothing happens until it is proposed");
        static const i32 kDepths[] = {200, 300, 500, 800, 1000, 1500};
        static const i32 kSlopes[] = {40, 45, 50};
        static const i64 kPaces[] = {2, 3, 5, 10, 20};
        auto index_of = [](const auto& list, auto v) {
            for (usize i = 0; i < std::size(list); ++i)
                if (list[i] == v) return static_cast<int>(i);
            return -1;
        };
        p.choices("Depth", {"200 m", "300 m", "500 m", "800 m", "1,000 m", "1,500 m"}, index_of(kDepths, draft_.depth_m),
                  [this](int i) { draft_.depth_m = kDepths[i]; });
        p.choices("Wall", {"40\xC2\xB0", "45\xC2\xB0", "50\xC2\xB0"}, index_of(kSlopes, draft_.overall_deg),
                  [this](int i) { draft_.overall_deg = kSlopes[i]; });
        p.choices("Pace", {"2", "3", "5", "10", "20 billion t a year"}, index_of(kPaces, draft_.pace_tpy / 1'000'000'000),
                  [this](int i) { draft_.pace_tpy = kPaces[i] * 1'000'000'000; });
        const civic::PitFacts& f = draft_facts();
        p.text(tonnes_text(f.tonnes) + ", " + km3_text(f.volume_m3) + ": " + years_text(f.tonnes, draft_.pace_tpy) + " at this pace");
        const i64 pct = f.tonnes > 0 ? f.placed_t * 100 / f.tonnes : 0;
        p.text("Spoil: " + tonnes_text(f.useful_t) + " with a use, " + tonnes_text(f.placed_t) + " to place (" +
               std::to_string(pct) + "%)");
        p.text("The walls' weakest rock: " + std::to_string(f.strength_mpa) + " MPa (" +
               gen::provenance_name(static_cast<gen::Provenance>(f.knowledge)) + ")", pal::kDim);
        const i32 floor = world.pit_floor_m();
        if (floor > 0) {
            const i64 more = std::max<i64>(0, f.tonnes - world.pit_tonnes());
            p.text(draft_.depth_m > floor ? "A deepening from " + group_thousands(floor) + " m: " + tonnes_text(more) + " more, " +
                                                years_text(more, draft_.pace_tpy)
                                          : "The pit is already " + group_thousands(floor) + " m deep: draft it deeper.",
                   draft_.depth_m > floor ? pal::kText : pal::kAlarm);
        }
        p.buttons({{"Put it to the committees", draft_.depth_m > floor, [this] { propose_draft(); }, true}});
    } else {
        p.text("Proposal " + std::to_string(open->id) + ": " + group_thousands(open->work.depth_m) + " m, " +
               std::to_string(open->work.overall_deg) + "\xC2\xB0, " + pace_text(open->work.pace_tpy));
        p.buttons({{card_open_ ? "Its card is open (P)" : "Open its card (P)", true, [this] { card_open_ = !card_open_; }, false}});
    }

    // the other works (steps 8 and 9)
    p.gap();
    p.heading("The works", "what keeps the dig going, and the people (B, T)");
    {
        using civic::Work;
        struct Kind { Work work; const char* one; const char* many; const char* button; };
        static constexpr Kind kList[] = {
            {Work::Survey, "survey", "surveys", "A survey"},
            {Work::Placing, "placing", "placings", "A placing"},
            {Work::GridTie, "grid tie", "grid ties", "A grid tie"},
            {Work::SeaLoop, "sea loop", "sea loops", "A sea loop"},
            {Work::Geothermal, "geothermal plant", "geothermal plants", "Geothermal"},
            {Work::Terraces, "terrace level", "terrace levels", "Terraces"},
            {Work::Waterworks, "waterworks", "waterworks", "Waterworks"},
            {Work::AirPlant, "air plant", "air plants", "An air plant"},
            {Work::Recycling, "recycling centre", "recycling centres", "Recycling"},
            {Work::CompostPrinter, "compost printer", "compost printers", "A compost printer"},
            {Work::Roof, "roof stage", "roof stages", "A roof stage"},
            {Work::Tunnel, "tunnel", "tunnels", "The first tunnel"},
            {Work::Fission, "fission plant", "fission plants", "Fission"},
            {Work::Fusion, "fusion plant", "fusion plants", "Fusion"},
            {Work::Mine, "mine", "mines", "A mine"},
            {Work::TrainingCentre, "training centre", "training centres", "Training"},
        };
        std::string line;
        for (const Kind& k : kList)
            if (const i32 n = world.works_count(k.work); n > 0)
                line += (line.empty() ? "" : ", ") + std::to_string(n) + " " + (n == 1 ? k.one : k.many);
        p.para("In service: " + (line.empty() ? std::string("none yet") : line), pal::kDim);
        for (const Kind& k : kList)
            if (const civic::Proposal* o = world.open_proposal(k.work))
                p.text("Proposal " + std::to_string(o->id) + ", " + std::string(civic::work_info(k.work).name) + ": " +
                           civic::stage_name(o->stage),
                       pal::kAmber, 1);
        // in rows: the ground, the power and heat; the people's; the later questions
        static constexpr usize kRows[] = {5, 5, 6};
        usize at = 0;
        for (usize n : kRows) {
            std::vector<Panel::Button> row;
            for (usize i = 0; i < n; ++i, ++at) {
                const Work k = kList[at].work;
                row.push_back({kList[at].button, world.can_propose(k), [this, k] { propose_work(k); }, false});
            }
            p.buttons(std::move(row));
        }
        // emergency powers (the night's N13): act first, explain after
        if (world.emergency_open()) {
            p.para("An extinction-class threat is known: the AI may begin a work at once, without the committees, and "
                   "answer for it at the next General Meeting.",
                   pal::kAlarm);
            std::vector<Panel::Button> row;
            for (const Work k : {Work::Roof, Work::AirPlant, Work::Waterworks, Work::Geothermal, Work::Terraces})
                row.push_back({std::string("Act first: ") + std::string(civic::work_info(k).tag), world.can_propose(k), [this, k] {
                                   if (const u32 id = session_->propose_emergency(k))
                                       status("Emergency powers: proposal " + std::to_string(id) + " begins in a week. The meeting will judge it.");
                               }, false});
            p.buttons(std::move(row));
        }
        const i32 levels = world.terrace_levels();
        p.para(levels > 0 ? "Dug for " + std::to_string(levels) + " terrace level" + (levels == 1 ? "" : "s") + ", " +
                                std::to_string(world.works_count(Work::Terraces)) + " fitted out"
                          : "Terraces once the pit is 100 m deep, the first tunnel once it is dug to its floor",
               pal::kDim);
    }

    // the spoil
    p.gap();
    p.heading(pit_plan_ ? "The spoil, as drafted" : "The spoil so far: the first lesson");
    bool any = false;
    for (usize u = 0; u < pit_spoil_.tonnes.size(); ++u) {
        if (pit_spoil_.tonnes[u] < 1'000'000) continue; // (a few tonnes of rounding are not worth a line)
        any = true;
        p.text(std::string(gen::spoil_use_name(static_cast<gen::SpoilUse>(u))) + "  " + tonnes_text(pit_spoil_.tonnes[u]), pal::kText, 1);
    }
    if (any && pit_spoil_.loose_m3 > 0) {
        const view::HeapSize heap = view::heap_for(static_cast<double>(pit_spoil_.loose_m3));
        char buf[200];
        std::snprintf(buf, sizeof buf, "Broken, it swells to %s: one heap %.1f km across, %.0f m high,", km3_text(pit_spoil_.loose_m3).c_str(),
                      heap.base_km * 2, heap.height_km * 1000);
        p.text(buf);
        p.text("until the city takes it: concrete, roads, fill. The rest must be placed.", pal::kDim);
    } else {
        p.text("None yet.", pal::kDim);
    }
    p.buttons({{pit_plan_ ? "Show: as dug (N)" : "Show: the draft, as designed (N)", true, [this] { pit_plan_ = !pit_plan_; }, false}});

    p.place(&panel_states_["centre"], panel_room(w, h));
    const Rect r = p.draw(in, out, DrawList::kGlyph * text_scale(), DrawList::kGlyph * text_scale() * 4.4f,
                          DrawList::kGlyph * text_scale() * 30, w * 0.46f, text_scale(), pal::kAmber);
    panels_.push_back(r);
    return r.x + r.w;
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
