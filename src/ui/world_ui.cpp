// ui: the world (DESIGN.md §11, §5; the night's N1 and N2), on I.
//
// The regions at a glance, then one region in full: its profile (climate, ground, coast, development,
// towns) and its risk register, hazard by hazard (how many are exposed, how many of them a year's events
// would be expected to take, how likely a year with a thousand dead is, how much warning there is).
// Then the world's own: the threats detected and coming, the sea, the last disasters, and what every
// hazard has taken since the start. All of it read from the world each frame.
#include "ui/panel.hpp"
#include "ui/screens.hpp"

#include "core/text.hpp"
#include "sim/demography.hpp"
#include "sim/hazards.hpp"
#include "sim/people.hpp"
#include "sim/relief.hpp"

#include <algorithm>

namespace ucbid::ui {

std::string date_text(GameSeconds t);

namespace pal = palette;

namespace {

std::string millions(i64 n) {
    if (n >= 1'000'000) return std::to_string(n / 1'000'000) + "." + std::to_string(n % 1'000'000 / 100'000) + " million";
    return group_thousands(n);
}

std::string ppm_text(i64 ppm) { // a chance in millionths, as a percentage or "1 in N"
    if (ppm <= 0) return "none";
    if (ppm >= 10'000) return std::to_string(ppm / 10'000) + "%";
    return "1 in " + group_thousands(1'000'000 / ppm);
}

std::string metres(i64 mm) { return std::to_string(mm / 1000) + "." + std::to_string(mm % 1000 / 100) + " m"; }

std::string hdi(i32 d) { return "0." + std::to_string(d); }

} // namespace

float Interface::draw_world(const UiInput& in, float x, float w, float h, DrawList& out) {
    if (!world_open_ || !session_) return 0;
    const float s = text_scale();
    const float g = DrawList::kGlyph * s;
    const sim::World& world = session_->world();
    const auto& regions = world.regions();
    if (regions.empty()) return 0;
    world_region_ = std::clamp(world_region_, 0, static_cast<int>(regions.size()) - 1);

    Panel p;
    p.wrap_at(66);
    p.title("The world", "I closes");
    p.para(millions(world.total_population()) + " people in " + std::to_string(regions.size()) +
               " regions; the sea stands " + metres(world.sea_rise_mm()) + " above 2000's level.",
           pal::kText);

    // the regions to choose from
    std::vector<std::string> names;
    for (usize r = 0; r < regions.size(); ++r) names.push_back(std::to_string(r));
    p.choices("Region", names, world_region_, [this](int i) { world_region_ = i; });

    const sim::Region& g0 = regions[static_cast<usize>(world_region_)];
    const sim::RegionProfile& pr = g0.profile;
    p.heading("Region " + std::to_string(world_region_), millions(g0.population) + " people");
    p.para(std::string("A ") + sim::climate_name(pr.climate) + " climate; the ground's shaking " + sim::seismic_name(pr.seismic) +
               ". " + std::to_string(pr.coast_pct) + "% live near the coast, " + std::to_string(pr.low_pct) +
               "% less than ten metres above the sea, " + std::to_string(pr.river_pct) + "% on a floodplain. " +
               "A development index of " + hdi(pr.development) + "; " + std::to_string(pr.urban_pct) + "% in towns.",
           pal::kText, 1);
    const i64 full = g0.capacity > 0 ? g0.population * 100 / g0.capacity : 0;
    p.para("It carries " + std::to_string(full) + "% of what it could" +
               (g0.sea_permille > 0 ? "; the sea has taken " + std::to_string(g0.sea_permille / 10) + "." +
                                          std::to_string(g0.sea_permille % 10) + "% of its room"
                                    : std::string()) +
               ".",
           pal::kDim, 1);

    // its people (sim/demography.hpp)
    {
        const sim::Ages a = sim::ages_of(g0.cohorts.alive(g0.population, world.time()));
        const Fixed rate = sim::natural_rate(g0.tfr_milli) +
                           (g0.capacity > 0 ? g0.growth_per_year * Fixed::ratio(g0.capacity - g0.population, g0.capacity) : Fixed::zero());
        const i64 per_mille = rate.scale(1000); // a year, in thousandths
        auto tenths = [](i64 v) { return (v < 0 ? "-" : "") + std::to_string(std::abs(v) / 10) + "." + std::to_string(std::abs(v) % 10); };
        p.para(tenths(g0.tfr_milli / 100) + " children to a woman (replacement is 2.1); a life of " + tenths(g0.life_tenths) +
                   " years at birth; a mean age of " + tenths(a.mean_age_tenths) + ". " +
                   (per_mille >= 0 ? "Growing " : "Shrinking ") + tenths(std::abs(per_mille)) + "% a year, towards " +
                   millions(sim::settles_at(g0.capacity, g0.growth_per_year, g0.tfr_milli)) + ".",
               pal::kText, 1);
    }

    // its relief cities (the night's N11)
    p.gap();
    {
        const i32 r = world_region_;
        const i32 cities = world.relief_cities(r);
        p.heading("Its relief cities", cities > 0 ? std::to_string(cities) + " of " + std::to_string(sim::kReliefPerRegion) : std::string("none"),
                  cities > 0 ? pal::kTeal : pal::kDim);
        const i64 willing = world.willing_permille(r);
        if (cities > 0) {
            const i64 units = world.engagement_units(r);
            p.para(millions(g0.relief) + " people on high ground, of room for " + millions(cities * sim::kReliefCapacity) + "; " +
                       group_thousands(units) + " community engagement units (" + group_thousands(units * sim::kUnitPeople) +
                       " people) reach " + group_thousands(units * sim::kReachPerUnitYear) + " a year, and " +
                       std::to_string(willing / 10) + "." + std::to_string(willing % 10) + "% of them accept. " +
                       group_thousands(g0.relieved) + " have come in all.",
                   pal::kText, 1);
        } else {
            p.para("None yet. Of those a relief city's units would reach, about " + std::to_string(willing / 10) + "." +
                       std::to_string(willing % 10) + "% would accept in a year: the more the place struggles and the "
                       "clearer its dangers, the sooner its people come.",
                   pal::kDim, 1);
        }
        if (const civic::Proposal* o = world.open_proposal(civic::Work::ReliefCity))
            p.text("Proposal " + std::to_string(o->id) + ", a relief city in region " + std::to_string(o->region) + ": " +
                       civic::stage_name(o->stage),
                   pal::kAmber, 1);
        std::vector<Panel::Button> row;
        row.push_back({"Put a relief city here to the committees", world.can_propose_relief(r), [this, r] {
                           const u32 id = session_->propose_relief(r);
                           if (id) status("Proposal " + std::to_string(id) + ", a relief city in region " + std::to_string(r) + ", put to the committees.");
                           else status("The committees cannot take a relief city here now.");
                       }, false});
        if (world.emergency_open())
            row.push_back({"Act first: build it now", world.can_propose_relief(r), [this, r] {
                               const u32 id = session_->propose_emergency(civic::Work::ReliefCity, r);
                               if (id) status("Emergency powers: a relief city in region " + std::to_string(r) + " begins in a week. The meeting will judge it.");
                           }, false});
        p.buttons(std::move(row));
    }

    // its risk register
    p.gap();
    i64 total = 0;
    struct Risk { sim::Hazard h; i64 per_year; i64 chance; };
    std::vector<Risk> rows;
    for (const sim::LocalHazard& lh : sim::local_hazards()) {
        const i64 e = sim::expected_deaths_per_year(pr, lh.hazard, g0.population);
        total += e;
        rows.push_back({lh.hazard, e, sim::chance_of_1000_ppm(pr, lh.hazard, g0.population)});
    }
    std::stable_sort(rows.begin(), rows.end(), [](const Risk& a, const Risk& b) { return a.per_year > b.per_year; });
    p.heading("Its risk register", "about " + group_thousands(total) + " a year", total * 100'000 > g0.population * 3 ? pal::kAmber : pal::kTeal);
    p.para("What each hazard would be expected to take in a year, on the long run's average (a few years do most of "
           "the killing), and how likely a year is with an event that kills a thousand or more.",
           pal::kDim, 1);
    for (const Risk& r : rows) {
        if (r.per_year <= 0 && r.chance <= 0) continue;
        const sim::LocalHazard& lh = sim::local_hazards()[static_cast<usize>(r.h)];
        p.text(std::string(sim::hazard_name(r.h)) + ": " + group_thousands(r.per_year) + " a year; a year with 1,000 dead: " +
                   ppm_text(r.chance) + "; warning: " + lh.warning + "; " +
                   std::to_string(sim::exposed_permille(pr, r.h) / 10) + "% exposed",
               r.chance >= 100'000 ? pal::kAmber : pal::kText, 1);
    }

    // the threats coming
    p.gap();
    p.heading("Threats detected", world.threats().empty() ? "none" : std::to_string(world.threats().size()),
              world.threats().empty() ? pal::kTeal : pal::kAmber);
    for (const sim::Threat& t : world.threats())
        p.text(sim::threat_text(t) + "; " + (t.hazard == sim::Hazard::Pandemic ? "peaks " : t.turned_away ? "passes " : "strikes ") +
                   date_text(t.strikes) + (t.region >= 0 ? ", region " + std::to_string(t.region) : std::string()),
               t.turned_away ? pal::kDim : pal::kAmber, 1);
    if (world.threats().empty())
        p.para("The skies are watched, the volcanoes listened to, and new diseases looked for: what is found is "
               "shown here before it strikes.",
               pal::kDim, 1);

    // the last disasters
    if (!world.disasters().empty()) {
        p.gap();
        p.heading("The last disasters");
        const auto& d = world.disasters();
        for (usize k = 0; k < std::min<usize>(8, d.size()); ++k) { // the latest first
            const sim::Disaster& e = d[d.size() - 1 - k];
            p.text(date_text(e.time) + ": " + sim::hazard_single(e.hazard) +
                       (e.region >= 0 ? ", region " + std::to_string(e.region) : std::string(", the world")) + ", " +
                       millions(e.deaths) + " lost" + (e.saved >= 100 ? " (warnings saved " + millions(e.saved) + ")" : ""),
                   pal::kText, 1);
        }
    }

    // what each hazard has taken
    i64 all = 0;
    for (i64 n : world.hazard_lost()) all += n;
    if (all > 0) {
        p.gap();
        p.heading("Lost to the hazards since 2126", millions(all));
        for (usize hz = 0; hz < sim::kHazards; ++hz)
            if (world.hazard_lost()[hz] > 0)
                p.text(std::string(sim::hazard_name(static_cast<sim::Hazard>(hz))) + ": " + millions(world.hazard_lost()[hz]), pal::kDim, 1);
    }

    p.place(&panel_states_["world"], panel_room(w, h));
    const Rect r = p.draw(in, out, x, g * 4.4f, g * 30, w * 0.42f, s, pal::kTeal);
    panels_.push_back(r);
    return r.x + r.w;
}

} // namespace ucbid::ui
