// ui: the proposal card (DESIGN.md §8.3; roadmap step 7): one card, quick to read: where the proposal
// is in its life, each committee's mark and the team whose view carried it, every team's estimate,
// risk, reasons and counter-proposal (any of which can be adopted, putting it to the committees in
// the proposal's place), the conditions of an approval, the work's progress, and the way to wait for
// the committees without watching the days go by.
#include "ui/panel.hpp"
#include "ui/screens.hpp"

#include "civic/committees.hpp"
#include "core/text.hpp"
#include "core/time.hpp"

#include <cstdio>

namespace ucbid::ui {

namespace pal = palette;

std::string tonnes_text(i64 t);
std::string years_text(i64 tonnes, i64 pace);
std::string pace_text(i64 pace);
std::string date_text(GameSeconds t);

namespace {

Colour colour_of(civic::Recommendation r) {
    switch (r) {
    case civic::Recommendation::Approve: return pal::kTeal;
    case civic::Recommendation::Amend: return pal::kAmber;
    case civic::Recommendation::Defer: return pal::kDim;
    case civic::Recommendation::Reject: return pal::kAlarm;
    }
    return pal::kText;
}

std::string upper(std::string s) {
    for (char& c : s)
        if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
    return s;
}

std::string counter_text(const civic::PitDraft& from, const civic::PitDraft& to) {
    std::string s;
    if (to.depth_m != from.depth_m) s += group_thousands(to.depth_m) + " m deep";
    if (to.pace_tpy != from.pace_tpy) s += (s.empty() ? "" : ", ") + pace_text(to.pace_tpy);
    if (to.overall_deg != from.overall_deg) s += (s.empty() ? "" : ", ") + std::to_string(to.overall_deg) + "\xC2\xB0 walls";
    return s;
}

} // namespace

void Interface::adopt_counter(u32 id, const civic::PitDraft& counter) {
    if (!session_) return;
    const civic::Proposal* p = session_->world().proposal(id);
    if (!p) return;
    if (civic::stage_open(p->stage) && !session_->withdraw(id)) return;
    draft_ = counter;
    if (const u32 next = propose_draft())
        status("Proposal " + std::to_string(id) + " withdrawn; proposal " + std::to_string(next) +
               " puts the counter-proposal in its place.");
}

void Interface::draw_proposal_card(const UiInput& in, float w, float h, DrawList& out) {
    (void)h;
    if (!card_open_ || !session_) return;
    const float s = text_scale();
    const float g = DrawList::kGlyph * s;
    const sim::World& world = session_->world();
    const auto& all = world.proposals();
    Panel p;
    if (all.empty()) {
        p.title("Proposals", "P closes");
        p.text("No proposals yet.");
        p.text("Draft the First Centre's pit in its panel (G), then put it to the committees.", pal::kDim);
        panels_.push_back(p.draw(in, out, w - g, g * 4.6f, g * 30, w * 0.5f, s, pal::kTeal, true));
        return;
    }
    const civic::Proposal& pr = all.back();
    const auto teams = civic::pit_teams();
    const auto committees = civic::starting_committees();
    p.title("Proposal " + std::to_string(pr.id) + ": the First Centre's pit", "P closes");

    // where it is in its life
    std::string when;
    switch (pr.stage) {
    case civic::Stage::Assessment: when = "In assessment: the teams report by " + date_text(pr.assessed); break;
    case civic::Stage::Deliberation: when = "In deliberation: the committees decide by " + date_text(pr.decided); break;
    case civic::Stage::Scheduled: when = "Approved on " + date_text(pr.decided) + "; the work begins " + date_text(pr.starts); break;
    case civic::Stage::Construction: when = "Under construction since " + date_text(pr.starts); break;
    case civic::Stage::InService: when = "Dug to " + group_thousands(pr.work.depth_m) + " m on " + date_text(pr.finished); break;
    case civic::Stage::Deferred: when = "Deferred on " + date_text(pr.decided) + ": revise the draft and put it again"; break;
    case civic::Stage::Rejected: when = "Rejected on " + date_text(pr.decided) + ": revise the draft and put it again"; break;
    case civic::Stage::Withdrawn: when = "Withdrawn on " + date_text(pr.finished); break;
    }
    p.text(when, pr.stage == civic::Stage::Deferred || pr.stage == civic::Stage::Rejected ? pal::kAlarm : pal::kAmber);
    p.text("Proposed " + date_text(pr.proposed) + ": " + group_thousands(pr.draft.depth_m) + " m deep, " +
           std::to_string(pr.draft.overall_deg) + "\xC2\xB0 walls, " + pace_text(pr.draft.pace_tpy));
    p.text("The AI's figures: " + tonnes_text(pr.facts.tonnes) + ", " + years_text(pr.facts.tonnes, pr.draft.pace_tpy), pal::kDim);

    // the committees and their teams
    const bool can_adopt = pr.stage == civic::Stage::Deliberation || pr.stage == civic::Stage::Deferred ||
                           pr.stage == civic::Stage::Rejected;
    for (u8 c : {civic::kExcavation, civic::kMaterials}) {
        std::string mark = pr.stage == civic::Stage::Assessment ? "assessing" : "deliberating";
        Colour mark_colour = pal::kDim;
        for (const civic::Verdict& v : pr.verdicts)
            if (v.committee == c) {
                mark = upper(v.recommendation == civic::Recommendation::Amend ? "approve with conditions"
                                                                               : civic::recommendation_name(v.recommendation)) +
                       " (" + std::string(teams[v.team].name) + ")";
                mark_colour = colour_of(v.recommendation == civic::Recommendation::Amend ? civic::Recommendation::Amend
                                                                                          : v.recommendation);
            }
        p.gap();
        p.heading(std::string(committees[c].name), mark, mark_colour);
        for (u8 t = 0; t < teams.size(); ++t) {
            if (teams[t].committee != c) continue;
            const std::string who = std::string(teams[t].name) + " (standing " + std::to_string(world.standing()[t]) + ")";
            const civic::Assessment* a = nullptr;
            for (const civic::Assessment& x : pr.assessments)
                if (x.team == t) a = &x;
            if (!a) {
                p.text(who + ": assessing", pal::kDim, 1);
                continue;
            }
            p.text(who + ": " + civic::recommendation_name(a->recommendation), colour_of(a->recommendation), 1);
            char buf[160];
            std::snprintf(buf, sizeof buf, "reckons %s (%.1f to %.1f), %.1f years; risk %d, benefit %d", tonnes_text(a->tonnes).c_str(),
                          static_cast<double>(a->tonnes_lo) / 1e9, static_cast<double>(a->tonnes_hi) / 1e9, a->years10 / 10.0,
                          a->risk, a->benefit);
            p.text(buf, pal::kDim, 2);
            for (const std::string& r : a->reasons) p.text("\"" + r + "\"", pal::kText, 2);
            if (a->counter && can_adopt) {
                const civic::PitDraft counter = *a->counter;
                const u32 id = pr.id;
                p.buttons({{"Adopt its counter-proposal: " + counter_text(pr.draft, counter), true,
                            [this, id, counter] { adopt_counter(id, counter); }, false}});
            }
        }
    }

    // the conditions, and the work
    if (!pr.conditions.empty()) {
        p.gap();
        p.heading("Conditions of the approval");
        for (const std::string& c : pr.conditions) p.text(c, pal::kText, 1);
    }
    if (pr.stage == civic::Stage::Construction || pr.stage == civic::Stage::InService) {
        p.gap();
        const i64 dug = std::min(world.pit_tonnes(), pr.target_tonnes);
        p.bar(pr.target_tonnes > 0 ? static_cast<double>(dug) / static_cast<double>(pr.target_tonnes) : 1.0,
              tonnes_text(dug) + " of " + tonnes_text(pr.target_tonnes) + " at " + pace_text(pr.work.pace_tpy));
    }

    // what can be done
    std::vector<Panel::Button> row;
    const GameSeconds wait = session_->until_next_stage();
    if (wait > 0 && !session_->jumping()) {
        const std::string what = pr.stage == civic::Stage::Assessment     ? "Wait for the teams"
                                 : pr.stage == civic::Stage::Deliberation ? "Wait for the decision"
                                 : pr.stage == civic::Stage::Scheduled    ? "Wait for the first blast"
                                                                          : "Wait for the last tonne";
        row.push_back({what + " (" + format_duration(wait) + ")", true, [this, wait] { session_->start_jump(wait); }, true});
    }
    if (civic::stage_open(pr.stage)) {
        const u32 id = pr.id;
        row.push_back({pr.stage == civic::Stage::Construction ? "Stop the work" : "Withdraw", true, [this, id] {
                           if (session_->withdraw(id)) status("Proposal " + std::to_string(id) + " withdrawn.");
                       }});
    }
    if (pr.stage == civic::Stage::Deferred || pr.stage == civic::Stage::Rejected || pr.stage == civic::Stage::Withdrawn ||
        pr.stage == civic::Stage::InService)
        row.push_back({"A new draft (G)", true, [this] { centre_open_ = true; }, false});
    if (!row.empty()) {
        p.gap();
        p.buttons(std::move(row));
    }
    panels_.push_back(p.draw(in, out, w - g, g * 4.6f, g * 40, w * 0.52f, s, pal::kTeal, true));
}

} // namespace ucbid::ui
