#include "civic/research.hpp"

#include <algorithm>

namespace ucbid::civic {

const char* grounding_name(Grounding g) {
    switch (g) {
    case Grounding::Established: return "established";
    case Grounding::Demonstrated: return "demonstrated";
    case Grounding::Speculative: return "speculative";
    }
    return "?";
}

namespace {

constexpr std::array<u8, 3> no = {kNone, kNone, kNone};

constexpr std::array<Topic, kTopics> kTable = {{
    {"microbial_scale", "Microbial protein at scale", "Food", Grounding::Demonstrated, 20'000, 3, no, Effect::MicrobialScale,
     "bacteria grown on hydrogen and air in every deep farm, a fifth of the diet",
     "Solar Foods' Solein (factory 2024); Leger et al. 2021, PNAS"},
    {"better_leds", "Brighter LEDs, better crops", "Food", Grounding::Demonstrated, 100'000, 8, no, Effect::BetterLeds,
     "the deep farms turn 2.5% of their power into food, not 1.5%: 4.0 kW a person, not 6.6",
     "LEDs at 4 µmol/J; engineered photosynthesis (South et al. 2019, Science)"},
    {"electrosynthetic", "Electrosynthetic food", "Food", Grounding::Speculative, 300'000, 15, {0, kNone, kNone},
     Effect::Electrosynthetic, "protein, fats and sugars from CO₂ and hydrogen, no plant: 0.7 kW a person",
     "fats from CO₂ (David et al. 2024, Nature Sustainability); electro-agriculture (Crandall et al. 2024)"},
    {"pandemic_prep", "Vaccines in a hundred days", "Health", Grounding::Demonstrated, 80'000, 5, no, Effect::PandemicPrep,
     "a pandemic takes half as many", "mRNA platforms (2020); CEPI's hundred-day mission"},
    {"warnings", "Warnings for everyone", "Resilience", Grounding::Established, 60'000, 6, no, Effect::Warnings,
     "forecasts and alerts everywhere: the local hazards take a fifth fewer", "the UN's Early Warnings for All (2022)"},
    {"planetary_defence", "Planetary defence", "Space", Grounding::Demonstrated, 120'000, 10, no, Effect::PlanetaryDefence,
     "a found asteroid is turned aside more often (a sixth more)", "NASA's DART moved Dimorphos (2022)"},
    {"storage", "Storage in the caverns", "Energy", Grounding::Established, 50'000, 5, no, Effect::Storage,
     "air and water under pressure in worked-out caverns, to carry the power through its gaps",
     "compressed air (Huntorf 1978, McIntosh 1991); pumped hydro"},
    {"seawater_uranium", "Uranium from the sea", "Energy", Grounding::Demonstrated, 150'000, 8, no, Effect::SeawaterUranium,
     "4.5 billion tonnes of uranium dissolved in the oceans, for reactors",
     "JAEA's adsorbent braids; PNNL's 5 g of yellowcake (2018)"},
    {"fast_reactors", "Fast breeder reactors", "Energy", Grounding::Established, 100'000, 10, no, Effect::FastReactors,
     "breeders: sixty times the energy from the same uranium", "BN-600 (1980) and BN-800 (2016), Beloyarsk"},
    {"fusion_gain", "Fusion: more out than the plant takes", "Energy", Grounding::Demonstrated, 400'000, 15, no, Effect::None,
     "a whole plant's gain above one (the target's was shown in 2022)", "NIF: 8.6 MJ from 2.08 MJ of laser light (2025)"},
    {"tritium_breeding", "Fusion: breeding tritium", "Energy", Grounding::Speculative, 300'000, 12, {9, kNone, kNone}, Effect::None,
     "a blanket of lithium that makes more tritium than the plant burns", "ITER's test blanket modules"},
    {"neutron_materials", "Fusion: walls that survive the neutrons", "Materials", Grounding::Speculative, 500'000, 20,
     {9, kNone, kNone}, Effect::None, "steels and tungsten that last years in a fusion plant's neutrons", "IFMIF-DONES (Granada)"},
    {"fusion_power", "Fusion power plants", "Energy", Grounding::Speculative, 600'000, 15, {9, 10, 11}, Effect::Fusion,
     "plants of 1 GW and more, their fuel from water and lithium", "ITER, DEMO; NIF's ignition (2022)"},
    {"recycling", "Recovery to 99%", "Materials", Grounding::Demonstrated, 80'000, 8, no, Effect::Recycling,
     "almost everything recovered: the old cities' stock lasts far longer", "Umicore's Hoboken; urban mining"},
    {"faster_boring", "Continuous boring", "Building", Grounding::Established, 60'000, 6, no, Effect::FasterBoring,
     "machines that bore and line at once, on electric fleets", "Robbins' continuous TBMs (2023); electric haul trucks"},
    {"flywheels", "Flywheels at scale", "The OLAP grid", Grounding::Established, 100'000, 10, {6, kNone, kNone},
     Effect::Flywheels, "the steering wheel's flywheels (§15.2)", "flywheel storage in grids today; the OLAP papers"},
    {"mass_drivers", "Launch accelerators", "The OLAP grid", Grounding::Demonstrated, 400'000, 20, no, Effect::MassDrivers,
     "electromagnetic launch from the ground (§15.4)", "electromagnetic catapults (EMALS); SpinLaunch's tests"},
    {"cnt_cable", "A cable for the space elevator", "Materials", Grounding::Speculative, 2'000'000, 40, {13, kNone, kNone},
     Effect::Cable, "carbon nanotubes by the thousand kilometres, if they can be made", "Obayashi's elevator (2012)"},
    {"neutrino", "Signals through the Earth", "The OLAP grid", Grounding::Speculative, 1'000'000, 30, no, Effect::Neutrino,
     "the alignment network's neutrino beams (§15.3)", "MINERvA sent a word through 240 m of rock (2012)"},
    {"lunar_spaceline", "A spaceline on the Moon", "Space", Grounding::Demonstrated, 300'000, 15, {16, kNone, kNone},
     Effect::None, "a cable from the Moon's surface, of fibres made today", "Penoyre and Sandford (2019)"},
}};

} // namespace

std::span<const Topic> topics() { return kTable; }

u8 topic_by_id(std::string_view id) {
    for (usize i = 0; i < kTable.size(); ++i)
        if (kTable[i].id == id) return static_cast<u8>(i);
    return kNone;
}

i64 researchers(i64 shareholders, i32 research_trust) {
    // half a researcher in a thousand, from half as many at no trust to half as many again at full
    const i64 base = std::max<i64>(shareholders, 0) / 2000;
    return base * (50 + std::clamp(research_trust, 0, 100)) / 100;
}

} // namespace ucbid::civic
