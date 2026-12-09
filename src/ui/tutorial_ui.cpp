// ui: the tutorial (DESIGN.md §6.2; roadmap step 9), on T: the nine steps of the First Centre, each
// ticked when the world says it is done (sim::tutorial), the next one's line on what to do, and a button
// to do it where one work does it. It sits at the top right, above the events.
#include "ui/panel.hpp"
#include "ui/screens.hpp"

#include "sim/tutorial.hpp"

namespace ucbid::ui {

namespace pal = palette;

float Interface::draw_tutorial(const UiInput& in, float w, float h, DrawList& out) {
    (void)h;
    if (!tutorial_open_ || !session_ || card_open_ || flows_open_ || people_open_ || plan_open_ || arch_open_ || score_open_ || meeting_open_ || world_open_ || research_open_) return 0; // under the card and the panels
    const float s = text_scale();
    const float g = DrawList::kGlyph * s;
    const sim::World& world = session_->world();
    const std::vector<sim::TutorialStep> steps = sim::tutorial(world);
    const usize next = sim::tutorial_next(steps);
    usize done = 0;
    for (const sim::TutorialStep& st : steps) done += st.done;

    Panel p;
    p.wrap_at(46);
    p.title("The tutorial", "T closes");
    p.text(std::to_string(done) + " of " + std::to_string(steps.size()) + " steps done", pal::kDim);
    for (usize i = 0; i < steps.size(); ++i) {
        const sim::TutorialStep& st = steps[i];
        const std::string mark = st.done ? "[x] " : i == next ? "[>] " : "[ ] ";
        p.text(mark + std::to_string(i + 1) + ". " + st.title, st.done ? pal::kDim : i == next ? pal::kAmber : pal::kText);
        if (i == next) p.para(st.now, pal::kText, 1);
    }
    if (next == steps.size()) {
        p.para("The First Centre keeps its people on its own loops: the tutorial is done, and the globe opens.", pal::kTeal);
    } else {
        const sim::TutorialStep& st = steps[next];
        std::vector<Panel::Button> row;
        const civic::Work k = st.work;
        if (next == 0) {
            // (the debate's own panel is on the left)
        } else if (k == civic::Work::Pit) {
            row.push_back({"The First Centre (G)", true, [this] { go_to_first_centre(); }, true});
        } else if (k != civic::Work::Count) {
            if (const civic::Proposal* o = world.open_proposal(k)) {
                const u32 id = o->id;
                row.push_back({"Its card (P)", true, [this, id] { card_open_ = true, card_id_ = id; }, false});
            } else {
                row.push_back({"Propose " + std::string(civic::work_info(k).name), world.can_propose(k),
                               [this, k] { propose_work(k); }, true});
            }
        }
        if (!row.empty()) p.buttons(std::move(row));
    }
    p.place(&panel_states_["tutorial"], panel_room(w, h));
    const Rect r = p.draw(in, out, w - g, g * 4.4f, g * 24, w * 0.3f, s, pal::kTeal, true);
    panels_.push_back(r);
    return r.y + r.h;
}

} // namespace ucbid::ui
