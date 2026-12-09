// civic: proposals (see proposal.hpp).
//
// How the teams read a proposal, so it can be checked:
//
//   - Each team's estimate of the tonnes is the AI's figure, off by a share drawn from the world's seed:
//     within 4% where the walls' rock is measured, 10% where it is inferred, 20% where it is only
//     generated, with the team's own lean (Shallow First reckons heavier, Deep Bore lighter).
//   - Risk: the overall slope against what the weakest rock in the walls stands at (52° in strong rock,
//     47° in medium, 40° in weak, 32° in soft ground), six points a degree past it; more where the rock
//     is less well known.
//   - Deep Bore wants at least 300 m (and counter-proposes 500); Shallow First wants a first stage of no
//     more than 300 m. Every Tonne Used wants no more than 3 billion tonnes a year, or 2 if over a
//     quarter of the spoil has no use; Legacy Stock First no more than 10. Either Excavation team
//     rejects walls with a risk over 50; Shallow First defers anything over 30 until surveyed.
//   - A committee follows the recommendation with the most standing behind it; on a tie, the more
//     cautious one. The proposal is rejected if any committee rejects it, deferred if any defers,
//     approved with conditions if any amends (the deciding teams' counter-proposals become the work's
//     conditions), and otherwise approved.
#include "civic/proposal.hpp"

#include "civic/committees.hpp"
#include "core/random.hpp"
#include "core/text.hpp"

#include <algorithm>
#include <array>
#include <cstdio>

namespace ucbid::civic {

namespace {

enum Team : u8 { DeepBore, ShallowFirst, EveryTonne, LegacyFirst, kTeams };

constexpr std::array<TeamInfo, kTeams> kTeamList{{
    {kExcavation, "deep_bore", "Deep Bore", "depth is shelter: the deeper the city, the safer it is"},
    {kExcavation, "shallow_first", "Shallow First", "cost and heat rise with depth: dig a first stage, and go deeper when the walls have stood"},
    {kMaterials, "every_tonne", "Every Tonne Used", "dig no faster than the spoil can be put to use"},
    {kMaterials, "legacy_first", "Legacy Stock First", "build first from the old cities' stock; the spoil can wait in the yard"},
}};

i32 safe_slope(i32 strength) {
    if (strength >= 150) return 52;
    if (strength >= 80) return 47;
    if (strength >= 20) return 40;
    return 32;
}

std::string gt(i64 tonnes) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%lld.%lld billion t", static_cast<long long>(tonnes / 1'000'000'000),
                  static_cast<long long>(tonnes % 1'000'000'000 / 100'000'000));
    return buf;
}

std::string pace_text(i64 tpy) { return gt(tpy) + " a year"; }

} // namespace

const char* recommendation_name(Recommendation r) {
    switch (r) {
    case Recommendation::Approve: return "approve";
    case Recommendation::Amend: return "amend";
    case Recommendation::Defer: return "defer";
    case Recommendation::Reject: return "reject";
    }
    return "?";
}

const char* stage_name(Stage s) {
    switch (s) {
    case Stage::Assessment: return "in assessment";
    case Stage::Deliberation: return "in deliberation";
    case Stage::Scheduled: return "approved, scheduled";
    case Stage::Construction: return "under construction";
    case Stage::InService: return "in service";
    case Stage::Deferred: return "deferred";
    case Stage::Rejected: return "rejected";
    case Stage::Withdrawn: return "withdrawn";
    }
    return "?";
}

bool stage_open(Stage s) {
    return s == Stage::Assessment || s == Stage::Deliberation || s == Stage::Scheduled || s == Stage::Construction;
}

i64 tonnes_to_depth(const PitFacts& f, i32 depth_m) {
    if (depth_m <= 0 || f.tonnes_by_100m.empty()) return 0;
    const usize k = static_cast<usize>(depth_m / 100);
    if (k >= f.tonnes_by_100m.size()) return f.tonnes_by_100m.back();
    const i64 below = k == 0 ? 0 : f.tonnes_by_100m[k - 1];
    const i64 above = f.tonnes_by_100m[k];
    return below + (above - below) * (depth_m % 100) / 100;
}

std::string pit_to_text(const PitDraft& d, const PitFacts& f) {
    std::string s = "radius=" + std::to_string(d.radius_m) + " depth=" + std::to_string(d.depth_m) +
                    " slope=" + std::to_string(d.overall_deg) + " pace=" + std::to_string(d.pace_tpy) +
                    " tonnes=" + std::to_string(f.tonnes) + " volume=" + std::to_string(f.volume_m3) +
                    " loose=" + std::to_string(f.loose_m3) + " useful=" + std::to_string(f.useful_t) +
                    " placed=" + std::to_string(f.placed_t) + " strength=" + std::to_string(f.strength_mpa) +
                    " soil=" + std::to_string(f.soil_m) + " buildable=" + std::to_string(f.buildable_m) +
                    " knowledge=" + std::to_string(f.knowledge) + " stages=";
    for (usize i = 0; i < f.tonnes_by_100m.size(); ++i) s += (i ? "," : "") + std::to_string(f.tonnes_by_100m[i]);
    return s;
}

bool pit_from_text(std::string_view text, PitDraft& d, PitFacts& f) {
    d = {};
    f = {};
    int seen = 0;
    for (std::string_view word : split_words(text)) {
        const usize eq = word.find('=');
        if (eq == std::string_view::npos) return false;
        const std::string_view key = word.substr(0, eq), value = word.substr(eq + 1);
        if (key == "stages") {
            for (std::string_view part : split(value, ',')) {
                const auto v = parse_i64(part);
                if (!v || *v < 0) return false;
                f.tonnes_by_100m.push_back(*v);
            }
            ++seen;
            continue;
        }
        const auto v = parse_i64(value);
        if (!v) return false;
        auto i32_of = [&](i32& out) {
            if (*v < -2'000'000'000 || *v > 2'000'000'000) return false;
            out = static_cast<i32>(*v);
            return true;
        };
        bool ok = true;
        if (key == "radius") ok = i32_of(d.radius_m);
        else if (key == "depth") ok = i32_of(d.depth_m);
        else if (key == "slope") ok = i32_of(d.overall_deg);
        else if (key == "pace") d.pace_tpy = *v;
        else if (key == "tonnes") f.tonnes = *v;
        else if (key == "volume") f.volume_m3 = *v;
        else if (key == "loose") f.loose_m3 = *v;
        else if (key == "useful") f.useful_t = *v;
        else if (key == "placed") f.placed_t = *v;
        else if (key == "strength") ok = i32_of(f.strength_mpa);
        else if (key == "soil") ok = i32_of(f.soil_m);
        else if (key == "buildable") ok = i32_of(f.buildable_m);
        else if (key == "knowledge") {
            if (*v < 0 || *v > 2) return false;
            f.knowledge = static_cast<u8>(*v);
        } else return false;
        if (!ok) return false;
        ++seen;
    }
    return seen == 14 && d.depth_m > 0 && d.radius_m > 0 && d.pace_tpy > 0 && d.overall_deg > 0;
}

std::span<const TeamInfo> pit_teams() { return kTeamList; }

std::vector<i32> starting_standing(Seed world) {
    std::vector<i32> s(kTeams);
    for (u8 t = 0; t < kTeams; ++t) {
        Rng r(world.child("standing").child(kTeamList[t].id));
        s[t] = static_cast<i32>(r.between(40, 60));
    }
    return s;
}

GameSeconds dig_time(i64 tonnes, i64 pace) {
    if (tonnes <= 0 || pace <= 0) return 0;
    return tonnes / pace * kYear + ((tonnes % pace) * kYear + pace - 1) / pace; // whole seconds, rounded up
}

i64 dug_in(GameSeconds t, i64 pace) {
    if (t <= 0 || pace <= 0) return 0;
    return t / kYear * pace + (t % kYear) * pace / kYear;
}

GameSeconds Proposal::next_time() const {
    switch (stage) {
    case Stage::Assessment: return assessed;
    case Stage::Deliberation: return decided;
    case Stage::Scheduled: return starts;
    case Stage::Construction: return starts + dig_time(target_tonnes - start_tonnes, work.pace_tpy);
    default: return -1;
    }
}

GameSeconds assessment_time(const PitFacts& f) { return 14 * kDay + f.tonnes / 10'000'000'000 * kDay; }

std::vector<Assessment> assess(const Proposal& p, Seed world) {
    const PitDraft& d = p.draft;
    const PitFacts& f = p.facts;
    static constexpr i32 kSpread[3] = {40, 100, 200}; // per mille, by how well the rock is known
    static constexpr i32 kLean[kTeams] = {-20, 30, 10, -10};
    const i32 spread = kSpread[std::min<u8>(f.knowledge, 2)];
    const i32 slope_risk = std::max(5, 10 + (d.overall_deg - safe_slope(f.strength_mpa)) * 6) + f.knowledge * 8;
    const i64 placed_pct = f.tonnes > 0 ? f.placed_t * 100 / f.tonnes : 0;

    std::vector<Assessment> out;
    for (u8 t = 0; t < kTeams; ++t) {
        Assessment a;
        a.team = t;
        Rng r(world.child("assess").child(static_cast<u64>(p.id)).child(kTeamList[t].id));
        const i64 off = r.between(-spread, spread) + kLean[t];
        a.tonnes = f.tonnes * (1000 + off) / 1000;
        a.tonnes_lo = a.tonnes * (1000 - spread) / 1000;
        a.tonnes_hi = a.tonnes * (1000 + spread) / 1000;
        a.years10 = d.pace_tpy > 0 ? static_cast<i32>(std::min<i64>(a.tonnes * 10 / d.pace_tpy, 1'000'000)) : 0;
        a.risk = std::clamp(slope_risk + (t == ShallowFirst ? 5 : t == DeepBore ? -3 : 0) + (d.depth_m > 800 ? 5 : 0), 0, 100);
        auto counter = [&](i32 depth, i64 pace) {
            PitDraft c = d;
            c.depth_m = depth;
            c.pace_tpy = pace;
            a.counter = c;
        };
        switch (t) {
        case DeepBore:
            a.benefit = std::clamp(d.depth_m / 8, 0, 100);
            if (a.risk > 50) {
                a.recommendation = Recommendation::Reject;
                a.reasons.push_back("Walls at " + std::to_string(d.overall_deg) + "\xC2\xB0 in rock of " +
                                    std::to_string(f.strength_mpa) + " MPa will fail; we cannot support it.");
            } else if (d.depth_m < 300) {
                a.recommendation = Recommendation::Amend;
                counter(500, d.pace_tpy);
                a.reasons.push_back("Too shallow to shelter anyone: 500 m at the least.");
            } else {
                a.reasons.push_back("Depth is shelter: " + group_thousands(d.depth_m) + " m of rock between the city and the sky.");
            }
            break;
        case ShallowFirst:
            a.benefit = std::clamp(70 - d.depth_m / 20, 0, 100);
            if (a.risk > 50) {
                a.recommendation = Recommendation::Reject;
                a.reasons.push_back("These walls are too steep for the rock; draw them gentler.");
            } else if (a.risk > 30) {
                a.recommendation = Recommendation::Defer;
                a.reasons.push_back("The rock beneath is not known well enough: survey it first.");
            } else if (d.depth_m > p.from_depth_m + 300) {
                const i32 stage = p.from_depth_m + 300;
                a.recommendation = Recommendation::Amend;
                counter(stage, d.pace_tpy);
                a.reasons.push_back(std::string(p.from_depth_m > 0 ? "The next stage" : "A first stage") + " to " +
                                    group_thousands(stage) + " m: the cost and the heat rise with depth.");
                a.reasons.push_back("Go deeper when the walls have stood.");
            } else {
                a.reasons.push_back("A sound first stage.");
            }
            break;
        case EveryTonne:
            a.benefit = static_cast<i32>(std::clamp<i64>(100 - placed_pct * 2, 0, 100));
            if (placed_pct > 25 && d.pace_tpy > 2'000'000'000) {
                a.recommendation = Recommendation::Amend;
                counter(d.depth_m, 2'000'000'000);
                a.reasons.push_back(std::to_string(placed_pct) + "% of it has no use and must be placed:");
                a.reasons.push_back("no faster than 2 billion t a year until the yard is agreed.");
            } else if (d.pace_tpy > 3'000'000'000) {
                a.recommendation = Recommendation::Amend;
                counter(d.depth_m, 3'000'000'000);
                a.reasons.push_back("No faster than the city can use it: 3 billion t a year");
                a.reasons.push_back("until the terraces take the aggregate.");
            } else {
                a.reasons.push_back("At " + pace_text(d.pace_tpy) + ", every tonne has a use.");
            }
            break;
        default: // LegacyFirst
            a.benefit = 50;
            if (d.pace_tpy > 10'000'000'000) {
                a.recommendation = Recommendation::Amend;
                counter(d.depth_m, 10'000'000'000);
                a.reasons.push_back("The heaps would outrun any yard: 10 billion t a year at most.");
            } else {
                a.reasons.push_back("Build first from the old cities' stock;");
                a.reasons.push_back("the aggregate can wait in the yard.");
            }
            break;
        }
        out.push_back(std::move(a));
    }
    return out;
}

void decide(Proposal& p, const std::vector<i32>& standing) {
    p.verdicts.clear();
    p.conditions.clear();
    p.outcome = Recommendation::Approve;
    p.work = p.draft;
    for (u8 committee : {kExcavation, kMaterials}) {
        i32 weight[4] = {0, 0, 0, 0};
        for (const Assessment& a : p.assessments)
            if (kTeamList[a.team].committee == committee) weight[static_cast<int>(a.recommendation)] += standing[a.team];
        int best = 0;
        for (int r = 1; r < 4; ++r)
            if (weight[r] >= weight[best] && weight[r] > 0) best = r; // a tie goes to the more cautious
        Verdict v;
        v.committee = committee;
        v.recommendation = static_cast<Recommendation>(best);
        i32 top = -1;
        for (const Assessment& a : p.assessments)
            if (kTeamList[a.team].committee == committee && a.recommendation == v.recommendation && standing[a.team] > top)
                top = standing[a.team], v.team = a.team;
        p.verdicts.push_back(v);
        p.outcome = std::max(p.outcome, v.recommendation);
    }
    if (p.outcome == Recommendation::Amend) {
        for (const Verdict& v : p.verdicts) {
            if (v.recommendation != Recommendation::Amend) continue;
            for (const Assessment& a : p.assessments) {
                if (a.team != v.team || !a.counter) continue;
                const std::string who = " (" + std::string(kTeamList[a.team].name) + ", " +
                                        std::string(starting_committees()[v.committee].name) + ")";
                if (a.counter->depth_m != p.work.depth_m) {
                    p.work.depth_m = a.counter->depth_m;
                    p.conditions.push_back((a.counter->depth_m < p.draft.depth_m ? "A first stage to " : "Down to ") +
                                           group_thousands(a.counter->depth_m) + " m" + who);
                }
                if (a.counter->pace_tpy < p.work.pace_tpy) {
                    p.work.pace_tpy = a.counter->pace_tpy;
                    p.conditions.push_back("No faster than " + pace_text(a.counter->pace_tpy) + who);
                }
            }
        }
    }
    switch (p.outcome) {
    case Recommendation::Approve:
    case Recommendation::Amend:
        p.stage = Stage::Scheduled;
        p.starts = p.decided + kMobilisation;
        p.target_tonnes = p.work.depth_m == p.draft.depth_m ? p.facts.tonnes : tonnes_to_depth(p.facts, p.work.depth_m);
        break;
    case Recommendation::Defer: p.stage = Stage::Deferred; break;
    case Recommendation::Reject: p.stage = Stage::Rejected; break;
    }
}

std::vector<u8> settle_standing(const Proposal& p, std::vector<i32>& standing) {
    std::vector<u8> gained;
    for (u8 committee : {kExcavation, kMaterials}) {
        const Assessment* best = nullptr;
        const Assessment* worst = nullptr;
        for (const Assessment& a : p.assessments) {
            if (kTeamList[a.team].committee != committee) continue;
            const i64 err = a.tonnes > p.facts.tonnes ? a.tonnes - p.facts.tonnes : p.facts.tonnes - a.tonnes;
            auto err_of = [&](const Assessment* b) { return b->tonnes > p.facts.tonnes ? b->tonnes - p.facts.tonnes : p.facts.tonnes - b->tonnes; };
            if (!best || err < err_of(best)) best = &a;
            if (!worst || err >= err_of(worst)) worst = &a;
        }
        if (!best || best == worst) continue;
        standing[best->team] = std::min(90, standing[best->team] + 3);
        standing[worst->team] = std::max(10, standing[worst->team] - 3);
        gained.push_back(best->team);
    }
    return gained;
}

} // namespace ucbid::civic
