// ui: the master plan (DESIGN.md §9.6, §15.1; roadmap step 11), on M: the OLAP grid over the globe, its
// nine rings and 26 stations, the ring lines built and under way along them, and a panel to put the next
// sections to the committees, each with the AI's figures for its route (gen::track_for, over the Earth
// anchor).
#include "ui/panel.hpp"
#include "ui/screens.hpp"

#include "civic/sites.hpp"
#include "core/text.hpp"
#include "olap/grid.hpp"
#include "olap/orbit.hpp"
#include "sim/horizon.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace ucbid::ui {

namespace pal = palette;

std::string date_text(GameSeconds t);

namespace {

view::V3 to_view(Q3 q, double lift = 1.0) {
    constexpr double kOne = static_cast<double>(kQ60);
    return {static_cast<double>(q.x) / kOne * lift, static_cast<double>(q.y) / kOne * lift,
            static_cast<double>(q.z) / kOne * lift};
}

// Every arc as points on the globe, half a degree apart, a little above the ground.
const std::vector<std::vector<view::V3>>& arc_lines() {
    static const std::vector<std::vector<view::V3>> lines = [] {
        std::vector<std::vector<view::V3>> out;
        const olap::Layout& layout = civic::grid_layout();
        for (const olap::Arc& a : olap::arcs()) {
            std::vector<view::V3> pts;
            const i64 n = std::max<i64>(2, a.angle_nd / (kNanodegreesPerDegree / 2));
            for (i64 i = 0; i <= n; ++i) pts.push_back(to_view(layout.along(a, a.angle_nd * i / n), 1.0015));
            out.push_back(std::move(pts));
        }
        return out;
    }();
    return lines;
}

std::string km_text(i64 m) { return group_thousands((m + 500) / 1000) + " km"; }

std::string years_of(GameSeconds t) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%.1f years", static_cast<double>(t) / static_cast<double>(kYear));
    return buf;
}

} // namespace

// A line's route in a line: "6,086 km, under land all the way; 76 stations; 5.4 years"
std::string line_summary(const civic::LineFacts& f) {
    std::string s = km_text(f.length_m);
    if (f.sea_m == 0) s += ", under land all the way";
    else if (f.land_m == 0) s += ", all of it under the sea";
    else s += ", " + km_text(f.sea_m) + " under the sea (" + km_text(f.longest_sea_m) + " at most at a stretch)";
    s += "; " + group_thousands(f.stops) + " station" + (f.stops == 1 ? "" : "s");
    s += "; " + years_of(civic::line_work(f).build_time);
    return s;
}

const gen::Track* Interface::track(u8 arc, u8 from) {
    if (!earth_) return nullptr;
    const u16 key = static_cast<u16>(arc * 32 + from);
    auto it = tracks_.find(key);
    if (it == tracks_.end()) it = tracks_.emplace(key, gen::track_for(arc, from, *earth_, civic::grid_layout())).first;
    return &it->second;
}

u32 Interface::propose_line(u8 arc, u8 from) {
    if (!session_) return 0;
    const gen::Track* t = track(arc, from);
    if (!t) return 0;
    const u32 id = session_->propose_line(t->facts);
    if (!id) {
        status("The committees cannot take that line now.");
        return 0;
    }
    const civic::Proposal* p = session_->world().proposal(id);
    status("Proposal " + std::to_string(id) + ", the ring line to " + civic::station_name(session_->world().site_table(), t->facts.to) +
           ", put to the committees: the teams report by " + date_text(p->assessed) + ".");
    card_open_ = true;
    card_id_ = id;
    return id;
}

void Interface::draw_rings(const view::Frame& f, DrawList& out) const {
    if (!plan_open_ || !session_) return;
    const float s = text_scale();
    const auto state = session_->world().line_state();
    const auto& lines = arc_lines();
    std::vector<Vtx> tris;
    for (usize a = 0; a < lines.size(); ++a) {
        const Colour c = state[a] == 2 ? pal::kTeal : state[a] == 1 ? pal::kAmber : faded(pal::kDim, 0.55f);
        const float half = (state[a] == 0 ? 1.0f : 2.0f) * std::max(1.0f, s * 0.5f);
        const std::vector<view::V3>& pts = lines[a];
        for (usize i = 1; i < pts.size(); ++i) {
            if (!f.faces(view::normalise(pts[i - 1])) || !f.faces(view::normalise(pts[i]))) continue;
            const auto p = f.project(pts[i - 1]), q = f.project(pts[i]);
            if (!p || !q) continue;
            const double dx = q->x - p->x, dy = q->y - p->y, len = std::sqrt(dx * dx + dy * dy);
            if (len <= 0 || len > 4000) continue;
            const float nx = static_cast<float>(-dy / len) * half, ny = static_cast<float>(dx / len) * half;
            const float px = static_cast<float>(p->x), py = static_cast<float>(p->y), qx = static_cast<float>(q->x),
                        qy = static_cast<float>(q->y);
            tris.insert(tris.end(), {{px + nx, py + ny, c}, {qx + nx, qy + ny, c}, {qx - nx, qy - ny, c},
                                     {px + nx, py + ny, c}, {qx - nx, qy - ny, c}, {px - nx, py - ny, c}});
        }
    }
    out.triangles(std::move(tris));
    // the stations: the land ones by name, the sea ones waiting
    const olap::Layout& layout = civic::grid_layout();
    const u8 home = session_->world().home_station();
    for (usize st = 0; st < olap::stations().size(); ++st) {
        const view::V3 at = to_view(layout.station_dir(st), 1.0015);
        if (!f.faces(view::normalise(at))) continue;
        const auto p = f.project(at);
        if (!p) continue;
        const civic::SiteTable& table = session_->world().site_table();
        const u8 site = civic::station_site(table, static_cast<u8>(st));
        const bool land = site < table.sites.size();
        const bool reached = session_->world().station_reached(static_cast<u8>(st));
        const float r = (land ? 4.0f : 3.0f) * std::max(1.0f, s * 0.5f);
        const Rect box{static_cast<float>(p->x) - r, static_cast<float>(p->y) - r, r * 2, r * 2};
        out.fill(box, reached ? pal::kTeal : land ? pal::kAmber : pal::kDim);
        out.outline(box, pal::kNight);
        if (land && st != home)
            out.text(box.x + box.w + 4, box.y - 2, table.sites[site].place,
                     reached ? pal::kTeal : pal::kAmber, s * 0.6f);
    }
}

float Interface::draw_master_plan(const UiInput& in, float x, float w, float h, DrawList& out) {
    if (!plan_open_ || !session_) return 0;
    const float s = text_scale();
    const float g = DrawList::kGlyph * s;
    const sim::World& world = session_->world();
    const auto state = world.line_state();
    const auto progress = world.ring_progress();

    Panel p;
    p.wrap_at(64);
    p.title("The master plan: the OLAP grid", "M closes");
    p.para("Nine rings, the planes of a cube, crossing at 26 stations: 13 on land, to be built from the start, "
           "and 13 at sea, waiting for the oceans to freeze. The maglev runs along the rings, a station at a time.",
           pal::kDim);
    i32 built = 0, open = 0;
    for (u8 v : state) built += v == 2, open += v == 1;
    p.heading("The ring lines", group_thousands(built) + " of 72 arcs in service", built > 0 ? pal::kTeal : pal::kDim);
    for (usize r = 0; r < progress.size(); ++r)
        p.bar(progress[r] / 8.0, "Ring " + std::to_string(r + 1) + ": " + std::to_string(progress[r]) + " of 8");
    if (world.site().round_at >= 0)
        p.para("The first line round the planet: complete since " + date_text(world.site().round_at), pal::kTeal);
    if (world.site().line_spoil_t > 0)
        p.para("Their spoil, placed along them: " + group_thousands(world.site().line_spoil_t / 1'000'000) + " Mt", pal::kDim);

    // under way
    if (open > 0) {
        p.gap();
        p.heading("Under way", std::to_string(open));
        for (const civic::Proposal& pr : world.proposals()) {
            if (pr.kind != civic::Work::RingLine || !civic::stage_open(pr.stage)) continue;
            const std::string when = pr.stage == civic::Stage::Construction ? "done by " + date_text(pr.next_time())
                                                                             : std::string(civic::stage_name(pr.stage));
            p.para("Proposal " + std::to_string(pr.id) + ": to " + civic::station_name(session_->world().site_table(), pr.line.to) + ", " + when, pal::kAmber);
        }
    }

    // what can be put next, from every station the network reaches
    p.gap();
    if (!world.can_propose(civic::Work::RingLine)) {
        p.para("The network begins at the First Centre's first tunnel: the ring lines can be put once it is in service.", pal::kDim);
    } else if (!earth_) {
        p.para("Without the Earth anchor the AI cannot work out a line's route.", pal::kAlarm);
    } else {
        int shown = 0;
        for (u8 st = 0; st < olap::stations().size(); ++st) {
            if (!world.station_reached(st)) continue;
            std::vector<usize> next;
            for (usize a = 0; a < olap::arcs().size(); ++a)
                if ((olap::arcs()[a].from == st || olap::arcs()[a].to == st) && world.can_propose_line(static_cast<u8>(a), st))
                    next.push_back(a);
            if (next.empty()) continue;
            p.heading("From " + civic::station_name(session_->world().site_table(), st), std::to_string(next.size()) + " ways on");
            for (usize a : next) {
                const gen::Track* t = track(static_cast<u8>(a), st);
                if (!t) continue;
                p.para("To " + civic::station_name(session_->world().site_table(), t->facts.to) + ", ring " + std::to_string(olap::arcs()[a].ring + 1) + ": " +
                           line_summary(t->facts),
                       pal::kText);
                const u8 arc = static_cast<u8>(a);
                p.buttons({{"Propose this line", true, [this, arc, st] { propose_line(arc, st); }}});
            }
            ++shown;
        }
        if (shown == 0) p.para("Every way on from the stations reached is built or under way.", pal::kDim);
    }

    // the orbit ledger, as the Research committee reckons it before the far end-game is begun (§15.5, §15.6)
    {
        p.gap();
        p.heading("The orbit ledger", "reckoned, not begun");
        auto au = [](i64 micro) {
            std::string f = std::to_string(micro % 1'000'000 / 1000);
            while (f.size() < 3) f.insert(f.begin(), '0');
            return std::to_string(micro / 1'000'000) + "." + f + " AU";
        };
        auto joules = [](i64 zj) { // ZJ as "5.9e31 J"
            int e = 21;
            i64 m = zj;
            while (m >= 100) m /= 10, ++e;
            return std::to_string(m / 10) + "." + std::to_string(m % 10) + "e" + std::to_string(e + 1) + " J";
        };
        if (world.generated_planet())
            p.para("(The ledger below is worked for an Earth round the Sun; " + world.planet_name() +
                       "'s own orbit is a later step. The sunlight to keep is its own star's.)",
                   pal::kDim, 1);
        const GameSeconds horizon = world.horizon();
        const i64 years = horizon / kYear;
        const olap::Asteroid a;
        const olap::WidenedPlan wp = olap::widened_plan(years, world.sun_ppm_at(horizon), a);
        p.para("To keep today's sunlight to the horizon (" + group_thousands(years / 1'000'000) +
                   " million years), the Earth must move out to " + au(wp.target_micro_au) + ": " + joules(wp.energy_zj) +
                   " added to its orbit.",
               pal::kText, 1);
        p.para("The perihelion tug cannot do it: moving the whole Earth across its radius every orbit would take " +
                   group_thousands(olap::tug_years(wp.energy_zj, 1000) / 1'000'000) + " million years.",
               pal::kDim, 1);
        p.para("Steered gravity assists can: a 10^19 kg asteroid passing at " + group_thousands(a.pass_km) + " km gives the Earth " +
                   std::to_string(wp.pass.kick_ums / 10'000) + "." + std::to_string(wp.pass.kick_ums / 1000 % 10) + " cm/s a pass, so " + group_thousands(wp.passes) +
                   " passes, one every " + group_thousands(wp.years_between) + " years; Jupiter moves " +
                   au(wp.jupiter_inward_micro_au) + " inwards to pay for it.",
               pal::kText, 1);
        p.para("Every pass is of extinction class: inside the Roche limit (" + group_thousands(wp.pass.roche_solid_km) + " to " +
                   group_thousands(wp.pass.roche_rubble_km) + " km), with tides " + std::to_string(wp.pass.tide_milli / 1000) +
                   " times the Moon's.",
               wp.pass.inside_roche ? pal::kAmber : pal::kDim, 1);
        const olap::DeparturePlan dp = olap::departure_plan(a, 6'000'000, 10, wp.years_between);
        p.para("Departure: " + std::to_string(dp.to_jupiter_mms / 1'000'000) + "." + std::to_string(dp.to_jupiter_mms / 100'000 % 10) +
                   " km/s to stretch the orbit to Jupiter's, " + group_thousands(dp.passes) + " passes with this asteroid (" +
                   group_thousands(dp.years / 1'000'000) + " million years): a fleet or far bigger bodies are needed. At the "
                   "Jupiter pass the Earth holds only " + group_thousands(dp.hill_km) + " km round it: " +
                   (dp.moon_kept ? "the Moon is kept." : "the Moon is lost."),
               pal::kDim, 1);
        p.para("The flywheels steer: mass streams in the rings at 7.9 km/s need " +
                   group_thousands(olap::stream_mass_pt(1000, 7'900'000)) + " petatonnes to change the day by a thousandth.",
               pal::kDim, 1);
    }

    p.place(&panel_states_["plan"], panel_room(w, h));
    const Rect r = p.draw(in, out, x, g * 4.4f, g * 30, w * 0.4f, s, pal::kTeal);
    panels_.push_back(r);
    return r.x + r.w;
}

} // namespace ucbid::ui
