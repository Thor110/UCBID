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
//   - Old Fleet: the dig's power (works.hpp) against what the site can draw beyond what it already does;
//     too much, and it counter-proposes the fastest pace the grid will carry (to the hundred million
//     tonnes), or defers if the grid cannot carry half a billion tonnes a year. Deep Sink: the dig's heat
//     against what can leave (the camp's cooling, the open pit, the sea loops) beyond the heat already
//     made; too much, and it counter-proposes the pace whose heat can leave, unless the rest would warm
//     the rock round the works by more than 2 degrees a year: then it defers until a heat loop is built.
//   - The other works: each team reckons the bill of materials within 10% (with its lean) and the build
//     time; Deep Sink defers a grid tie while the site already makes three quarters of the heat that can
//     leave it. The rest approve, each in its own words.
//   - A committee follows the recommendation with the most standing behind it; on a tie, the more
//     cautious one. The proposal is rejected if any committee rejects it, deferred if any defers,
//     approved with conditions if any amends (the deciding teams' counter-proposals become the work's
//     conditions), and otherwise approved.
#include "civic/proposal.hpp"

#include "civic/committees.hpp"
#include "civic/sites.hpp"
#include "core/random.hpp"
#include "core/text.hpp"

#include <algorithm>
#include <array>
#include <cstdio>

namespace ucbid::civic {

namespace {

constexpr std::array<TeamInfo, kTeamCount> kTeamList{{
    {kExcavation, "deep_bore", "Deep Bore", "depth is shelter: the deeper the city, the safer it is"},
    {kExcavation, "shallow_first", "Shallow First", "cost and heat rise with depth: dig a first stage, and go deeper when the walls have stood"},
    {kMaterials, "every_tonne", "Every Tonne Used", "dig no faster than the spoil can be put to use"},
    {kMaterials, "legacy_first", "Legacy Stock First", "build first from the old cities' stock; the spoil can wait in the yard"},
    {kEnergy, "old_fleet", "Old Fleet", "run the old plants while their fuel lasts, and build only what they cannot give"},
    {kEnergy, "deep_sink", "Deep Sink", "every watt becomes heat: build where the heat can go before what makes it"},
    {kWater, "aquifer_guard", "Aquifer Guard", "the groundwater is the city's: no boring before the survey, and none through the aquifer"},
    {kWater, "closed_loop", "Closed Loop", "every litre and every breath goes round again: the loops first, then the people"},
    {kHabitat, "light_space", "Light & Space", "the terraces face the open centre: keep the light well open"},
    {kHabitat, "density", "Density", "homes under cover and close together: roof it over, and build more"},
    {kEcology, "rewild", "Rewild", "the surface returns: place the spoil to mend the land, the topsoil kept for it"},
    {kEcology, "work_first", "Work First", "the great work first: the surface can wait for it"},
    {kTransport, "trunk_lines", "Trunk Lines First", "every bore the start of a line round the planet"},
    {kTransport, "local_links", "Local Links First", "join the districts close at hand before the far ones"},
    {kFood, "deep_farms", "Deep Farms", "grow it below, under lights, beside the people who eat it"},
    {kFood, "seed_vault", "Seed Vault", "a year's food in hand, and the seed of everything, before the mouths to feed"},
    {kResearch, "prove_it", "Prove It First", "know before you build: the survey, then the work"},
    {kResearch, "build_to_learn", "Build to Learn", "the works teach more than the boreholes: build, and measure what was built"},
    {kHealth, "daylight", "Daylight", "every home within reach of the sky: light is health"},
    {kHealth, "care_close", "Care Close", "a clinic on every terrace, and no one far from care"},
    {kResilience, "two_of_everything", "Two of Everything", "a second feed, a second loop, a second way out"},
    {kResilience, "watch_the_sky", "Watch the Sky", "the threat watch first: what comes from above comes without warning"},
    {kCulture, "open_record", "Open Record", "every plan explained, so that every vote on it can count"},
    {kCulture, "archive", "Archive", "the record of humanity, kept below with the people"},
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

std::string gw(i64 w) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%lld.%lld GW", static_cast<long long>(w / 1'000'000'000),
                  static_cast<long long>(w % 1'000'000'000 / 100'000'000));
    return buf;
}

std::string kt(i64 t) { return group_thousands(t) + " t"; }

i64 floor_to(i64 v, i64 step) { return v > 0 ? v / step * step : 0; }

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
                    " knowledge=" + std::to_string(f.knowledge) + " uses=";
    for (usize i = 0; i < f.uses_t.size(); ++i) s += (i ? "," : "") + std::to_string(f.uses_t[i]);
    s += " stages=";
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
        if (key == "uses") {
            usize n = 0;
            for (std::string_view part : split(value, ',')) {
                const auto v = parse_i64(part);
                if (!v || *v < 0 || n >= f.uses_t.size()) return false;
                f.uses_t[n++] = *v;
            }
            if (n != f.uses_t.size()) return false;
            ++seen;
            continue;
        }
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
    return seen == 15 && d.depth_m > 0 && d.radius_m > 0 && d.pace_tpy > 0 && d.overall_deg > 0;
}

std::span<const TeamInfo> teams() { return kTeamList; }

std::vector<u8> committees_for(Work w) {
    std::vector<u8> out;
    const auto& on = work_info(w).committees;
    for (u8 c = 0; c < on.size(); ++c)
        if (on[c]) out.push_back(c);
    return out;
}

std::vector<i32> starting_standing(Seed world) {
    std::vector<i32> s(kTeamCount);
    for (u8 t = 0; t < kTeamCount; ++t) {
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
    case Stage::Construction:
        if (kind != Work::Pit) return starts + at.build_time;
        return pace_now > 0 ? pace_from + dig_time(target_tonnes - pace_tonnes, pace_now) : -1;
    default: return -1;
    }
}

GameSeconds assessment_time(const Proposal& p) {
    if (p.kind == Work::Pit) return 14 * kDay + p.facts.tonnes / 10'000'000'000 * kDay;
    if (p.kind == Work::RingLine) return 14 * kDay + p.line.length_m / 100'000 * kDay; // a day every 100 km
    return 14 * kDay + bill_tonnes(p.at.bill) / 100'000 * kDay;
}

namespace {

bool goes_to(Work w, u8 team) { return work_info(w).committees[kTeamList[team].committee]; }

std::vector<Assessment> assess_pit(const Proposal& p, Seed world) {
    const PitDraft& d = p.draft;
    const PitFacts& f = p.facts;
    static constexpr i32 kSpread[3] = {40, 100, 200}; // per mille, by how well the rock is known
    static constexpr i32 kLean[kTeamCount] = {-20, 30, 10, -10, -5, 15, 20, 0, 10, -10, 25, -25, -10, 10,
                                              5, 15, 20, -15, 10, 5, 20, -5, 0, 10};
    const SiteFigures& site = p.site;
    const i32 spread = kSpread[std::min<u8>(f.knowledge, 2)];
    const i32 slope_risk = std::max(5, 10 + (d.overall_deg - safe_slope(f.strength_mpa)) * 6) + f.knowledge * 8;
    const i64 placed_pct = f.tonnes > 0 ? f.placed_t * 100 / f.tonnes : 0;

    std::vector<Assessment> out;
    for (u8 t = 0; t < kTeamCount; ++t) {
        if (!goes_to(p.kind, t)) continue;
        Assessment a;
        a.team = t;
        Rng r(world.child("assess").child(static_cast<u64>(p.id)).child(kTeamList[t].id));
        const i64 off = r.between(-spread, spread) + kLean[t];
        a.tonnes = f.tonnes * (1000 + off) / 1000;
        a.tonnes_lo = a.tonnes * (1000 - spread) / 1000;
        a.tonnes_hi = a.tonnes * (1000 + spread) / 1000;
        a.years10 = d.pace_tpy > 0 ? static_cast<i32>(std::min<i64>(a.tonnes * 10 / d.pace_tpy, 1'000'000)) : 0;
        a.risk = std::clamp(slope_risk + (t == kShallowFirst ? 5 : t == kDeepBore ? -3 : 0) + (d.depth_m > 800 ? 5 : 0), 0, 100);
        auto counter = [&](i32 depth, i64 pace) {
            PitDraft c = d;
            c.depth_m = depth;
            c.pace_tpy = pace;
            a.counter = c;
        };
        switch (t) {
        case kDeepBore:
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
        case kShallowFirst:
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
        case kEveryTonne:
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
        case kLegacyFirst:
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
        case kOldFleet: {
            const i64 spare = site.supply_w - site.demand_w;
            const i64 need = dig_power_w(d.pace_tpy);
            const i64 can = floor_to(pace_for_power(spare), 100'000'000);
            a.benefit = 60;
            a.risk = std::clamp<i32>(static_cast<i32>(need > 0 ? need * 20 / std::max<i64>(spare, 1) : 0), 0, 100);
            if (can < 500'000'000) {
                a.recommendation = Recommendation::Defer;
                a.reasons.push_back("The grid has " + gw(std::max<i64>(spare, 0)) + " to spare: not enough to dig.");
                a.reasons.push_back("Tie the site to more of the old grid first.");
            } else if (need > spare) {
                a.recommendation = Recommendation::Amend;
                counter(d.depth_m, can);
                a.reasons.push_back("Digging at that pace takes " + gw(need) + "; the grid has " + gw(spare) + " to spare.");
                a.reasons.push_back("No faster than " + pace_text(can) + ", or tie in more of the grid.");
            } else {
                a.reasons.push_back("The old fleet can carry it: " + gw(need) + " of the " + gw(spare) + " to spare.");
                if (site.uranium_t > 0 && site.demand_w + need > 0) {
                    const i64 years = site.uranium_t * 1'000'000'000 / ((site.demand_w + need) * kUraniumTonnesPerGWYear);
                    a.reasons.push_back("Its fuel would last " + group_thousands(years) + " years at that draw.");
                }
            }
            break;
        }
        case kDeepSink: {
            const i64 cooling = site.rejection_w + (site.pit_open ? 0 : pit_cooling_w(site.where, d.radius_m));
            const i64 room = cooling - site.heat_w;
            const i64 heat = dig_heat_w(d.pace_tpy);
            const i64 warming = rock_warming_mk_per_year(heat - room);
            a.benefit = 40;
            a.risk = static_cast<i32>(std::clamp<i64>(warming / 50, 0, 100));
            if (heat <= room) {
                a.reasons.push_back("Its " + gw(heat) + " of heat can leave: the site sheds " + gw(cooling) + ".");
            } else if (warming > 2000 || floor_to(pace_for_heat(room), 100'000'000) < 500'000'000) {
                a.recommendation = Recommendation::Defer;
                a.reasons.push_back(gw(heat - std::max<i64>(room, 0)) + " more heat than can leave: the rock would warm " +
                                    std::to_string(warming / 1000) + "." + std::to_string(warming % 1000 / 100) + " degrees a year.");
                a.reasons.push_back("Build a heat loop to the sea first.");
            } else {
                const i64 can = floor_to(pace_for_heat(room), 100'000'000);
                a.recommendation = Recommendation::Amend;
                counter(d.depth_m, can);
                a.reasons.push_back("Every watt becomes heat, and " + gw(room) + " can leave:");
                a.reasons.push_back("no faster than " + pace_text(can) + " until the sea takes the rest.");
            }
            break;
        }
        case kAquiferGuard:
            a.benefit = 30;
            if (!site.surveyed) {
                a.recommendation = Recommendation::Amend;
                a.first = Work::Survey;
                a.risk = std::min(100, a.risk + 20);
                a.reasons.push_back("No boring under the aquifer before the survey is done:");
                a.reasons.push_back("approve it, and blast when the survey has mapped the water.");
            } else {
                a.reasons.push_back("The survey has mapped the water: dewater the pit, and keep the aquifer whole.");
            }
            break;
        case kClosedLoop:
            a.benefit = 50;
            a.reasons.push_back("The pit's water is pumped, cleaned and used again: the loop starts with the first blast.");
            break;
        case kRewild:
            a.benefit = 20;
            if (p.from_depth_m > 0 && site.placings == 0 && site.unplaced_t > 1'000'000'000) {
                a.recommendation = Recommendation::Defer;
                a.reasons.push_back(gt(site.unplaced_t) + " of fill and waste lie in the yard, placed nowhere.");
                a.reasons.push_back("Place what is dug before digging more.");
            } else if (f.placed_t > 0) {
                a.reasons.push_back(gt(f.placed_t) + " to place: a landform on the worked ground, under the pit's own topsoil.");
            } else {
                a.reasons.push_back("Keep the topsoil: the land the spoil makes will need it.");
            }
            break;
        case kWorkFirst:
            a.benefit = 80;
            a.reasons.push_back("Dig: the city is in the hole.");
            break;
        case kTwoOfEverything:
            a.benefit = std::clamp(d.depth_m / 10, 0, 100);
            a.reasons.push_back(d.depth_m >= 300 ? "Deep enough to be a refuge: and the pit's floor the start of a second way out."
                                                 : "A refuge must be deeper than this; but every refuge starts with a hole.");
            break;
        case kWatchTheSky:
            a.benefit = std::clamp(d.depth_m / 6, 0, 100);
            a.reasons.push_back("An open pit is open to the sky: roof it, in time, against what falls.");
            break;
        default: break;
        }
        out.push_back(std::move(a));
    }
    return out;
}

// A ring line (step 11), as each team sees it.
std::string km(i64 m) { return group_thousands((m + 500) / 1000) + " km"; }

void line_case(Assessment& a, const Proposal& p) {
    const LineFacts& f = p.line;
    auto say = [&](std::string line) { a.reasons.push_back(std::move(line)); };
    const i64 sea_years = f.longest_sea_m / (2 * kBoreMPerYear);
    a.risk = std::clamp<i32>(10 + static_cast<i32>(f.longest_sea_m / 50'000) + (f.deepest_m < -3000 ? 10 : 0), 0, 90);
    a.benefit = 60;
    switch (a.team) {
    case kDeepBore:
        if (f.sea_m > 0) say("Under the sea floor it runs " + group_thousands(-f.deepest_m) + " m down at its deepest: bore it deeper still, where the rock is whole.");
        else say("Bore it a hundred metres down or more, under the weathered ground.");
        break;
    case kShallowFirst:
        if (f.longest_sea_m > 500'000) {
            a.recommendation = Recommendation::Defer;
            say(km(f.longest_sea_m) + " under the sea, bored from the shores alone: " + group_thousands(sea_years) + " years.");
            say("Build the lines over land first.");
        } else {
            say("Shafts every 50 km: every one a way in, and a way out.");
        }
        break;
    case kTrunkLines:
        a.benefit = 95;
        say(km(f.length_m) + " of the ring itself: the line round the planet, a station at a time.");
        break;
    case kLocalLinks:
        if (f.stops == 0) {
            a.benefit = 25;
            say("No one lives along it to use it: a line for later.");
        } else {
            a.benefit = 70;
            say(group_thousands(f.stops) + " station" + (f.stops > 1 ? "s" : "") + " along it: the places it passes will use it every day.");
        }
        break;
    case kOldFleet: say("Its linear motors draw on the old grids along the way, not on the First Centre's."); break;
    case kDeepSink: say("The boring's heat stays in the rock along the line, far from the First Centre."); break;
    case kEveryTonne:
        say(gt(f.length_m * kLineSpoilTPerM) + " of spoil, placed along the line: line the bores with it where it will serve.");
        break;
    case kLegacyFirst:
        say(kt(p.at.bill[index(Material::Steel)]) + " of steel: the old cities along its way hold it.");
        break;
    case kRewild:
        a.benefit = 60;
        say("Shafts and portals are all it leaves on the surface: the land above stays wild.");
        break;
    case kWorkFirst: say("The rings are the great work's frame: build it."); break;
    case kTwoOfEverything:
        a.benefit = 85;
        say("Every station it reaches is a second way out for the First Centre, and a refuge on the way.");
        break;
    case kWatchTheSky:
        a.benefit = 75;
        say("Deep enough that an impact's shock passes over it: the line outlasts what falls on the land above.");
        break;
    case kOpenRecord:
        a.benefit = 70;
        say("The people along it must know why it is coming: the plan explained, district by district.");
        break;
    case kArchive:
        a.benefit = 65;
        say("A copy of the record at every station it reaches, so that no one place holds all of it.");
        break;
    default: break;
    }
}

// A deep geothermal plant (step 14), as each team sees it.
void geothermal_case(Assessment& a, const Proposal& p) {
    const SiteFigures& site = p.site;
    auto say = [&](std::string line) { a.reasons.push_back(std::move(line)); };
    a.risk = 15 + p.facts.knowledge * 8;
    a.benefit = 70;
    switch (a.team) {
    case kDeepBore: a.benefit = 85; say("Wells 5 km down, into rock at 150 degrees and more: depth is power too."); break;
    case kShallowFirst: say("The deepest wells are the dearest: drill one pair, and measure the rock before the rest."); break;
    case kOldFleet:
        if (site.uranium_t > 0 && site.demand_w > 0) {
            const i64 years = site.uranium_t * 1'000'000'000 / (site.demand_w * kUraniumTonnesPerGWYear);
            say("The old plants have fuel for " + group_thousands(years) + " years at the site's draw:");
            say("build our own before they stop, not after.");
        } else {
            say("The old plants cannot run for ever: this can.");
        }
        a.benefit = 85;
        break;
    case kDeepSink: say("Its own towers carry its waste heat away: the site takes only the heat of what its power is used for."); break;
    case kAquiferGuard:
        if (!site.surveyed) {
            a.recommendation = Recommendation::Amend;
            a.first = Work::Survey;
            say("No deep wells through the aquifer before the survey has mapped it:");
            say("approve it, and drill when the survey is done.");
        } else {
            say("Cased through the aquifer, and the hot water kept from it.");
        }
        break;
    case kClosedLoop: say("The water goes down one well and comes back up another: a loop like any other."); break;
    case kProveIt: say("Measure the rock's heat at every metre of the first well, and publish it."); break;
    case kBuildToLearn: a.benefit = 80; say("The first plant is the experiment the rest are built on."); break;
    case kTwoOfEverything: a.benefit = 90; say("A second feed, and the one no one else can cut: our own."); break;
    case kWatchTheSky: a.benefit = 85; say("Below the reach of what falls: power that outlasts the surface grids."); break;
    default: break;
    }
}

// A fission or fusion plant (the night's N6).
void reactor_case(Assessment& a, const Proposal& p) {
    const SiteFigures& site = p.site;
    const bool fusion = p.kind == Work::Fusion;
    auto say = [&](std::string line) { a.reasons.push_back(std::move(line)); };
    a.risk = (fusion ? 30 : 20) + p.facts.knowledge * 6;
    a.benefit = 70;
    switch (a.team) {
    case kDeepBore: say(fusion ? "In a cavern, deep: if its walls fail, the rock holds what they held." : "A reactor in a cavern 300 m down: the rock is its containment."); a.benefit = 80; break;
    case kShallowFirst: say("A cavern for a reactor is a cavern for nothing else: dig it once, and right."); break;
    case kOldFleet:
        if (!fusion && site.uranium_t > 0) say("New reactors on the old fuel: build them, and they burn what the old plants would have.");
        else say("When the old plants stop, something must take their load.");
        a.benefit = 80;
        break;
    case kDeepSink: say("A gigawatt of power is two of heat: the sea loops or the rock must carry it."); break;
    case kAquiferGuard: say("Its cooling water kept from the aquifer, and watched."); break;
    case kClosedLoop: say(fusion ? "Its tritium kept in its own loop, and counted to the gram." : "Its spent fuel kept, and its plutonium counted: a loop like any other."); break;
    case kProveIt: say(fusion ? "Run it a year at half power before it carries anyone." : "Publish its every reading, as the old fleet's were."); break;
    case kBuildToLearn: a.benefit = 85; say(fusion ? "The first fusion plant to carry a city: the experiment of the age." : "Build one, run it, then build the rest."); break;
    case kTwoOfEverything: a.benefit = 85; say("Another feed of our own, beside the deep rock's."); break;
    case kWatchTheSky: a.benefit = 80; say("Power under the rock, that no storm and no impact can cut."); break;
    case kCareClose: say("The people near it trained, and the medicine for an accident stored beside it."); break;
    case kOpenRecord: say("Every dose to every worker, in the open record."); break;
    case kArchive: say(fusion ? "Its designs kept for whoever comes after." : "Where the spent fuel lies, written down for a hundred thousand years."); break;
    case kSeedVault: say("Nothing of the farms near its cooling water."); break;
    case kDaylight: say("No one need live within sight of it: the cavern is far from the homes."); break;
    case kEveryTonne: say("Its cavern's rock to the yard, and used: a reactor's cavern is a million tonnes."); break;
    case kLegacyFirst: say("Its steel from the old cities' plants, cut up and melted down."); break;
    default: say("It is power the First Centre will need."); break;
    }
}

// A mine and its mill (the night's N10).
void mine_case(Assessment& a, const Proposal& p) {
    auto say = [&](std::string line) { a.reasons.push_back(std::move(line)); };
    a.risk = 15 + p.facts.knowledge * 6;
    a.benefit = 65;
    switch (a.team) {
    case kDeepBore: say("Mine it from below, by shafts from the First Centre's own floor: no scar on the surface."); break;
    case kShallowFirst: say("The shallowest of the ore first: the cheapest tonne is the nearest."); break;
    case kOldFleet: say("Ten million tonnes of ore a year is hundreds of megawatts: count it before the dig's."); break;
    case kDeepSink: say("The smelters' heat is the mine's biggest: carry it to the sea or the towers."); break;
    case kAquiferGuard: say("No workings through the aquifer; the tailings kept dry and sealed."); break;
    case kClosedLoop: say("Its water round again, and its tailings back where the ore came from."); break;
    case kEveryTonne: a.benefit = 85; say("Every renewal loses metal: only the rock can make it good. This is the loop closed."); break;
    case kLegacyFirst: say("The old cities' stock first, while it lasts; then this."); break;
    case kRewild: say("Underground, and the tailings back in the ground: the land above left alone."); break;
    case kWorkFirst: a.benefit = 80; say("The works need metal for as long as there are works: start now."); break;
    case kTwoOfEverything: say("A second source of every metal, beside the old cities' stock."); break;
    case kWatchTheSky: say("Metal from below the reach of what falls."); break;
    default: say("The works will need its metal."); break;
    }
}

// A relief city (the night's N11).
void relief_case(Assessment& a, const Proposal& p) {
    auto say = [&](std::string line) { a.reasons.push_back(std::move(line)); };
    (void)p;
    a.risk = 10;
    a.benefit = 75;
    switch (a.team) {
    case kLightSpace: say("Low and open, every home with its window: people will stay where they can see the sky."); break;
    case kDensity: a.benefit = 85; say("A million under cover in three years: prefabricated, close together, quick."); break;
    case kAquiferGuard: say("Its wells away from the coast's salt, and its waste kept out of the groundwater."); break;
    case kClosedLoop: say("Its water and its waste on loops of their own from the first day."); break;
    case kDeepFarms: say("Its food grown beside it, not shipped in from the coasts it is leaving."); break;
    case kSeedVault: a.benefit = 80; say("A year's food stored before the first people come."); break;
    case kDaylight: say("Somewhere to live in the sun while the deep homes are dug."); break;
    case kCareClose: a.benefit = 85; say("A clinic for every street, and the relief centre's first aid trained in the first year."); break;
    case kTwoOfEverything: a.benefit = 90; say("High ground is the second home: the coasts will not all hold."); break;
    case kWatchTheSky: say("Away from the sea's reach, and ready to take people when a warning comes."); break;
    case kOpenRecord: a.benefit = 85; say("Invite, never order; and tell them honestly what is coming: then they will come."); break;
    case kArchive: say("Every family's records brought with them, and kept."); break;
    default: say("Somewhere safe to go while the underground opens."); break;
    }
}

// The far end-game's works (roadmap 16, DESIGN.md §15): what the teams say of the space programme.
void space_case(Assessment& a, const Proposal& p) {
    auto say = [&](std::string line) { a.reasons.push_back(std::move(line)); };
    a.benefit = 60;
    switch (p.kind) {
    case Work::Accelerator:
        a.risk = 35;
        switch (a.team) {
        case kWatchTheSky: a.risk = 50; say("It can throw a payload with no engine to see: every launch on the open record, and its paths cleared with the other stations'."); break;
        case kTwoOfEverything: a.benefit = 75; say("A way off the planet is the last second home."); break;
        case kProveIt: say("Throw test masses for years before anything that matters."); break;
        case kBuildToLearn: a.benefit = 80; say("Build it and launch: the asteroids cannot be reached from the drawing board."); break;
        case kOpenRecord: say("Every launch announced to the shareholders before it goes, and what it carried after."); break;
        case kEveryTonne: say("Its ramp is the spoil heap: the yard's rock made into the mountain it climbs."); break;
        case kTrunkLines: say("Its power from the trunk lines, not from the homes'."); break;
        default: say("The first step off the Earth."); break;
        }
        break;
    case Work::FlywheelHall:
        a.risk = 30;
        switch (a.team) {
        case kDeepBore: a.benefit = 75; say("A wheel two kilometres across wants the soundest rock there is, and deep."); break;
        case kShallowFirst: say("The biggest cavern ever dug: prove the span in smaller halls first."); break;
        case kProveIt: say("The OLAP papers' arithmetic is right; spin it slowly a decade before it steers anything."); break;
        case kWatchTheSky: say("A wheel's energy is a bomb's if it fails: the hall far from the homes."); break;
        case kOldFleet: say("Flywheels store power today; this one stores it too, between the steering."); break;
        case kArchive: say("The Founder's papers asked for it: write down what it does, and what it does not."); break;
        default: say("The steering wheel: it turns the Earth's face, not its path."); break;
        }
        break;
    case Work::Asteroid:
        a.risk = 60;
        switch (a.team) {
        case kWatchTheSky: a.risk = 80; say("A body of extinction class, sent past us every 7,700 years for ever: one error ends everything."); break;
        case kTwoOfEverything: say("Two crews on it, and two of every engine: it must never be without a hand on it."); break;
        case kProveIt: a.benefit = 70; say("Gravity assists are known physics; the scale is not. Steer a small one first."); break;
        case kBuildToLearn: a.benefit = 85; say("Without it the Sun wins: begin, and learn on the way."); break;
        case kCareClose: say("Its crews live there for generations: their care goes with them."); break;
        case kOpenRecord: say("Every pass, and every near miss, on the open record."); break;
        case kClosedLoop: say("Its own rock is its propellant: nothing brought up from the Earth that need not be."); break;
        default: say("Jupiter's energy, given to the Earth a pass at a time."); break;
        }
        break;
    case Work::ColonyShip:
        a.risk = 70;
        switch (a.team) {
        case kOpenRecord: a.risk = 80; say("Who goes, and who stays: chosen in the open, or not at all."); break;
        case kCareClose: say("Ten thousand people for a thousand years: a hospital and a school that never stop."); break;
        case kSeedVault: a.benefit = 80; say("Every seed and every strain aboard: a second vault, going somewhere."); break;
        case kDeepFarms: say("Its farms must feed it for millennia: the deep farms' methods, smaller."); break;
        case kTwoOfEverything: a.benefit = 85; say("Humanity in two places, one of them not here."); break;
        case kArchive: say("All we know aboard: whoever arrives must not start again."); break;
        case kDaylight: say("Thousands of years without a sun: light it like a day."); break;
        default: say("A few go to the stars; the rest are left here, and they will judge it."); break;
        }
        break;
    default: break;
    }
}

std::vector<Assessment> assess_work(const Proposal& p, Seed world) {
    static constexpr i32 kLean[kTeamCount] = {-30, 40, 20, -20, -10, 30, 30, 10, 20, -20, 30, -30, -20, 20,
                                              10, 30, 30, -20, 20, 10, 30, -10, 0, 20};
    const Work kind = p.kind;
    const SiteFigures& site = p.site;
    const SiteInfo& where = site.where;
    const i64 bill = bill_tonnes(p.at.bill);
    const i64 aggregate = p.at.bill[index(Material::Aggregate)];
    const i64 compost = p.at.bill[index(Material::Compost)];
    std::vector<Assessment> out;
    for (u8 t = 0; t < kTeamCount; ++t) {
        if (!goes_to(kind, t)) continue;
        Assessment a;
        a.team = t;
        Rng r(world.child("assess").child(static_cast<u64>(p.id)).child(kTeamList[t].id));
        const i64 off = r.between(-100, 100) + kLean[t];
        a.tonnes = bill * (1000 + off) / 1000;
        a.tonnes_lo = a.tonnes * 900 / 1000;
        a.tonnes_hi = a.tonnes * 1100 / 1000;
        a.years10 = static_cast<i32>(p.at.build_time * 10 / kYear);
        a.risk = 10 + p.facts.knowledge * 8;
        a.benefit = 60;
        auto say = [&](std::string line) { a.reasons.push_back(std::move(line)); };
        auto defer = [&](std::string line) {
            a.recommendation = Recommendation::Defer;
            say(std::move(line));
        };
        if (kind == Work::RingLine) {
            line_case(a, p);
            out.push_back(std::move(a));
            continue;
        }
        if (kind == Work::Geothermal) {
            geothermal_case(a, p);
            out.push_back(std::move(a));
            continue;
        }
        if (kind == Work::TrainingCentre) {
            switch (t) {
            case kProveIt: say("Train the surveyors and the engineers first: they decide what the rest build."); break;
            case kBuildToLearn: a.benefit = 80; say("Train on the works themselves: every crew teaches the next."); break;
            case kCareClose: a.benefit = 80; say("Nurses and first aiders before anything: every crew needs them."); break;
            case kDaylight: say("Classrooms with windows: people learn better in the light."); break;
            case kOpenRecord: a.benefit = 85; say("Everyone towards what they are best at, and told why."); break;
            case kArchive: say("The old world's skills written down as they are taught, before they are lost."); break;
            case kLightSpace: case kDensity: say("Its people housed beside it, close to the works they will join."); break;
            default: say("Skilled crews are what the works lack longest."); break;
            }
            out.push_back(std::move(a));
            continue;
        }
        if (kind == Work::ReliefCity) {
            relief_case(a, p);
            out.push_back(std::move(a));
            continue;
        }
        if (kind == Work::Mine) {
            mine_case(a, p);
            out.push_back(std::move(a));
            continue;
        }
        if (kind == Work::Accelerator || kind == Work::FlywheelHall || kind == Work::Asteroid || kind == Work::ColonyShip) {
            space_case(a, p);
            out.push_back(std::move(a));
            continue;
        }
        if (kind == Work::Fission || kind == Work::Fusion) {
            reactor_case(a, p);
            out.push_back(std::move(a));
            continue;
        }
        switch (t) {
        case kDeepBore:
            if (kind == Work::SeaLoop || kind == Work::Tunnel) say("Bore it deep, where the rock is whole.");
            else if (kind == Work::Survey) say("Survey to the deepest level we will dig to, not just the first.");
            else if (kind == Work::Roof) say("A roof is shelter too; but the rock is better shelter than glass.");
            else say("The deeper terraces will be the safer ones.");
            break;
        case kShallowFirst:
            if (kind == Work::SeaLoop) say("Keep the tunnel near the surface and the shore: the cost and the heat rise with depth.");
            else if (kind == Work::Survey) { a.benefit = 90; say("Know the rock before the first blast: survey first."); }
            else if (kind == Work::Tunnel) say("A short bore, at the floor's level: nothing deeper yet.");
            else if (kind == Work::Roof) say("Roof a stage at a time, and watch how the walls take its weight.");
            else say("Fit out the upper benches first: the walls there have stood longest.");
            break;
        case kOldFleet:
            if (kind == Work::GridTie) {
                const i64 after = site.demand_w > 0 ? site.demand_w : kGridTieW;
                say("The old plants have the fuel: " + kt(site.uranium_t) + " of uranium,");
                say(group_thousands(site.uranium_t * 1'000'000'000 / (after * kUraniumTonnesPerGWYear)) + " years at the site's draw.");
            } else if (kind == Work::Waterworks || kind == Work::AirPlant) {
                const i64 w = kind == Work::AirPlant ? kAirWPerPerson : water_w_per_person(where);
                say("It takes " + gw(w * kServedPerPlant) + " at full use; the grid has " +
                    gw(std::max<i64>(site.supply_w - site.demand_w, 0)) + " to spare.");
            } else if (kind == Work::Tunnel) {
                say("The maglev link draws little: the old grid carries it.");
            } else {
                say("Every watt that leaves as heat is a watt the grid can give.");
            }
            break;
        case kDeepSink:
            if (kind == Work::GridTie && site.heat_w * 4 > site.rejection_w * 3) {
                defer("The site already makes " + gw(site.heat_w) + " of heat, and " + gw(site.rejection_w) + " can leave:");
                say("more power is more heat. A heat loop to the sea first.");
            } else if (kind == Work::GridTie) {
                say(gw(site.rejection_w - site.heat_w) + " more heat can leave: there is room for more power.");
            } else if (kind == Work::Roof) {
                const i64 lost = site.pit_open ? pit_cooling_w(where, 5000) / kRoofStages : 0;
                if (site.heat_w > site.rejection_w - lost) {
                    defer("A roof stage shuts in " + gw(lost) + " of the pit's cooling, and the site makes " + gw(site.heat_w) + ":");
                    say("the rock would take the rest. More heat loops to the sea first.");
                } else {
                    say("It shuts in " + gw(lost) + " of the pit's cooling; " + gw(site.rejection_w - lost) + " can still leave.");
                }
            } else if (kind == Work::SeaLoop) {
                a.benefit = 90;
                say("The deep water is the sink: build it before anything that makes heat.");
                if (where.coast_km > 100) say("Even " + group_thousands(where.coast_km) + " km away.");
            } else {
                say("Every watt it takes becomes heat: " + gw(site.rejection_w - site.heat_w) + " more can leave.");
            }
            break;
        case kEveryTonne:
            if (kind == Work::Recycling || kind == Work::CompostPrinter) {
                a.benefit = 90;
                say(kind == Work::Recycling ? "Nothing should be thrown away." : "The jars are the farms' soil.");
            } else if (kind == Work::Placing) {
                a.benefit = 70;
                say("Place only what has no use: the aggregate and the road base stay in the yard.");
            } else if (aggregate > 0 && site.yard_aggregate_t >= aggregate) {
                say("Its " + kt(aggregate) + " of aggregate can come from the yard: the pit's own rock.");
            } else if (aggregate > 0) {
                say(kt(aggregate) + " of aggregate: more than the yard holds;");
                say("the rest from the old cities' concrete.");
            } else {
                say("Every tonne of it has a use.");
            }
            if (compost > 0) say("Its farms need " + kt(compost) + " of compost: the printers' work.");
            break;
        case kLegacyFirst:
            if (kind == Work::Recycling) say("The old cities' scrap will need sorting too.");
            else if (kind == Work::Placing) say("Keep the fill: the old cities' foundations will want it.");
            else say("The old cities hold its steel and copper: draw on them.");
            break;
        case kAquiferGuard:
            if (kind == Work::Survey) {
                a.benefit = 95;
                say("Map the water before anything else is bored.");
            } else if (kind == Work::Tunnel && !site.surveyed) {
                a.recommendation = Recommendation::Amend;
                a.first = Work::Survey;
                say("No boring under the aquifer before the survey is done.");
            } else if (kind == Work::Waterworks) {
                say(std::string("The site's water: ") + water_name(where.water) + ". Draw no more than the aquifer refills.");
            } else if (kind == Work::Terraces) {
                say("Terraces hold rain: let it soak back into the ground.");
            } else {
                say("Keep it clear of the water table.");
            }
            break;
        case kClosedLoop:
            if (kind == Work::Waterworks || kind == Work::AirPlant) {
                a.benefit = 95;
                say(kind == Work::Waterworks ? "Every litre cleaned and used again: the first loop." : "Every breath cleaned: no one lives below the rim without it.");
            } else if (kind == Work::Terraces && site.life < 2) {
                say("Homes first, then the loops? No one moves in before the waterworks and the air plant.");
            } else if (kind == Work::Tunnel) {
                say("Air shafts along it, and its own ventilation.");
            } else {
                say("It adds to the loops, not just to the stock.");
            }
            break;
        case kLightSpace:
            if (kind == Work::Roof && site.terraces < 2) {
                defer("Roof over the light well before anyone lives in it? The terraces first.");
            } else if (kind == Work::Roof && site.roofs >= 2) {
                a.recommendation = Recommendation::Reject;
                say("Half of it roofed is enough: keep the light well open.");
            } else if (kind == Work::Roof) {
                say("A stage of roof, and the rest open to the sky: both.");
            } else if (kind == Work::Terraces) {
                a.benefit = 90;
                say("Homes on the terraces, facing the open centre: the light every day.");
            } else {
                say("Keep its vents off the terraces.");
            }
            break;
        case kDensity:
            if (kind == Work::Roof) {
                a.benefit = 90;
                say("Under cover, 25,000 more homes, close together.");
            } else if (kind == Work::Terraces) {
                say("25,000 is too few for a terrace: build them closer.");
            } else {
                say("More people, closer together, need it more.");
            }
            break;
        case kRewild:
            if (kind == Work::Placing) {
                a.benefit = 95;
                say("A landform, not a heap: shaped, under the topsoil, and grown over.");
            } else if (kind == Work::Roof) {
                say("A roof keeps the dust and the noise in: the surface round it can recover.");
            } else if (kind == Work::SeaLoop) {
                say("Mind the shallows where the pipes go out.");
            } else {
                say("Leave the surface no worse than it was.");
            }
            break;
        case kWorkFirst: say("It serves the great work: build it."); break;
        case kTrunkLines:
            a.benefit = 80;
            say("Bore it on the line the rings will take: the first metres of the maglev round the planet.");
            break;
        case kLocalLinks:
            a.benefit = 85;
            say("The next district first: a short link people will use every day.");
            break;
        case kDeepFarms:
            if (kind == Work::Terraces) { a.benefit = 90; say("Farms on every terrace, under the open sky while it lasts, under lights after."); }
            else if (kind == Work::CompostPrinter) { a.benefit = 85; say("Soil for the farms, from what the people throw away."); }
            else say("Grow it below, beside the people who eat it.");
            break;
        case kSeedVault:
            if (kind == Work::CompostPrinter) { a.benefit = 90; say("Compost in the store before the first harvest is needed."); }
            else if (kind == Work::Terraces) say("A year's food in store for its 25,000 before they move in, and the seed bank below.");
            else say("Keep a store of everything it grows.");
            break;
        case kProveIt:
            if (kind == Work::Survey) { a.benefit = 95; say("Boreholes, seismic lines, pumping tests: every later estimate rests on it."); }
            else if (kind == Work::SeaLoop) say("Measure the deep water's warming from the first day the loop runs.");
            else say("Measure it as it is built, and publish what is measured.");
            break;
        case kBuildToLearn:
            if (kind == Work::Survey) say("Survey, by all means; the first bench will teach us more.");
            else if (kind == Work::SeaLoop) { a.benefit = 75; say("The first loop is the experiment the rest are built on."); }
            else say("Build it, and learn from it.");
            break;
        case kDaylight:
            if (kind == Work::Roof) {
                a.benefit = site.roofs >= 1 ? 30 : 50;
                say(site.roofs >= 1 ? "Every stage roofed is less sky for the terraces: light it from above, through the glass."
                                    : "Glass, not concrete: the light must reach the terraces beneath it.");
            } else if (kind == Work::Terraces) { a.benefit = 85; say("Homes facing the open centre: the sky every day."); }
            else say("Light every room it serves.");
            break;
        case kCareClose:
            if (kind == Work::Terraces) { a.benefit = 80; say("A clinic on the terrace, and care for every age within a walk."); }
            else if (kind == Work::Waterworks || kind == Work::AirPlant) { a.benefit = 85; say("Clean water and clean air: the first medicine."); }
            else say("Care within reach of everyone it serves.");
            break;
        case kTwoOfEverything:
            if (kind == Work::GridTie) { a.benefit = 85; say("A second feed: no one line between the First Centre and the dark."); }
            else if (kind == Work::Tunnel) { a.benefit = 90; say("A second way out of the pit, and the first to another refuge."); }
            else say("And a second, in time.");
            break;
        case kWatchTheSky:
            if (kind == Work::Tunnel) { a.benefit = 80; say("Below the reach of what falls: a way out that the sky cannot close."); }
            else if (kind == Work::GridTie) say("The old grid runs over the surface: it will be the first thing an impact takes.");
            else say("Keep the threat watch's stations fed from it.");
            break;
        case kOpenRecord:
            if (kind == Work::Terraces) { a.benefit = 75; say("A school on every terrace: the people who understand the plan can vote on it."); }
            else say("Explain it before it is built.");
            break;
        case kArchive:
            if (kind == Work::Terraces) say("A reading room on every terrace, and the record kept below with the people.");
            else say("Keep the record of it.");
            break;
        default: break;
        }
        out.push_back(std::move(a));
    }
    return out;
}

} // namespace

std::vector<Assessment> assess(const Proposal& p, Seed world) {
    return p.kind == Work::Pit ? assess_pit(p, world) : assess_work(p, world);
}

void decide(Proposal& p, const std::vector<i32>& standing) {
    p.verdicts.clear();
    p.conditions.clear();
    p.outcome = Recommendation::Approve;
    p.work = p.draft;
    p.waits_for = Work::Count;
    for (u8 committee : committees_for(p.kind)) {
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
                if (a.team != v.team) continue;
                if (a.first != Work::Count) {
                    p.waits_for = a.first;
                    p.conditions.push_back("Not before " + std::string(work_info(a.first).name) + " is in service (" +
                                           std::string(kTeamList[a.team].name) + ", " +
                                           std::string(starting_committees()[v.committee].name) + ")");
                }
                if (!a.counter) continue;
                const std::string who = " (" + std::string(kTeamList[a.team].name) + ", " +
                                        std::string(starting_committees()[v.committee].name) + ")";
                // a counter carries only what it changes from the draft: a pace counter keeps the
                // draft's depth, and must not undo another committee's depth condition
                if (a.counter->depth_m != p.draft.depth_m) {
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
        if (p.kind == Work::Pit)
            p.target_tonnes = p.work.depth_m == p.draft.depth_m ? p.facts.tonnes : tonnes_to_depth(p.facts, p.work.depth_m);
        break;
    case Recommendation::Defer: p.stage = Stage::Deferred; break;
    case Recommendation::Reject: p.stage = Stage::Rejected; break;
    }
}

i64 actual_tonnes(const Proposal& p) { return p.kind == Work::Pit ? p.facts.tonnes : bill_tonnes(p.at.bill); }

std::vector<u8> settle_standing(const Proposal& p, std::vector<i32>& standing) {
    std::vector<u8> gained;
    const i64 truth = actual_tonnes(p);
    for (u8 committee : committees_for(p.kind)) {
        const Assessment* best = nullptr;
        const Assessment* worst = nullptr;
        for (const Assessment& a : p.assessments) {
            if (kTeamList[a.team].committee != committee) continue;
            const i64 err = a.tonnes > truth ? a.tonnes - truth : truth - a.tonnes;
            auto err_of = [&](const Assessment* b) { return b->tonnes > truth ? b->tonnes - truth : truth - b->tonnes; };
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
