// ui: the people and the dividend (DESIGN.md §3, §11.1, §11.7, §13.5; roadmap step 10), on H.
//
// The dividend first: the planet's, measure by measure, and the First Centre's once anyone lives there.
// Then the place selected (or the whole world, with none): how many live there, by age, what they do,
// their households; and close up, its people drawn by address (gen::person_at), the same people each
// time the place is looked at. Nothing here is kept: it is worked out from the world each frame.
//
// A cell on the globe belongs to one of the world's regions: the region the First Centre's site is in
// is the first, where its people come from and go back to; the rest of the Earth's regions share out the
// others. A cell in the pit, once anyone lives there, is the First Centre's.
#include "ui/panel.hpp"
#include "ui/screens.hpp"

#include "core/text.hpp"
#include "gen/people.hpp"
#include "sim/dividend.hpp"
#include "sim/people.hpp"

#include <algorithm>
#include <cstdio>

namespace ucbid::ui {

namespace pal = palette;

namespace {

constexpr u64 kShown = 8; // people close up at a time

// The work of the old surface cities, a century on (a hundred to a share).
const std::vector<gen::Job>& surface_jobs() {
    static const std::vector<gen::Job> jobs{
        {"in the city's services", 22}, {"in health and care", 14}, {"in the offices", 14},
        {"in the shops and markets", 12}, {"in the factories", 11},  {"on the roads and railways", 8},
        {"on the farms", 8},              {"teaching", 6},           {"in building and repair", 5},
    };
    return jobs;
}

// The First Centre's, from what it has built: its farms, its plants, the dig.
std::vector<gen::Job> centre_jobs(const sim::Flows& f, i64 residents) {
    std::vector<gen::Job> jobs{{"on the terrace farms", 24}, {"in health and care", 12}, {"teaching", 7},
                               {"keeping the homes", 8}};
    if (f.waterworks > 0) jobs.push_back({"at the waterworks", 5});
    if (f.air_plants > 0) jobs.push_back({"at the air plant", 5});
    if (f.recycling > 0) jobs.push_back({"at the recycling centre", 6});
    if (f.printers > 0) jobs.push_back({"at the compost printers", 3 + f.printers});
    if (f.tunnels > 0) jobs.push_back({"on the maglev", 4});
    if (f.crew > 0 && residents > 0)
        jobs.push_back({"on the dig", static_cast<i32>(std::clamp<i64>(f.crew * 100 / residents, 1, 40))});
    return jobs;
}

std::string per_cent(i64 part, i64 whole) {
    if (whole <= 0) return "0%";
    return std::to_string((part * 100 + whole / 2) / whole) + "%";
}

std::string tenths(i64 t) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%lld.%lld", static_cast<long long>(t / 10), static_cast<long long>(t % 10));
    return buf;
}

} // namespace

float Interface::draw_people(const UiInput& in, float x, float w, float h, DrawList& out) {
    if (!people_open_ || !session_) return 0;
    const float s = text_scale();
    const float g = DrawList::kGlyph * s;
    const sim::World& world = session_->world();
    const sim::Site& site = world.site();
    const sim::Flows f = world.flows();
    const GameSeconds now = world.time();
    const planet::Earth* earth = earth_ ? &earth_->data() : nullptr;

    Panel p;
    p.wrap_at(64);
    p.title("The people", "H closes");

    // the dividend: the planet's, measure by measure
    const sim::Dividend planet = sim::planet_dividend(world);
    const sim::Weights& wt = world.weights();
    p.heading("The dividend", std::to_string(planet.total(wt)) + " of 100", pal::kTeal);
    p.para(world.meetings_held() == 0
               ? "The shareholders' quality of life: the mean of every measure, each the people's own, weighted by how "
                 "many live where. What the AI is held to. Every measure weighs the same until the General Meeting sits."
               : "The shareholders' quality of life: every measure the people's own, weighted by how many live where, "
                 "and the measures by the priorities the General Meeting set for this term (x2, x3). What the AI is held to.",
           pal::kDim);
    const sim::Dividend centre = sim::centre_dividend(world);
    for (usize m = 0; m < sim::kMeasures; ++m) {
        std::string label = std::string(sim::measure_name(static_cast<sim::Measure>(m))) + "  " +
                            std::to_string(planet.score[m]) + (wt[m] > 1 ? "  x" + std::to_string(wt[m]) : "");
        if (centre.people > 0) label += "  (First Centre " + std::to_string(centre.score[m]) + ")";
        p.bar(planet.score[m] / 100.0, label);
    }
    if (centre.people > 0)
        p.para("The First Centre's own: " + std::to_string(centre.total(wt)) + " of 100, for its " +
                   group_thousands(centre.people) + " people",
               pal::kTeal);

    // the place: the selected cell's region, the First Centre, or the world
    p.gap();
    std::array<i64, sim::kCohorts> alive{};
    std::string where = "The world";
    std::vector<gen::Job> jobs = surface_jobs();
    gen::Tradition tradition = gen::Tradition::English;
    u64 address = 0;
    bool close_up = false;
    std::optional<u32> anchor;
    if (selected_ != planet::kNoCell && earth) anchor = earth_->index_of(selected_);
    const bool in_pit = selected_ != planet::kNoCell && !pit_lines_at(selected_).empty() && site.residents > 0;
    if (in_pit) {
        where = "The First Centre";
        alive = site.cohorts.alive(site.residents, now);
        jobs = centre_jobs(f, site.residents);
        if (earth && centre_) tradition = gen::tradition_of(earth->countries[earth->country[centre_->anchor_index]].code);
        close_up = true;
    } else if (anchor && !world.regions().empty()) {
        const usize n = world.regions().size();
        const u16 er = earth->region[*anchor];
        const u16 home = centre_ ? earth->region[centre_->anchor_index] : 0;
        const usize r = er == home || n == 1 ? 0 : 1 + (static_cast<usize>(er) % (n - 1));
        const sim::Region& region = world.regions()[r];
        alive = region.cohorts.alive(region.population, now);
        const planet::EarthCountry& c = earth->countries[earth->country[*anchor]];
        const planet::EarthRegion& er_row = earth->regions[er];
        where = earth->country[*anchor] == 0 ? std::string("The open sea")
                : er                         ? ascii_fold(er_row.name + ", " + c.name)
                                             : ascii_fold(c.name);
        tradition = gen::tradition_of(c.code);
        close_up = earth->country[*anchor] != 0;
        where += " (region " + std::to_string(r + 1) + " of " + std::to_string(n) + ")";
    } else {
        for (const sim::Region& region : world.regions()) {
            const auto a = region.cohorts.alive(region.population, now);
            for (usize k = 0; k < sim::kCohorts; ++k) alive[k] += a[k];
        }
        if (site.residents > 0) {
            const auto a = site.cohorts.alive(site.residents, now);
            for (usize k = 0; k < sim::kCohorts; ++k) alive[k] += a[k];
        }
    }
    const sim::Ages ages = sim::ages_of(alive);
    const i64 all = ages.total();
    p.heading(where, group_thousands(all) + " people", pal::kTeal);
    if (all > 0) {
        p.para("Mean age " + tenths(ages.mean_age_tenths) + " years; about " + tenths(ages.household_tenths()) +
                   " to a household",
               pal::kDim);
        // the ages in twenty-year bands, against the largest
        std::array<i64, 6> band{};
        for (usize k = 0; k < sim::kCohorts; ++k) band[std::min<usize>(k / 4, 5)] += alive[k];
        const i64 most = std::max<i64>(*std::max_element(band.begin(), band.end()), 1);
        static const char* kBands[] = {"0 to 19", "20 to 39", "40 to 59", "60 to 79", "80 to 99", "100 and over"};
        for (usize b = 0; b < band.size(); ++b)
            if (band[b] > 0 || b < 5)
                p.bar(static_cast<double>(band[b]) / static_cast<double>(most),
                      std::string(kBands[b]) + "  " + group_thousands(band[b]));
        p.para("Cared for (under 5) " + per_cent(ages.youngest, all) + "; learning (5 to 19) " +
                   per_cent(ages.learning, all) + "; working (20 to 64) " + per_cent(ages.working, all) +
                   "; retired " + per_cent(ages.retired, all),
               pal::kText);
    }

    // close up: the people at this address
    if (close_up && all > 0) {
        if (people_cell_ != selected_) people_cell_ = selected_, people_from_ = 0;
        address = selected_;
        p.gap();
        p.heading("Close up", "people " + group_thousands(static_cast<i64>(people_from_ + 1)) + " to " +
                                  group_thousands(static_cast<i64>(people_from_ + kShown)));
        for (u64 i = people_from_; i < people_from_ + kShown; ++i) {
            const gen::Person who = gen::person_at(world.seed(), address, i, alive, ages.household_tenths(), jobs, tradition);
            p.text(who.name + ", " + std::to_string(who.age), pal::kText);
            p.text(who.work + "; a household of " + std::to_string(who.household), pal::kDim, 1);
        }
        p.buttons({{"Earlier", people_from_ > 0, [this] { people_from_ -= std::min<u64>(people_from_, kShown); }},
                   {"More", true, [this] { people_from_ += kShown; }}});
    } else {
        p.gap();
        p.para(world.regions().empty() ? "No one yet." : "Select a place on land to meet its people.", pal::kDim);
    }

    // the great work's crews (the night's N12)
    {
        const sim::World::Labour l = world.labour();
        p.gap();
        p.heading("The great work's crews", group_thousands(l.workers) + " of working age", pal::kTeal);
        for (usize k = 0; k < sim::kSkills; ++k) {
            const bool short_of = l.need[k] > l.have[k];
            if (l.need[k] == 0 && l.trained[k] == 0) continue;
            p.text(std::string(sim::skill_name(static_cast<sim::Skill>(k))) + ": " + group_thousands(l.need[k]) + " needed, " +
                       group_thousands(l.have[k]) + " there" + (l.trained[k] > 0 ? " (" + group_thousands(l.trained[k]) + " trained)" : std::string()),
                   short_of ? pal::kAmber : pal::kText, 1);
        }
        p.para(std::to_string(world.works_count(civic::Work::TrainingCentre)) + " training centres; the trained go " +
                   sim::orders_name(world.orders()) + ". A work begun short of a skill takes longer, up to four times.",
               pal::kDim, 1);
        const sim::Orders other = world.orders() == sim::Orders::Even ? sim::Orders::Shortest : sim::Orders::Even;
        p.buttons({{std::string("Send the trained ") + sim::orders_name(other), world.ending() == sim::Ending::None,
                    [this, other] {
                        if (session_->set_orders(other)) status(std::string("Standing orders: the trained go ") + sim::orders_name(other));
                    }, false}});
    }

    p.place(&panel_states_["people"], panel_room(w, h));
    const Rect r = p.draw(in, out, x, g * 4.4f, g * 30, w * 0.4f, s, pal::kTeal);
    panels_.push_back(r);
    return r.x + r.w;
}

} // namespace ucbid::ui
