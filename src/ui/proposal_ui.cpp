// ui: the proposal card (DESIGN.md §8.3; roadmap step 7): one card, quick to read: where the proposal
// is in its life, each committee's mark and the team whose view carried it, every team's estimate,
// risk, reasons and counter-proposal (any of which can be adopted, putting it to the committees in
// the proposal's place), the conditions of an approval, the work's progress, and the way to wait for
// the committees without watching the days go by.
#include "ui/panel.hpp"
#include "ui/screens.hpp"

#include "civic/committees.hpp"
#include "civic/sites.hpp"
#include "core/text.hpp"
#include "core/time.hpp"

#include <algorithm>
#include <cstdio>

namespace ucbid::ui {

namespace pal = palette;

std::string tonnes_text(i64 t);
std::string years_text(i64 tonnes, i64 pace);
std::string pace_text(i64 pace);
std::string date_text(GameSeconds t);
std::string line_summary(const civic::LineFacts& f); // plan_ui.cpp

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

std::string watts_text(i64 w) {
    char buf[32];
    if (w >= 1'000'000'000) std::snprintf(buf, sizeof buf, "%.1f GW", static_cast<double>(w) / 1e9);
    else std::snprintf(buf, sizeof buf, "%.0f MW", static_cast<double>(w) / 1e6);
    return buf;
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
        p.place(&panel_states_["card"], panel_room(w, h));
        panels_.push_back(p.draw(in, out, w - g, g * 4.6f, g * 30, w * 0.5f, s, pal::kTeal, true));
        return;
    }
    if (card_id_ == 0 || card_id_ > all.size()) card_id_ = all.back().id;
    const civic::Proposal& pr = all[card_id_ - 1];
    const bool pit = pr.kind == civic::Work::Pit;
    const civic::WorkInfo& info = civic::work_info(pr.kind);
    const auto teams = civic::teams();
    const auto committees = civic::starting_committees();
    p.title("Proposal " + std::to_string(pr.id) + ": " + std::string(info.name), "P closes");
    if (all.size() > 1) {
        // the last few, to choose between
        std::vector<std::string> labels;
        std::vector<u32> ids;
        for (usize i = all.size() > 8 ? all.size() - 8 : 0; i < all.size(); ++i) {
            ids.push_back(all[i].id);
            labels.push_back(std::to_string(all[i].id) + (civic::stage_open(all[i].stage) ? "*" : ""));
        }
        int active = -1;
        for (usize i = 0; i < ids.size(); ++i)
            if (ids[i] == pr.id) active = static_cast<int>(i);
        p.choices("Proposals", labels, active, [this, ids](int i) { card_id_ = ids[static_cast<usize>(i)]; });
    }

    // where it is in its life
    std::string when;
    switch (pr.stage) {
    case civic::Stage::Assessment: when = "In assessment: the teams report by " + date_text(pr.assessed); break;
    case civic::Stage::Deliberation: when = "In deliberation: the committees decide by " + date_text(pr.decided); break;
    case civic::Stage::Scheduled:
        when = "Approved on " + date_text(pr.decided) + "; the work begins " +
               (pr.starts < 0 ? "when " + std::string(civic::work_info(pr.waits_for).name) + " is in service" : date_text(pr.starts));
        break;
    case civic::Stage::Construction:
        when = pit ? "Under construction since " + date_text(pr.starts)
                   : "Being built since " + date_text(pr.starts) + "; done by " + date_text(pr.next_time());
        break;
    case civic::Stage::InService:
        when = pit ? "Dug to " + group_thousands(pr.work.depth_m) + " m on " + date_text(pr.finished)
                   : "In service since " + date_text(pr.finished);
        break;
    case civic::Stage::Deferred: when = "Deferred on " + date_text(pr.decided) + ": revise the draft and put it again"; break;
    case civic::Stage::Rejected: when = "Rejected on " + date_text(pr.decided) + ": revise the draft and put it again"; break;
    case civic::Stage::Withdrawn: when = "Withdrawn on " + date_text(pr.finished); break;
    }
    p.text(when, pr.stage == civic::Stage::Deferred || pr.stage == civic::Stage::Rejected ? pal::kAlarm : pal::kAmber);
    if (pit) {
        p.text("Proposed " + date_text(pr.proposed) + ": " + group_thousands(pr.draft.depth_m) + " m deep, " +
               std::to_string(pr.draft.overall_deg) + "\xC2\xB0 walls, " + pace_text(pr.draft.pace_tpy));
        p.text("The AI's figures: " + tonnes_text(pr.facts.tonnes) + ", " + years_text(pr.facts.tonnes, pr.draft.pace_tpy), pal::kDim);
    } else {
        p.para("Proposed " + date_text(pr.proposed) + ": " + std::string(info.what));
        if (pr.kind == civic::Work::RingLine)
            p.para("From " + civic::station_name(session_->world().site_table(), pr.line.from) + " to " + civic::station_name(session_->world().site_table(), pr.line.to) + ", ring " +
                       std::to_string(olap::arcs()[pr.line.arc].ring + 1) + ": " + line_summary(pr.line) +
                       "; the guideway from " + group_thousands(pr.line.deepest_m) + " m to " +
                       group_thousands(pr.line.highest_m) + " m against the sea",
                   pal::kText);
        std::string bill;
        for (usize m = 0; m < civic::kMaterialCount; ++m)
            if (pr.at.bill[m] > 0)
                bill += (bill.empty() ? "" : ", ") + std::string(civic::material_info(static_cast<civic::Material>(m)).name) + " " +
                        group_thousands(pr.at.bill[m]) + " t";
        p.para("Its bill: " + bill, pal::kDim);
    }
    p.para("The site as shown: " + watts_text(pr.site.demand_w) + " of " + watts_text(pr.site.supply_w) + " drawn; " +
               watts_text(pr.site.heat_w) + " of heat, " + watts_text(pr.site.rejection_w) + " can leave",
           pal::kDim);

    // what can be done
    std::vector<Panel::Button> row;
    const GameSeconds next = civic::stage_open(pr.stage) ? pr.next_time() : -1;
    const GameSeconds wait = next > world.time() ? next - world.time() : 0;
    if (wait > 0 && !session_->jumping()) {
        const std::string what = pr.stage == civic::Stage::Assessment     ? "Wait for the teams"
                                 : pr.stage == civic::Stage::Deliberation ? "Wait for the decision"
                                 : pr.stage == civic::Stage::Scheduled    ? (pit ? "Wait for the first blast" : "Wait for the work to begin")
                                 : pit                                    ? "Wait for the last tonne"
                                                                          : "Wait for it to be finished";
        row.push_back({what + " (" + format_duration(wait) + ")", true, [this, wait] { session_->start_jump(wait); }, true});
    }
    if (civic::stage_open(pr.stage)) {
        const u32 id = pr.id;
        row.push_back({pr.stage == civic::Stage::Construction ? "Stop the work" : "Withdraw", true, [this, id] {
                           if (session_->withdraw(id)) status("Proposal " + std::to_string(id) + " withdrawn.");
                       }});
    }
    if (pit && (pr.stage == civic::Stage::Deferred || pr.stage == civic::Stage::Rejected || pr.stage == civic::Stage::Withdrawn ||
                pr.stage == civic::Stage::InService))
        row.push_back({"A new draft (G)", true, [this] { centre_open_ = true; }, false});
    if (!pit && (pr.stage == civic::Stage::Deferred || pr.stage == civic::Stage::Rejected || pr.stage == civic::Stage::Withdrawn) &&
        world.can_propose(pr.kind)) {
        const civic::Work kind = pr.kind;
        row.push_back({"Put it again", true, [this, kind] { propose_work(kind); }, false});
    }
    if (!row.empty()) {
        p.gap();
        p.buttons(std::move(row));
    }

    // the committees and their teams
    if (!pr.assessments.empty()) {
        p.gap();
        p.buttons({{card_full_ ? "Only the objections in full" : "Every assessment in full", true,
                    [this] { card_full_ = !card_full_; }, false}});
    }
    const bool can_adopt = pr.stage == civic::Stage::Deliberation || pr.stage == civic::Stage::Deferred ||
                           pr.stage == civic::Stage::Rejected;
    for (u8 c : civic::committees_for(pr.kind)) {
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
        // the summary (§8.3): a committee whose teams all approve, with nothing to adopt, in a line; the
        // rest, and all of them on asking, in full
        bool plain = !card_full_;
        std::string line;
        for (const civic::Assessment& a : pr.assessments) {
            if (teams[a.team].committee != c) continue;
            if (a.recommendation != civic::Recommendation::Approve || a.counter) plain = false;
            line += (line.empty() ? "" : "; ") + std::string(teams[a.team].name) + " (standing " +
                    std::to_string(world.standing()[a.team]) + "): " + civic::recommendation_name(a.recommendation);
        }
        if (plain && !line.empty()) {
            p.para(line, pal::kDim, 1, 80);
            continue;
        }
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
            char buf[200];
            if (pit)
                std::snprintf(buf, sizeof buf, "reckons %s (%.1f to %.1f), %.1f years; risk %d, benefit %d", tonnes_text(a->tonnes).c_str(),
                              static_cast<double>(a->tonnes_lo) / 1e9, static_cast<double>(a->tonnes_hi) / 1e9, a->years10 / 10.0,
                              a->risk, a->benefit);
            else
                std::snprintf(buf, sizeof buf, "reckons %s t (%s to %s), %.1f years; risk %d, benefit %d",
                              group_thousands(a->tonnes).c_str(), group_thousands(a->tonnes_lo).c_str(),
                              group_thousands(a->tonnes_hi).c_str(), a->years10 / 10.0, a->risk, a->benefit);
            p.para(buf, pal::kDim, 2, 80);
            for (const std::string& r : a->reasons) p.para("\"" + r + "\"", pal::kText, 2, 80);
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
    if (pit && (pr.stage == civic::Stage::Construction || pr.stage == civic::Stage::InService)) {
        p.gap();
        const i64 dug = std::min(world.pit_tonnes(), pr.target_tonnes);
        p.bar(pr.target_tonnes > 0 ? static_cast<double>(dug) / static_cast<double>(pr.target_tonnes) : 1.0,
              tonnes_text(dug) + " of " + tonnes_text(pr.target_tonnes) + " at " +
                  pace_text(pr.stage == civic::Stage::Construction ? pr.pace_now : pr.work.pace_tpy));
        if (pr.stage == civic::Stage::Construction && pr.pace_now < pr.work.pace_tpy)
            p.text(pr.pace_now > 0 ? "Held below its approved " + pace_text(pr.work.pace_tpy) + " by the power (B)"
                                   : "Stopped: the grid has no power to give it (B)",
                   pal::kAlarm);
    } else if (!pit && pr.stage == civic::Stage::Construction) {
        p.gap();
        const double f = static_cast<double>(world.time() - pr.starts) / static_cast<double>(pr.at.build_time);
        p.bar(std::clamp(f, 0.0, 1.0), "built by " + date_text(pr.next_time()));
    }

    p.place(&panel_states_["card"], panel_room(w, h));
    panels_.push_back(p.draw(in, out, w - g, g * 4.6f, g * 40, w * 0.52f, s, pal::kTeal, true));
}

} // namespace ucbid::ui
