#include "gen/names.hpp"

#include "core/random.hpp"

#include <array>
#include <span>

namespace ucbid::gen {

namespace {
constexpr std::array<const char*, 24> kFirst{
    "Ar", "Bel", "Cor", "Dun", "El", "Fen", "Gal", "Har", "Ist", "Kel", "Lor", "Mar",
    "Nor", "Os", "Pell", "Quar", "Ros", "Sel", "Tor", "Ul", "Ven", "Wyn", "Yar", "Zen"};
constexpr std::array<const char*, 16> kSecond{
    "a", "en", "ith", "ova", "um", "ar", "is", "o", "ane", "eth", "ia", "or", "ux", "el", "an", "ir"};
constexpr std::array<const char*, 8> kForm{
    "Works", "Collective", "Guild", "Cooperative", "Union", "Society", "Group", "Partners"};

std::span<const char* const> trade(Industry i) {
    static constexpr std::array<const char*, 3> excavation{"Bore", "Deepcut", "Stratum"};
    static constexpr std::array<const char*, 3> transport{"Line", "Railway", "Transit"};
    static constexpr std::array<const char*, 3> habitat{"Habitat", "Hearth", "Vault"};
    static constexpr std::array<const char*, 3> energy{"Power", "Heatworks", "Grid"};
    static constexpr std::array<const char*, 3> water{"Water", "Air", "Spring"};
    static constexpr std::array<const char*, 3> food{"Farms", "Harvest", "Granary"};
    static constexpr std::array<const char*, 3> materials{"Foundry", "Reclaim", "Alloy"};
    static constexpr std::array<const char*, 3> research{"Institute", "Laboratory", "Studies"};
    static constexpr std::array<const char*, 3> health{"Care", "Health", "Clinic"};
    static constexpr std::array<const char*, 3> ecology{"Wilds", "Greenway", "Seedbank"};
    static constexpr std::array<const char*, 3> resilience{"Shelter", "Watch", "Bulwark"};
    static constexpr std::array<const char*, 3> culture{"Archive", "Academy", "Commons"};
    switch (i) {
    case Industry::Excavation: return excavation;
    case Industry::Transport: return transport;
    case Industry::Habitat: return habitat;
    case Industry::Energy: return energy;
    case Industry::Water: return water;
    case Industry::Food: return food;
    case Industry::Materials: return materials;
    case Industry::Research: return research;
    case Industry::Health: return health;
    case Industry::Ecology: return ecology;
    case Industry::Resilience: return resilience;
    case Industry::Culture: return culture;
    }
    return research;
}
} // namespace

std::string group_name(Seed seed, Industry industry) {
    Rng rng(seed.child("group-name"));
    std::string name = kFirst[rng.below(kFirst.size())];
    name += kSecond[rng.below(kSecond.size())];
    const auto t = trade(industry);
    name += " ";
    name += t[rng.below(t.size())];
    if (rng.below(3) == 0) {
        name += " ";
        name += kForm[rng.below(kForm.size())];
    }
    return name;
}

} // namespace ucbid::gen
