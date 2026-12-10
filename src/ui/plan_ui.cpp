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

namespace {
std::string au_text(i64 micro) { // "1.023094 AU"
    std::string f = std::to_string(micro % 1'000'000);
    while (f.size() < 6) f.insert(f.begin(), '0');
    return std::to_string(micro / 1'000'000) + "." + f + " AU";
}
std::string reach_text(i64 micro) { // a small distance in km, a large one in AU
    return micro < 1000 ? group_thousands(micro * 149'598) + " km" : au_text(micro);
}
} // namespace

// The space programme (roadmap 16, DESIGN.md §15.4 to §15.8): its works, its aim, and the orbit ledger
// as it stands.
void Interface::draw_programme(Panel& p, const sim::World& world) {
    using civic::Work;
    p.gap();
    p.heading("The space programme", world.passes() > 0 ? "under way" : world.asteroids() > 0 ? "an asteroid in place" : "the far end-game",
              world.passes() > 0 ? pal::kTeal : pal::kDim);
    p.para("Not needed to win: a set of endings for a civilisation that has secured itself and has time to reach "
           "further. Steering first, moving second.",
           pal::kDim);
    auto count = [&](Work k, const char* one, const char* many) {
        const i32 n = world.works_count(k);
        return std::to_string(n) + " " + (n == 1 ? one : many);
    };
    p.para(count(Work::Accelerator, "launch accelerator", "launch accelerators") + ", " +
               count(Work::FlywheelHall, "flywheel hall", "flywheel halls") + ", " +
               count(Work::Asteroid, "steered asteroid", "steered asteroids") + ", " +
               count(Work::ColonyShip, "colony ship", "colony ships") + " launched",
           pal::kText);
    for (const Work k : {Work::Accelerator, Work::FlywheelHall, Work::Asteroid, Work::ColonyShip})
        if (const civic::Proposal* o = world.open_proposal(k))
            p.text("Proposal " + std::to_string(o->id) + ", " + std::string(civic::work_info(k).name) + ": " +
                       (o->stage == civic::Stage::Construction ? "done by " + date_text(o->next_time())
                                                               : std::string(civic::stage_name(o->stage))),
                   pal::kAmber, 1);
    p.buttons({{"An accelerator", world.can_propose(Work::Accelerator), [this] { propose_work(Work::Accelerator); }, false},
               {"A flywheel hall", world.can_propose(Work::FlywheelHall), [this] { propose_work(Work::FlywheelHall); }, false},
               {"An asteroid", world.can_propose(Work::Asteroid), [this] { propose_work(Work::Asteroid); }, false},
               {"A colony ship", world.can_propose(Work::ColonyShip), [this] { propose_work(Work::ColonyShip); }, false}});
    // what each still waits for
    std::vector<std::string> waits;
    if (!world.researched(civic::Effect::MassDrivers)) waits.push_back("the accelerators wait for their research");
    if (!world.researched(civic::Effect::Flywheels)) waits.push_back("the flywheels for theirs");
    if (world.works_count(Work::Tunnel) == 0) waits.push_back("both for the first tunnel");
    if (world.works_count(Work::Accelerator) == 0) waits.push_back("an asteroid and a colony ship for an accelerator");
    if (!world.researched(civic::Effect::PlanetaryDefence)) waits.push_back("an asteroid for the planetary defence's art of steering one");
    if (world.works_count(Work::Fission) + world.works_count(Work::Fusion) == 0) waits.push_back("and for reactors to push it");
    if (world.works_count(Work::Fusion) == 0) waits.push_back("a colony ship for a fusion plant to drive it");
    if (!waits.empty()) {
        std::string line;
        for (const std::string& wt : waits) line += (line.empty() ? "" : "; ") + wt;
        line[0] = static_cast<char>(line[0] - 'a' + 'A');
        p.para(line + ".", pal::kDim, 1);
    }

    // the aim, settled at the first pass
    const bool settled = world.passes() > 0 || world.ending() != sim::Ending::None;
    p.choices("Aim", {"Widen the orbit", "Stretch it to Jupiter"}, world.aim() == olap::Aim::Depart ? 1 : 0, [this, settled](int k) {
        if (settled || !session_) return;
        const olap::Aim aim = k == 1 ? olap::Aim::Depart : olap::Aim::Widen;
        if (session_->set_aim(aim)) status(std::string("The programme's aim: ") + olap::aim_name(aim));
    });
    p.para(world.aim() == olap::Aim::Widen
               ? "The Widened Orbit: the passes spread round the orbit, only as many as keep today's sunlight as the "
                 "star brightens. The planet stays green past the horizon."
               : "Departure: every pass at the near end, stretching the far end out to Jupiter's orbit, where Jupiter "
                 "throws the Earth out of the solar system. The sunlight falls and the oceans freeze on the way; the "
                 "Moon is expected to be lost; a flywheel hall must turn the Earth's face for the pass.",
           pal::kDim, 1);
    if (settled) p.para("The orbit's shape was settled at the first pass.", pal::kDim, 1);

    // the ledger as it stands (§15.5)
    if (world.asteroids() == 0 && world.passes() == 0) return;
    const olap::OrbitNow o = world.orbit();
    const olap::Pass pass = sim::World::asteroid_pass();
    const i64 now_years = world.time() / kYear, left_years = std::max<i64>(0, (world.horizon() - world.time()) / kYear);
    p.heading("The ledger", group_thousands(world.passes()) + " passes made");
    if (world.aim() == olap::Aim::Widen) {
        const i64 target = olap::constant_sunlight_orbit(world.sun_ppm());
        const i64 at_horizon = olap::kick_for_sunlight(world.sun_ppm_at(world.horizon()));
        const i64 still = pass.useful_ums > 0 ? std::max<i64>(0, (at_horizon - world.kick_ums()) / pass.useful_ums) : 0;
        p.text("The orbit now " + au_text(o.a_micro_au) + ", against " + au_text(target) + " to keep today's sunlight", pal::kText, 1);
        p.text("Still needed by the horizon: " + group_thousands(still) + " passes, one every " +
                   (still > 0 ? group_thousands(left_years / still) : std::string("-")) + " years; the asteroids make one every " +
                   (world.asteroids() > 0 ? group_thousands(olap::kPassEveryYears / world.asteroids()) : std::string("-")) + " years",
               still > 0 && world.asteroids() > 0 && olap::kPassEveryYears / world.asteroids() > left_years / std::max<i64>(still, 1)
                   ? pal::kAlarm
                   : pal::kText,
               1);
    } else {
        const i64 want = olap::kick_for_far_end(olap::kJupiterFarMicroAu);
        const i64 still = pass.useful_ums > 0 ? std::max<i64>(0, (want - world.kick_ums()) / pass.useful_ums) : 0;
        p.text("The orbit from 1 AU out to " + au_text(o.far_micro_au) + ", against Jupiter's 6 AU", pal::kText, 1);
        p.text("Still needed: " + group_thousands(still) + " passes; at " + group_thousands(world.asteroids()) + " asteroids, " +
                   (world.asteroids() > 0 ? group_thousands(still * olap::kPassEveryYears / world.asteroids() / 1'000'000) + " million years"
                                          : std::string("never")) +
                   " (" + group_thousands(left_years / 1'000'000) + " million to the horizon)",
               pal::kText, 1);
        if (world.oceans_frozen()) p.text("The oceans are frozen: the sea stations can be built on the ice", pal::kTeal, 1);
    }
    p.text("The sunlight: " + sim::brightness_text(world.sunlight_ppm()) + " of the start's, the star " + sim::brightness_text(world.sun_ppm()) +
               " as bright",
           pal::kText, 1);
    p.text("Each pass: a " + std::to_string(world.impact_ppb()) + " in a billion chance of striking; " +
               group_thousands(world.near_misses()) + " near misses so far",
           world.near_misses() > 0 ? pal::kAmber : pal::kDim, 1);
    p.text("Jupiter " + reach_text(olap::jupiter_inward_micro_au(o)) + " nearer the Sun for paying; the Moon " +
               (world.ending() == sim::Ending::Departure ? "lost to Jupiter" : "still with us"),
           pal::kDim, 1);
    (void)now_years;
    if (world.colonists() > 0)
        p.text(group_thousands(world.colonists()) + " people gone to the stars in the colony ships", pal::kText, 1);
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

    draw_programme(p, world);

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
        p.heading("The orbit ledger", world.passes() > 0 ? "as first reckoned" : "reckoned, not begun");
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
