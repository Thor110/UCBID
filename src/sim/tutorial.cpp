// sim: the tutorial, step by step (see tutorial.hpp).
#include "sim/tutorial.hpp"

#include "core/text.hpp"

namespace ucbid::sim {

namespace {

using civic::Stage;
using civic::Work;

// What has become of the newest proposal of a kind, for the lines below: "" if there is none.
std::string under_way(const World& w, Work kind) {
    const civic::Proposal* p = w.open_proposal(kind);
    if (!p) return {};
    return "Proposal " + std::to_string(p->id) + " is " + civic::stage_name(p->stage) + ".";
}

bool decided(Stage s) {
    return s == Stage::Scheduled || s == Stage::Construction || s == Stage::InService || s == Stage::Deferred ||
           s == Stage::Rejected;
}

} // namespace

std::vector<TutorialStep> tutorial(const World& w) {
    std::vector<TutorialStep> out;
    auto add = [&](std::string title, bool done, std::string now, Work work = Work::Count) {
        const std::string going = work != Work::Count ? under_way(w, work) : std::string();
        out.push_back({std::move(title), done, going.empty() ? std::move(now) : going, work});
    };
    const Flows f = w.flows();

    add("The site", w.site_chosen(),
        "The committees argue where to start: choose the site, and with it the difficulty.");

    add("The survey", f.surveys > 0,
        "Propose a survey (G, the works): it maps the rock and the aquifer. Aquifer Guard defers any boring "
        "until it is done.",
        Work::Survey);

    bool approved = false;
    for (const civic::Proposal& p : w.proposals())
        if (p.kind == Work::Pit && (p.stage == Stage::Scheduled || p.stage == Stage::Construction || p.stage == Stage::InService))
            approved = true;
    add("The first bench", approved,
        "Draft the pit in the First Centre's panel (G) and put it to the committees: Excavation, Energy & Heat, "
        "Water, Materials and Ecology each assess it.",
        Work::Pit);

    add("The spoil", f.placings > 0,
        "Every tonne dug has a use, or must be placed: propose a placing for the fill and the waste (G).",
        Work::Placing);

    add("The terraces", f.terraces > 0,
        w.terrace_levels() == 0
            ? "Dig the pit 100 m deep: its benches become the first terraces, homes, workshops and farms."
            : "Fit out the dug benches as terraces (G): homes, workshops and farms facing the open centre.",
        Work::Terraces);

    {
        std::vector<std::string> missing;
        if (f.waterworks == 0) missing.push_back("waterworks");
        if (f.air_plants == 0) missing.push_back("an air plant");
        if (f.recycling == 0) missing.push_back("a recycling centre");
        if (f.sea_loops == 0) missing.push_back("a heat loop to the sea");
        std::string now = "Still to come:";
        for (usize i = 0; i < missing.size(); ++i) now += (i ? ", " : " ") + missing[i];
        add("Life support", missing.empty(), now + ". Water, air, recycling and the heat's way out keep the people.");
    }

    bool roof = false;
    for (const civic::Proposal& p : w.proposals())
        if (p.kind == Work::Roof && decided(p.stage)) roof = true;
    add("The roof question", roof,
        "Put a roof stage to the committees: Light & Space and Density argue whether the pit stays open as a "
        "light well, is roofed over, or both.",
        Work::Roof);

    add("The first tunnel", f.tunnels > 0,
        w.pit_floor_m() == 0 ? "When the pit reaches its floor, bore the first tunnel from it to the next district."
                             : "Bore the first tunnel from the pit's floor to the next district, with the first maglev link (G).",
        Work::Tunnel);

    {
        std::string now = "Bring in the first " + group_thousands(civic::kFirstPopulation) + " people, and keep them on the "
                          "site's own loops: " + group_thousands(f.residents) + " live there now";
        if (f.keeps.least() <= f.residents) now += std::string(", and it is short of ") + f.keeps.short_of();
        now += ".";
        if (f.residents >= civic::kFirstPopulation) {
            if (f.to_rock_w > 0) now += " Its heat must all leave, not warm the rock.";
            if (f.printers == 0) now += " A compost printer must close the food loop.";
        }
        add("Self-sustaining", w.site().sustained_at >= 0, now);
    }
    return out;
}

usize tutorial_next(const std::vector<TutorialStep>& steps) {
    for (usize i = 0; i < steps.size(); ++i)
        if (!steps[i].done) return i;
    return steps.size();
}

} // namespace ucbid::sim
