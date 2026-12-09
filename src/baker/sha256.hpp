// baker: SHA-256 (FIPS 180-4), to record each source file's fingerprint in the anchor (DESIGN.md §10.1).
#pragma once

#include "core/types.hpp"

#include <array>
#include <span>
#include <string>

namespace ucbid::baker {

class Sha256 {
public:
    Sha256();
    Sha256& add(std::span<const u8> data);
    std::array<u8, 32> finish();
    // finish(), as 64 lowercase hexadecimal digits.
    std::string hex();

private:
    std::array<u32, 8> h_;
    std::array<u8, 64> block_{};
    usize used_ = 0;
    u64 length_ = 0; // bytes
    void compress(const u8* block);
};

std::string sha256_hex(std::span<const u8> data);

} // namespace ucbid::baker
