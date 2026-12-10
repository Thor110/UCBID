#include "sim/labour.hpp"

#include "core/fixed.hpp"

#include <algorithm>

namespace ucbid::sim {

using civic::Work;

const char* skill_name(Skill s) {
    switch (s) {
    case Skill::Excavation: return "excavation";
    case Skill::Construction: return "construction";
    case Skill::Power: return "power";
    case Skill::Farming: return "farming";
    case Skill::Care: return "care";
    case Skill::Engagement: return "engagement";
    case Skill::Research: return "research";
    default: return "?";
    }
}

const char* orders_name(Orders o) { return o == Orders::Even ? "evenly across the skills" : "to the skill most short"; }
const char* orders_id(Orders o) { return o == Orders::Even ? "even" : "shortest"; }

i64 skill_share_bp(Skill s) {
    switch (s) {
    case Skill::Excavation: return 60;
    case Skill::Construction: return 750;
    case Skill::Power: return 50;
    case Skill::Farming: return 2600;
    case Skill::Care: return 600;
    case Skill::Engagement: return 30;
    case Skill::Research: return 40;
    default: return 0;
    }
}

Skills volunteers(i64 workers) {
    Skills v{};
    for (usize s = 0; s < kSkills; ++s) v[s] = mul_div(workers, skill_share_bp(static_cast<Skill>(s)) * kVolunteerPct, 1'000'000);
    return v;
}

namespace {

constexpr usize idx(Skill s) { return static_cast<usize>(s); }

} // namespace

Skills build_crew(Work w, const civic::WorkAtSite& at) {
    Skills c{};
    const i64 years = std::max<i64>(at.build_time / kYear, 1);
    const i64 builders = civic::bill_tonnes(at.bill) / years / kBuildTonnesPerWorkerYear;
    const i64 borers = at.spoil_t / years / civic::kTonnesPerWorkerYear;
    auto split = [&](i64 construction, i64 power, i64 excavation, i64 other, Skill other_skill) {
        c[idx(Skill::Construction)] += builders * construction / 100;
        c[idx(Skill::Power)] += builders * power / 100;
        c[idx(Skill::Excavation)] += builders * excavation / 100 + borers;
        c[idx(other_skill)] += builders * other / 100;
    };
    switch (w) {
    case Work::GridTie: case Work::Fission: case Work::Fusion: split(60, 35, 5, 0, Skill::Power); break;
    case Work::Geothermal: split(40, 30, 30, 0, Skill::Power); break;
    case Work::SeaLoop: case Work::Tunnel: case Work::RingLine: split(50, 10, 40, 0, Skill::Power); break;
    case Work::Mine: split(50, 10, 40, 0, Skill::Power); break;
    case Work::Terraces: split(80, 0, 0, 20, Skill::Farming); break;
    case Work::ReliefCity: split(85, 5, 0, 10, Skill::Care); break;
    case Work::Survey: c[idx(Skill::Research)] += 50; c[idx(Skill::Excavation)] += 100; break;
    case Work::TrainingCentre: split(90, 0, 0, 10, Skill::Research); break;
    case Work::Accelerator: case Work::FlywheelHall: split(50, 20, 30, 0, Skill::Power); break;
    case Work::Asteroid: case Work::ColonyShip: split(50, 30, 0, 20, Skill::Research); break;
    default: split(100, 0, 0, 0, Skill::Construction); break;
    }
    return c;
}

Skills run_crew(Work w) {
    Skills c{};
    switch (w) {
    case Work::GridTie: c[idx(Skill::Power)] = 50; break;
    case Work::SeaLoop: c[idx(Skill::Power)] = 30; break;
    case Work::Recycling: c[idx(Skill::Construction)] = 300; break;
    case Work::CompostPrinter: c[idx(Skill::Farming)] = 100; break;
    case Work::Terraces: c[idx(Skill::Farming)] = 500; break;
    case Work::Waterworks: c[idx(Skill::Power)] = 200; break;
    case Work::AirPlant: c[idx(Skill::Power)] = 100; break;
    case Work::Tunnel: case Work::RingLine: c[idx(Skill::Power)] = 50; break;
    case Work::Geothermal: c[idx(Skill::Power)] = 200; break;
    case Work::Fission: c[idx(Skill::Power)] = 700; break;
    case Work::Fusion: c[idx(Skill::Power)] = 900; break;
    case Work::Mine: c[idx(Skill::Excavation)] = 2'000; c[idx(Skill::Power)] = 300; break;
    case Work::ReliefCity: c[idx(Skill::Care)] = 5'000; break;
    case Work::TrainingCentre: c[idx(Skill::Research)] = 100; c[idx(Skill::Care)] = 50; break;
    case Work::Accelerator: c[idx(Skill::Power)] = 400; c[idx(Skill::Research)] = 100; break;
    case Work::FlywheelHall: c[idx(Skill::Power)] = 300; break;
    case Work::Asteroid: c[idx(Skill::Power)] = 500; c[idx(Skill::Research)] = 300; c[idx(Skill::Care)] = 100; break; // its standing crew
    default: break;
    }
    return c;
}

GameSeconds stretched(GameSeconds build, const Skills& need, const Skills& spare) {
    // by the greatest ratio of need to spare, in thousandths
    i64 worst = 1000;
    for (usize s = 0; s < kSkills; ++s) {
        if (need[s] <= 0) continue;
        if (spare[s] <= 0) {
            worst = kMostStretch * 1000;
            break;
        }
        worst = std::max(worst, mul_div(need[s], 1000, spare[s]));
    }
    return mul_div(build, std::min(worst, kMostStretch * 1000), 1000);
}

i64 trained_after(i64 trained, i64 rate, GameSeconds dt) {
    if (dt <= 0) return trained;
    const Fixed e = exp_neg(Fixed::ratio(dt, kWorkingLifeYears * kYear));
    const i64 settled = rate * kWorkingLifeYears; // where it settles
    return settled + e.scale(trained - settled) ;
}

} // namespace ucbid::sim
