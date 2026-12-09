// core: fixed-point numbers for the simulation (DESIGN.md §16.3).
//
// Q32.32 in a signed 64-bit integer: 32 bits of whole number (±2.1 billion) and 32 of fraction (about
// 2.3e-10). Every operation is exact integer arithmetic with one stated rounding rule, so the result is
// the same on every platform and compiler. Floating point never touches a kept result; to_double() is
// for display only.
//
// Rounding: multiplication and division round towards negative infinity (floor), as arithmetic shifts
// do. Overflow is the caller's to avoid; checked operations are given where the range is not obvious.
#pragma once

#include "core/types.hpp"

#include <compare>
#include <string>

namespace ucbid {

// 64 x 64 -> 128-bit helpers, portable (MSVC has no __int128).
struct U128 {
    u64 hi = 0;
    u64 lo = 0;
};
U128 mul_u64(u64 a, u64 b);
// (n.hi:n.lo) / d, for a quotient that fits in 64 bits (n.hi < d). Remainder in *rem if given.
u64 div_u128(U128 n, u64 d, u64* rem = nullptr);
// a * b / c for a, b >= 0 and c > 0, floored, exact whatever the size of a * b: rates times long
// durations (a flow in watts over a million years). A quotient past i64's range is clamped to it.
i64 mul_div(i64 a, i64 b, i64 c);

class Fixed {
public:
    static constexpr int kFracBits = 32;
    static constexpr i64 kOne = i64{1} << kFracBits;

    constexpr Fixed() = default;

    static constexpr Fixed from_raw(i64 raw) { return Fixed(raw); }
    static constexpr Fixed from_int(i64 whole) { return Fixed(whole * kOne); }
    // numerator / denominator, floored. denominator must be > 0.
    static Fixed ratio(i64 numerator, i64 denominator);
    // Parse "12", "-3.25", "0.000001" exactly (to the nearest representable value, floored).
    static bool parse(const std::string& text, Fixed& out);

    constexpr i64 raw() const { return raw_; }
    constexpr i64 floor() const { return raw_ >> kFracBits; }
    double to_double() const { return static_cast<double>(raw_) / static_cast<double>(kOne); }
    std::string to_string(int decimals = 6) const;

    constexpr Fixed operator-() const { return Fixed(-raw_); }
    constexpr Fixed operator+(Fixed o) const { return Fixed(raw_ + o.raw_); }
    constexpr Fixed operator-(Fixed o) const { return Fixed(raw_ - o.raw_); }
    Fixed operator*(Fixed o) const;
    Fixed operator/(Fixed o) const;
    constexpr Fixed& operator+=(Fixed o) { raw_ += o.raw_; return *this; }
    constexpr Fixed& operator-=(Fixed o) { raw_ -= o.raw_; return *this; }
    Fixed& operator*=(Fixed o) { return *this = *this * o; }
    Fixed& operator/=(Fixed o) { return *this = *this / o; }

    // An integer quantity times this fraction, floored: for populations, masses and other counts that
    // may be far larger than Fixed's whole range.
    i64 scale(i64 quantity) const;

    constexpr auto operator<=>(const Fixed&) const = default;

    static constexpr Fixed zero() { return Fixed(0); }
    static constexpr Fixed one() { return Fixed(kOne); }

private:
    explicit constexpr Fixed(i64 raw) : raw_(raw) {}
    i64 raw_ = 0;
};

constexpr Fixed clamp(Fixed v, Fixed lo, Fixed hi) { return v < lo ? lo : (hi < v ? hi : v); }
constexpr Fixed min(Fixed a, Fixed b) { return a < b ? a : b; }
constexpr Fixed max(Fixed a, Fixed b) { return a < b ? b : a; }

// e^(−x), exactly the same everywhere: x ≥ 0 (1 below it; 0 from 40 up).
Fixed exp_neg(Fixed x);
// e^x for |x| < 21: through exp_neg, inverted when x is positive.
Fixed exp_fixed(Fixed x);
// A whole square root, rounded down.
i64 isqrt(i64 v);
// ln(x) for x > 0, exactly the same everywhere.
Fixed ln_fixed(Fixed x);
// x^y for x > 0, through ln and exp: |y ln x| under 21.
Fixed pow_fixed(Fixed x, Fixed y);

} // namespace ucbid
