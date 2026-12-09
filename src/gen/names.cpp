#include "gen/names.hpp"

#include <algorithm>

#include "core/random.hpp"
#include "gen/people.hpp"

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
// Word parts by family of traditions: plain ASCII, sounding of the family without being any real name.
struct Parts {
    std::array<const char*, 8> first, second;
};
const Parts& parts_for(Tradition t) {
    static constexpr Parts kGermanic{{"Ard", "Bryn", "Hald", "Sig", "Thorn", "Wil", "Eld", "Rav"}, {"ham", "by", "en", "stad", "wick", "dal", "mark", "holm"}};
    static constexpr Parts kFinnic{{"Kai", "Lah", "Vir", "Ilm", "Saa", "Tuu", "Kor", "Hel"}, {"la", "nen", "va", "ri", "mo", "kka", "sto", "lo"}};
    static constexpr Parts kRomance{{"Alba", "Cor", "Lumi", "Vera", "Sol", "Mar", "Ponte", "Bel"}, {"ria", "ano", "ence", "ola", "eira", "ino", "este", "ara"}};
    static constexpr Parts kSlavic{{"Bor", "Vlad", "Zor", "Mir", "Rad", "Svet", "Dob", "Lub"}, {"ava", "ets", "ina", "ov", "ka", "ich", "ograd", "ena"}};
    static constexpr Parts kHellenic{{"Ael", "Kall", "Thal", "Ner", "Ido", "Ly", "Pho", "Ker"}, {"os", "ia", "ion", "eia", "is", "on", "ene", "ara"}};
    static constexpr Parts kSemitic{{"Nur", "Sam", "Bah", "Rafi", "Zah", "Amal", "Ash", "Dal"}, {"ir", "an", "ira", "a", "un", "ia", "el", "im"}};
    static constexpr Parts kSteppe{{"Ay", "Kar", "Tem", "Dar", "Ozan", "Bat", "Sar", "Gol"}, {"an", "ur", "ish", "ay", "ar", "in", "et", "ul"}};
    static constexpr Parts kSouthAsian{{"Anu", "Dev", "Kiran", "Pra", "Shan", "Ved", "Mala", "Ravi"}, {"ka", "ya", "ra", "an", "tri", "esh", "ini", "ali"}};
    static constexpr Parts kEastAsian{{"Hana", "Ming", "Sora", "Jin", "Kai", "Lan", "Yu", "Ren"}, {"ko", "hua", "ri", "an", "mi", "shan", "do", "yo"}};
    static constexpr Parts kSouthEast{{"Sari", "Bunga", "Lin", "Mali", "Dara", "Ayu", "Tala", "Rin"}, {"wan", "sa", "ta", "nya", "ri", "lai", "ma", "pa"}};
    static constexpr Parts kAfrican{{"Ama", "Kofi", "Zuri", "Ade", "Nia", "Tumi", "Oba", "Lula"}, {"ni", "we", "la", "si", "ra", "ka", "ye", "nda"}};
    switch (t) {
    case Tradition::Finnic: case Tradition::Hungarian: case Tradition::Baltic: return kFinnic;
    case Tradition::French: case Tradition::Spanish: case Tradition::Portuguese: case Tradition::Italian: case Tradition::Romanian:
    case Tradition::Filipino: return kRomance;
    case Tradition::EastSlavic: case Tradition::WestSlavic: case Tradition::SouthSlavic: return kSlavic;
    case Tradition::Greek: return kHellenic;
    case Tradition::Arabic: case Tradition::Hebrew: case Tradition::Ethiopian: return kSemitic;
    case Tradition::Persian: case Tradition::Turkic: case Tradition::Mongolian: return kSteppe;
    case Tradition::SouthAsian: return kSouthAsian;
    case Tradition::Chinese: case Tradition::Japanese: case Tradition::Korean: case Tradition::Vietnamese: return kEastAsian;
    case Tradition::Thai: case Tradition::Malay: return kSouthEast;
    case Tradition::WestAfrican: case Tradition::EastAfrican: case Tradition::SouthernAfrican: return kAfrican;
    default: return kGermanic; // English, Nordic, German, Dutch
    }
}
} // namespace

std::string group_name(Seed seed, Industry industry, Tradition tradition) {
    Rng rng(seed.child("group-name").child(static_cast<u64>(tradition)));
    const Parts& p = parts_for(tradition);
    std::string name = p.first[rng.below(p.first.size())];
    name += p.second[rng.below(p.second.size())];
    const auto t = trade(industry);
    name += " ";
    name += t[rng.below(t.size())];
    if (rng.below(3) == 0) {
        name += " ";
        name += kForm[rng.below(kForm.size())];
    }
    return name;
}

TeamGroup team_group(Seed world, u8 team, Industry industry, Tradition tradition) {
    const Seed seed = world.child("team-group").child(u64{team});
    return {group_name(seed, industry, tradition), seed};
}

std::vector<TeamGroup> team_groups(Seed world, std::span<const Industry> industries, Tradition tradition) {
    std::vector<TeamGroup> out;
    std::vector<std::string> firsts;
    for (usize k = 0; k < industries.size(); ++k) {
        TeamGroup g = team_group(world, static_cast<u8>(k), industries[k], tradition);
        for (u64 attempt = 1; attempt <= 64; ++attempt) {
            const std::string first = g.name.substr(0, g.name.find(' '));
            if (std::find(firsts.begin(), firsts.end(), first) == firsts.end()) break;
            g.seed = world.child("team-group").child(u64{k}).child(attempt);
            g.name = group_name(g.seed, industries[k], tradition);
        }
        firsts.push_back(g.name.substr(0, g.name.find(' ')));
        out.push_back(std::move(g));
    }
    return out;
}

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
