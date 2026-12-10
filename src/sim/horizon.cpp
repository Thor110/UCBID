#include "sim/horizon.hpp"

#include <algorithm>

namespace ucbid::sim {

i64 sun_brightness_ppm(GameSeconds since_start) {
    // L = 1 / (1 − (2/5) Δt/t☉) with Δt the years from now: 5 t☉ / (5 t☉ − 2 Δt)
    const i64 years = std::max<i64>(0, since_start / kYear);
    const i64 five_t = 5 * kSunAgeYears;
    return 1'000'000 * five_t / (five_t - 2 * years);
}

std::string brightness_text(i64 ppm) {
    const i64 thousandths = (ppm + 5) / 10; // of a percent
    std::string frac = std::to_string(thousandths % 1000);
    while (frac.size() < 3) frac.insert(frac.begin(), '0');
    return std::to_string(thousandths / 1000) + "." + frac + "%";
}

const std::vector<GameSeconds>& horizon_presets() {
    static const std::vector<GameSeconds> p{kYear * 500'000'000, kYear * 1'000'000'000, kYear * 1'500'000'000,
                                            kYear * 2'000'000'000};
    return p;
}

const std::array<EndStage, 4>& end_stages() {
    static const std::array<EndStage, 4> s{{
        {500'000'000, "Most land plants fail",
         "the plants that feed most of the world (C3 photosynthesis, most crops among them) fail in the open; "
         "farming at the surface ends, and the deep farms must feed everyone",
         "Ozaki & Reinhard (2021), as cited", 25},
        {1'080'000'000, "The oxygen-rich air ends",
         "the air at the surface can no longer be breathed: the habitats make all their own oxygen", "Ozaki & Reinhard (2021)", 0},
        {1'100'000'000, "The oceans are lost",
         "sunlight reaches 1.107 times today's: the runaway greenhouse takes the oceans, and with them the deep "
         "sea as a sink for heat; radiators and heat pumps only",
         "Kopparapu et al. (2014), with Gough (1981)", 0},
        {1'200'000'000, "The biosphere ends",
         "the last life at the surface is gone: the ecology archives are all that remain of it", "the 2026 review in Biogeosciences", 0},
    }};
    return s;
}

const char* ending_name(Ending e) {
    switch (e) {
    case Ending::None: return "still going";
    case Ending::Lost: return "Lost";
    case Ending::LongWait: return "The Long Wait";
    case Ending::Dismissed: return "Dismissed";
    case Ending::WidenedOrbit: return "The Widened Orbit";
    case Ending::Departure: return "Departure";
    }
    return "?";
}

const char* loss_name(Loss l) {
    switch (l) {
    case Loss::Disasters: return "the weather, the sea and other disasters";
    case Loss::Stages: return "the stages of the end";
    case Loss::Stayed: return "those who stayed at the surface";
    case Loss::Count: break;
    }
    return "?";
}

const char* moment_name(Moment m) {
    switch (m) {
    case Moment::Founding: return "the stone laid";
    case Moment::Generation: return "a generation";
    case Moment::Round: return "the first line round the planet";
    case Moment::Stage: return "a stage of the end";
    case Moment::Lost: return "the last habitat empty";
    case Moment::Ending: return "the end";
    }
    return "?";
}

i32 crowd_for(i64 residents, i32 wellbeing, i64 population, i32 trust) {
    if (population <= 0) return 0;
    if (residents <= 0) return 1; // the caretaker, in a suit
    // a person in every hundred and fifty, as many again as they are well, and from half as many to half
    // as many again as they trust the AI; at most 400
    const i64 n = residents * std::clamp(wellbeing, 0, 100) * (50 + std::clamp(trust, 0, 100)) / 1'500'000;
    return static_cast<i32>(std::clamp<i64>(n, 1, 400));
}

void thin_snapshots(std::vector<Snapshot>& shots) {
    while (shots.size() > kMostSnapshots) {
        std::vector<Snapshot> kept;
        kept.reserve(shots.size());
        usize nth = 0;
        for (const Snapshot& s : shots) {
            if (s.moment == Moment::Generation && nth++ % 2 == 1) continue;
            kept.push_back(s);
        }
        if (kept.size() == shots.size()) break; // nothing left to thin
        shots = std::move(kept);
    }
}

} // namespace ucbid::sim
