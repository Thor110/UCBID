// civic: the committees of Earth (DESIGN.md §8).
//
// The starting set of §8.1. Teams, proposals, assessments, trust and the General Meeting are built on
// this in roadmap steps 7 and 14.
#pragma once

#include <span>
#include <string_view>

namespace ucbid::civic {

struct CommitteeInfo {
    std::string_view id;
    std::string_view name;
    std::string_view mandate;
};

std::span<const CommitteeInfo> starting_committees();

} // namespace ucbid::civic
