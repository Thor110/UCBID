// core: random numbers (DESIGN.md §16.3).
//
// Our own generators, never the standard library's distributions, whose output differs between
// implementations. Rng is a counter-based generator: the n-th number of a seed is a pure function of
// (seed, n), so a stream can be split or skipped without changing what any other stream produces.
#pragma once

#include "core/fixed.hpp"
#include "core/seed.hpp"

namespace ucbid {

class Rng {
public:
    explicit constexpr Rng(Seed seed) : seed_(seed.value) {}

    // The n-th value of a seed's stream, without a generator.
    static constexpr u64 at(Seed seed, u64 n) { return mix64(seed.value ^ mix64(n * 0xD1B54A32D192ED03ull)); }

    constexpr u64 next() { return at(Seed{seed_}, counter_++); }

    // A uniform integer in [0, n), without bias (rejection on the short range).
    constexpr u64 below(u64 n) {
        if (n <= 1) return 0;
        const u64 limit = ~u64{0} - (~u64{0} % n); // largest multiple of n that fits
        for (;;) {
            const u64 v = next();
            if (v < limit) return v % n;
        }
    }

    // A uniform integer in [lo, hi].
    constexpr i64 between(i64 lo, i64 hi) {
        return lo + static_cast<i64>(below(static_cast<u64>(hi - lo) + 1));
    }

    // A uniform fraction in [0, 1).
    Fixed unit() { return Fixed::from_raw(static_cast<i64>(next() >> 32)); }

    // True with probability p (p clamped to [0, 1]).
    bool chance(Fixed p) { return unit() < p; }

    constexpr u64 counter() const { return counter_; }

private:
    u64 seed_;
    u64 counter_ = 0;
};

} // namespace ucbid
