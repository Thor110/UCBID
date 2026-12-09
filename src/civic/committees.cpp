#include "civic/committees.hpp"

#include <array>

namespace ucbid::civic {

std::span<const CommitteeInfo> starting_committees() {
    static constexpr std::array<CommitteeInfo, 12> list{{
        {"excavation", "Excavation & Geology", "surveying, boring, rock mechanics, faults, groundwater, spoil"},
        {"transport", "Transport", "maglev, freight, local transit, the global rings"},
        {"habitat", "Habitat", "housing, public space, light, privacy, density"},
        {"energy", "Energy & Heat", "geothermal, fission, fusion research, surface solar, heat rejection"},
        {"water", "Water & Atmosphere", "aquifers, desalination, air, pressure, ventilation"},
        {"food", "Food", "deep farms, aquaculture, protein, storage, seed vaults"},
        {"materials", "Materials & Recycling", "mining, legacy stock, salvage, closed loops, recycling centres"},
        {"research", "Research", "laboratories, knowledge, the research tree"},
        {"health", "Health & Care", "medicine, the life course, light, mental health"},
        {"ecology", "Ecology & Surface", "rewilding, the surface's return, biodiversity archives"},
        {"resilience", "Resilience", "threat watch, refuges, redundancy, emergency stores, launch safety"},
        {"culture", "Culture & Learning", "education, the arts, archives, the record of humanity"},
    }};
    return list;
}

} // namespace ucbid::civic
