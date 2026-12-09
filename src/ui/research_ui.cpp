// ui: the research tree (DESIGN.md §11.8; the night's N5), on Y.
//
// Who works on it and how fast; what they work on now, how far along, and when it could be ready; then
// every topic by field, with its grounding (established, demonstrated, speculative), what it needs,
// what it opens, and a button to put it next (logged). All of it read from the world each frame.
#include "ui/panel.hpp"
#include "ui/screens.hpp"

#include "civic/research.hpp"
#include "core/text.hpp"

#include <algorithm>

namespace ucbid::ui {

std::string date_text(GameSeconds t);

namespace pal = palette;

namespace {

Colour grounding_colour(civic::Grounding g) {
    switch (g) {
    case civic::Grounding::Established: return pal::kTeal;
    case civic::Grounding::Demonstrated: return pal::kText;
    case civic::Grounding::Speculative: return pal::kAmber;
    }
    return pal::kText;
}

} // namespace

float Interface::draw_research(const UiInput& in, float x, float w, float h, DrawList& out) {
    if (!research_open_ || !session_) return 0;
    const float s = text_scale();
    const float g = DrawList::kGlyph * s;
    const sim::World& world = session_->world();
    const auto topics = civic::topics();

    Panel p;
    p.wrap_at(66);
    p.title("Research", "Y closes");
    const i64 people = world.researchers();
    p.para(group_thousands(people) + " researchers work on the AI's programme: half one in a thousand of the shareholders, more "
           "as Research & Learning trusts the AI (" + std::to_string(world.trust().committee[civic::kResearch]) + "). They take "
           "one topic at a time; each also takes its least time, whatever is put into it.",
           pal::kDim);

    const u8 now = world.research_now();
    if (now != civic::kNone) {
        const civic::Topic& t = topics[now];
        const i64 done = world.research_done()[now], cost = t.cost_ry * 1000;
        p.heading(std::string("Now: ") + std::string(t.name), civic::grounding_name(t.grounding), grounding_colour(t.grounding));
        p.bar(cost > 0 ? static_cast<double>(done) / static_cast<double>(cost) : 1.0,
              group_thousands(done / 1000) + " of " + group_thousands(t.cost_ry) + " researcher-years");
        p.para(std::string(t.what), pal::kText, 1);
    } else {
        p.heading("Nothing open to research", "", pal::kDim);
    }

    // the tree, by field, in its order
    std::vector<std::string_view> fields;
    for (const civic::Topic& t : topics)
        if (std::find(fields.begin(), fields.end(), t.field) == fields.end()) fields.push_back(t.field);
    for (std::string_view f : fields) {
        p.gap();
        p.heading(std::string(f));
        for (u8 i = 0; i < topics.size(); ++i) {
            const civic::Topic& t = topics[i];
            if (t.field != f) continue;
            const bool ready = world.research_ready(i);
            const GameSeconds at = world.research_ready_at()[i];
            const bool done = world.research_done()[i] >= t.cost_ry * 1000;
            const bool open = world.research_open(i, world.time());
            std::string state = ready  ? "ready"
                                : done ? "ready on " + date_text(at)
                                : open ? (i == now ? "being worked on" : world.research_pick() == i ? "next" : "open")
                                       : "needs ";
            if (!ready && !done && !open)
                for (u8 n : t.needs)
                    if (n != civic::kNone && !world.research_ready(n)) state += std::string(topics[n].name) + "; ";
            p.text(std::string(t.name) + "  (" + civic::grounding_name(t.grounding) + ")", ready ? pal::kTeal : open ? pal::kText : pal::kDim, 1);
            if (t.effect == civic::Effect::Cable && ready && !world.cable_possible()) state = "cannot be made: the line ended";
            p.para(std::string(t.what) + ". " + group_thousands(t.cost_ry) + " researcher-years, " + std::to_string(t.least_years) +
                       " years at least. " + state + ". " + std::string(t.source),
                   pal::kDim, 2);
            if (!ready && !done && open && i != now && world.research_pick() != i && world.ending() == sim::Ending::None)
                p.buttons({{"Put it next", true, [this, i] {
                                if (session_->research(i)) status("Research: " + std::string(civic::topics()[i].name) + " next");
                            }}});
        }
    }

    p.place(&panel_states_["research"], panel_room(w, h));
    const Rect r = p.draw(in, out, x, g * 4.4f, g * 30, w * 0.42f, s, pal::kTeal);
    panels_.push_back(r);
    return r.x + r.w;
}

} // namespace ucbid::ui
