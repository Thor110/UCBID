// ui: the committees and the General Meeting (DESIGN.md §3, §7, §8; roadmap step 14), on U.
//
// The General Meeting first: the shareholders' trust in the AI, its mandate and what that means for the
// committees' pace, when the next meeting sits, and the last one's votes, as the Open Source World Order
// counts them (those who took part, those whose votes counted because they understood the question, those
// for), its decision and the priorities it set for the term. Then the twelve committees, each with its
// trust in the AI and its teams' standing. All of it is read from the world each frame.
#include "ui/panel.hpp"
#include "ui/screens.hpp"

#include "civic/committees.hpp"
#include "core/text.hpp"
#include "gen/logo.hpp"
#include "gen/names.hpp"
#include "gen/people.hpp"
#include "sim/dividend.hpp"

#include <algorithm>

namespace ucbid::ui {

std::string date_text(GameSeconds t);

namespace pal = palette;

namespace {

Colour trust_colour(i32 t) { return t >= 60 ? pal::kTeal : t >= 35 ? pal::kAmber : pal::kAlarm; }

std::string share(i64 part, i64 whole) {
    if (whole <= 0) return "0%";
    return std::to_string((part * 100 + whole / 2) / whole) + "%";
}

// A logo's convex parts, fanned into triangles, in a square of side `size` at (x, y).
void draw_logo(const gen::Logo& logo, float x, float y, float size, DrawList& out) {
    std::vector<Vtx> tris;
    const float half = size / 2, cx = x + half, cy = y + half;
    for (const gen::LogoShape& shape : gen::logo_shapes(logo)) {
        const Colour c{shape.colour.r, shape.colour.g, shape.colour.b};
        auto at = [&](usize k) {
            return Vtx{cx + static_cast<float>(shape.points[k][0]) * half / 1000.0f,
                       cy - static_cast<float>(shape.points[k][1]) * half / 1000.0f, c};
        };
        for (usize k = 1; k + 1 < shape.points.size(); ++k) tris.insert(tris.end(), {at(0), at(k), at(k + 1)});
    }
    out.triangles(std::move(tris));
}

const char* mandate_means(civic::Mandate m) {
    switch (m) {
    case civic::Mandate::Narrow: return "the committees take twice as long over every proposal";
    case civic::Mandate::Standard: return "the committees deliberate as their trust allows";
    case civic::Mandate::Wide: return "small works are decided as soon as they are assessed";
    }
    return "";
}

} // namespace

float Interface::draw_meeting(const UiInput& in, float x, float w, float h, DrawList& out) {
    if (!meeting_open_ || !session_) return 0;
    const float s = text_scale();
    const float g = DrawList::kGlyph * s;
    const sim::World& world = session_->world();
    const civic::Trust& trust = world.trust();
    const auto committees = civic::starting_committees();
    const auto teams = civic::teams();

    Panel p;
    p.wrap_at(64);
    p.title("The committees and the General Meeting", "U closes");

    // the General Meeting
    p.heading("The General Meeting", "trust " + std::to_string(trust.meeting), trust_colour(trust.meeting));
    p.bar(trust.meeting / 100.0, "The shareholders' trust in the AI: " + std::to_string(trust.meeting) + " of 100");
    if (world.ai() > 1)
        p.text("AI " + std::to_string(world.ai()) + ": " + std::to_string(world.ai() - 1) + " dismissed before it", pal::kAmber);
    p.para(std::string("The mandate is ") + civic::mandate_name(world.mandate()) + ": " + mandate_means(world.mandate()) + ".",
           world.mandate() == civic::Mandate::Narrow ? pal::kAmber : pal::kText);
    if (world.ending() == sim::Ending::None)
        p.text("It sits every five years: next on " + date_text(world.next_meeting()) + ", term " +
                   group_thousands(world.meetings_held() + 1),
               pal::kDim);
    p.text(world.dismissal_ends() ? "A dismissal ends the game, as chosen at the start"
                                  : "A dismissed AI is succeeded by a new one, trusted by no one",
           pal::kDim);
    if (world.meetings().empty()) {
        p.para("It has not sat yet. Until it does, every measure of the dividend weighs the same.", pal::kDim);
    } else {
        const civic::Meeting& m = world.meetings().back();
        p.gap();
        p.heading("Term " + group_thousands(m.number) + ", " + date_text(m.time), std::to_string(m.support_pct) + "% for",
                  trust_colour(m.support_pct));
        p.para("The committees' record: a trust of " + std::to_string(m.record) + "; the dividend " +
                   std::to_string(m.wellbeing) + " of 100" +
                   (m.change == 0 ? std::string() : std::string(m.change > 0 ? ", up " : ", down ") + std::to_string(std::abs(m.change))) +
                   ". The meeting's trust went from " + std::to_string(m.trust_before) + " to " + std::to_string(m.trust) + ".",
               pal::kText, 1);
        p.para(group_thousands(m.voters) + " of the shareholders took part (" + std::to_string(m.turnout_pct) +
                   "% of those of 20 and over); " + group_thousands(m.valid) + " votes counted, from those who passed the "
                   "questionnaire on what was asked (" + std::to_string(m.understood_pct) + "%); " +
                   group_thousands(m.in_favour) + " were for the AI's mandate (" + share(m.in_favour, m.valid) + ").",
               pal::kDim, 1);
        std::string decision = m.dismissed            ? "It dismissed the AI."
                               : m.after > m.before ? std::string("It widened the mandate to ") + civic::mandate_name(m.after) + "."
                               : m.after < m.before ? std::string("It narrowed the mandate to ") + civic::mandate_name(m.after) + "."
                                                    : std::string("It kept the mandate ") + civic::mandate_name(m.after) + ".";
        p.text(decision, m.dismissed || m.after < m.before ? pal::kAlarm : pal::kTeal, 1);
        std::string first, second;
        for (usize k = 0; k < m.weights.size(); ++k) {
            std::string name = sim::measure_name(static_cast<sim::Measure>(k));
            if (!name.empty() && name[0] >= 'A' && name[0] <= 'Z') name[0] = static_cast<char>(name[0] - 'A' + 'a'); // mid-sentence
            if (m.weights[k] == 3) first += (first.empty() ? "" : " and ") + name;
            if (m.weights[k] == 2) second += (second.empty() ? "" : " and ") + name;
        }
        p.para("The term's priorities, where the planet does worst: " + first + " count three times, " + second +
                   " twice.",
               pal::kText, 1);
        if (world.meetings().size() > 1) {
            std::string past;
            const auto& all = world.meetings();
            for (usize k = all.size() > 6 ? all.size() - 6 : 0; k + 1 < all.size(); ++k)
                past += (past.empty() ? "" : "; ") + std::string("term ") + group_thousands(all[k].number) + " " +
                        std::to_string(all[k].support_pct) + "%";
            p.para("Before: " + past, pal::kDim, 1);
        }
    }

    // the shareholders' motions and the emergency powers (the night's N13)
    if (!world.motions().empty() || world.emergency_open()) {
        p.gap();
        p.heading("The shareholders' motions", std::to_string(world.motions().size()) + " tabled", pal::kTeal);
        const auto& ms = world.motions();
        for (usize k = ms.size() > 4 ? ms.size() - 4 : 0; k < ms.size(); ++k) {
            const sim::Motion& m = ms[k];
            p.para("Term " + group_thousands(m.meeting) + ": " + sim::motion_text(m) + ", " + std::to_string(m.support_pct) +
                       "% for it; " + sim::motion_state_name(m.state) +
                       (m.state == sim::MotionState::Open ? ", to be answered by the next meeting" : ""),
                   m.state == sim::MotionState::Open ? pal::kAmber : m.state == sim::MotionState::Ignored ? pal::kAlarm : pal::kDim, 1);
        }
        if (world.emergency_open())
            p.para("An extinction-class threat is known: the AI may act first, under emergency powers, and explain to the "
                   "meeting after (the First Centre's panel, and the world's for a relief city). Each use costs every "
                   "committee 4 of its trust, and the meeting 3 more.",
                   pal::kAlarm, 1);
        else if (world.emergency_uses() > 0)
            p.para("Emergency powers used " + std::to_string(world.emergency_uses()) + " times this term.", pal::kAmber, 1);
    }

    // the committees
    p.gap();
    p.heading("The committees", "their trust, " + std::to_string(trust.mean()) + " on the whole", trust_colour(trust.mean()));
    p.para("Earned by works delivered on time; lost by overruns, withdrawals, proposals they would not have, and people "
           "leaving for want of what keeps them. The more they trust the AI, the sooner they decide.",
           pal::kDim);
    for (u8 c = 0; c < committees.size(); ++c) {
        const i32 t = trust.committee[c];
        p.bar(t / 100.0, std::string(committees[c].name) + "  " + std::to_string(t));
        std::string line;
        for (u8 k = 0; k < teams.size(); ++k)
            if (teams[k].committee == c)
                line += (line.empty() ? "" : "; ") + std::string(teams[k].name) + " (standing " +
                        std::to_string(world.standing()[k]) + ")";
        p.para(line, pal::kDim, 1);
    }

    // the named groups behind the teams, each with its logo (the night's N14)
    p.gap();
    p.heading("The groups behind the teams", std::to_string(teams.size()));
    gen::Tradition tradition = gen::Tradition::English;
    if (earth_ && centre_) {
        const planet::Earth& e = earth_->data();
        tradition = gen::tradition_of(e.countries[e.country[centre_->anchor_index]].code);
    }
    p.para(std::string("Founded where the First Centre is, their names in the manner of ") + gen::tradition_name(tradition) +
               " names.",
           pal::kDim);
    std::vector<gen::Industry> industries;
    for (const auto& t : teams) industries.push_back(static_cast<gen::Industry>(t.committee));
    const std::vector<gen::Logo> logos = gen::distinct_logos(world.seed().child("team-logos"), industries);
    std::vector<std::string> names;
    for (const gen::TeamGroup& group : gen::team_groups(world.seed(), industries, tradition)) names.push_back(group.name);
    const usize rows = (teams.size() + 1) / 2;
    p.canvas(64, static_cast<float>(rows) * 3.2f, [teams, logos, names, s](Rect r, DrawList& d) {
        const float cell_w = r.w / 2, cell_h = r.h / static_cast<float>((teams.size() + 1) / 2);
        const float g8 = DrawList::kGlyph * s;
        for (usize k = 0; k < teams.size(); ++k) {
            const float cx = r.x + static_cast<float>(k % 2) * cell_w, cy = r.y + static_cast<float>(k / 2) * cell_h;
            const float size = cell_h * 0.85f;
            draw_logo(logos[k], cx, cy + (cell_h - size) / 2, size, d);
            d.text(cx + size + g8 * 0.6f, cy + cell_h * 0.18f, teams[k].name, pal::kText, s);
            // the group's name, smaller until it fits its column
            const float room = cell_w - size - g8 * 1.2f;
            float scale = s * 0.75f;
            while (scale > s * 0.5f && DrawList::text_width(names[k], scale) > room) scale *= 0.92f;
            d.text(cx + size + g8 * 0.6f, cy + cell_h * 0.18f + g8 * 1.2f, names[k], pal::kDim, scale);
        }
    });

    p.place(&panel_states_["meeting"], panel_room(w, h));
    const Rect r = p.draw(in, out, x, g * 4.4f, g * 30, w * 0.4f, s, pal::kTeal);
    panels_.push_back(r);
    return r.x + r.w;
}

} // namespace ucbid::ui
