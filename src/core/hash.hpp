// core: hashing for seeds and for the state hash (DESIGN.md §16.3).
//
// Not cryptographic. Every function here gives the same answer on every compiler and platform: they
// work on integers by value, never on memory layout, so byte order and padding cannot leak in.
#pragma once

#include "core/types.hpp"

#include <string_view>

namespace ucbid {

// SplitMix64's finaliser: a fast, well-mixed bijection on 64-bit integers.
constexpr u64 mix64(u64 x) {
    x += 0x9E3779B97F4A7C15ull;
    x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ull;
    x = (x ^ (x >> 27)) * 0x94D049BB133111EBull;
    return x ^ (x >> 31);
}

// Combine two values into one hash, order-sensitive.
constexpr u64 hash_combine(u64 a, u64 b) { return mix64(a ^ mix64(b + 0x632BE59BD9B4E019ull)); }

// A hash of text (UTF-8 bytes), for names and labels.
u64 hash_text(std::string_view text);

// Accumulates the values that make up a state, in order, into one 64-bit digest. Two states with the
// same digest are taken to be the same; the determinism test compares digests across platforms.
class Hasher {
public:
    Hasher& add(u64 v);
    Hasher& add(i64 v) { return add(static_cast<u64>(v)); }
    Hasher& add(u32 v) { return add(static_cast<u64>(v)); }
    Hasher& add(i32 v) { return add(static_cast<u64>(static_cast<i64>(v))); }
    Hasher& add(bool v) { return add(static_cast<u64>(v ? 1 : 0)); }
    Hasher& add(std::string_view text);
    u64 digest() const;

private:
    u64 a_ = 0x243F6A8885A308D3ull; // the digits of pi, as a nothing-up-my-sleeve start
    u64 b_ = 0x13198A2E03707344ull;
    u64 count_ = 0;
};

} // namespace ucbid
