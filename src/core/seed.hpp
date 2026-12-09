// core: seeds (DESIGN.md §10.2, §16.3).
//
// A child seed is a hash of its parent's seed and its address, so any part of the world can be
// generated on its own, in any order, on any thread: seed(district) = H(seed(sector), district_index).
#pragma once

#include "core/hash.hpp"

#include <string_view>

namespace ucbid {

struct Seed {
    u64 value = 0;

    constexpr Seed child(u64 address) const { return Seed{hash_combine(value, address)}; }
    Seed child(std::string_view label) const { return Seed{hash_combine(value, hash_text(label))}; }

    friend constexpr bool operator==(Seed, Seed) = default;
};

} // namespace ucbid
