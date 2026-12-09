#include "core/fixed.hpp"

#include <cstdint>
#include <cstdlib>

namespace ucbid {

U128 mul_u64(u64 a, u64 b) {
    const u64 a_lo = a & 0xFFFFFFFFull, a_hi = a >> 32;
    const u64 b_lo = b & 0xFFFFFFFFull, b_hi = b >> 32;
    const u64 ll = a_lo * b_lo;
    const u64 lh = a_lo * b_hi;
    const u64 hl = a_hi * b_lo;
    const u64 hh = a_hi * b_hi;
    const u64 mid = (ll >> 32) + (lh & 0xFFFFFFFFull) + (hl & 0xFFFFFFFFull);
    U128 r;
    r.lo = (mid << 32) | (ll & 0xFFFFFFFFull);
    r.hi = hh + (lh >> 32) + (hl >> 32) + (mid >> 32);
    return r;
}

u64 div_u128(U128 n, u64 d, u64* rem) {
    // Within 64 bits, the machine's own division (the same quotient and remainder, much sooner).
    if (n.hi == 0) {
        if (rem) *rem = n.lo % d;
        return n.lo / d;
    }
    // Restoring long division, one bit at a time: slow but exact and portable.
    u64 r = n.hi % d; // n.hi < d is required for the quotient to fit; % keeps this safe regardless
    u64 q = 0;
    for (int i = 63; i >= 0; --i) {
        const bool carry = (r >> 63) != 0;
        r = (r << 1) | ((n.lo >> i) & 1u);
        if (carry || r >= d) {
            r -= d;
            q |= u64{1} << i;
        }
    }
    if (rem) *rem = r;
    return q;
}

i64 mul_div(i64 a, i64 b, i64 c) {
    if (a <= 0 || b <= 0 || c <= 0) return 0;
    const U128 p = mul_u64(static_cast<u64>(a), static_cast<u64>(b));
    const u64 d = static_cast<u64>(c);
    if (p.hi >= d) return INT64_MAX;
    const u64 q = div_u128(p, d);
    return q > static_cast<u64>(INT64_MAX) ? INT64_MAX : static_cast<i64>(q);
}

namespace {

// Signed (a * b) >> shift, floored, for |result| that fits in 64 bits.
i64 mul_shift(i64 a, i64 b, int shift) {
    const bool neg = (a < 0) != (b < 0);
    const u64 ua = a < 0 ? u64{0} - static_cast<u64>(a) : static_cast<u64>(a);
    const u64 ub = b < 0 ? u64{0} - static_cast<u64>(b) : static_cast<u64>(b);
    const U128 p = mul_u64(ua, ub);
    u64 q = (p.lo >> shift) | (shift ? (p.hi << (64 - shift)) : 0);
    if (!neg) return static_cast<i64>(q);
    // floor of a negative value: round the magnitude up if any bits were shifted out
    const bool lost = shift ? (p.lo & ((u64{1} << shift) - 1)) != 0 : false;
    if (lost) ++q;
    return -static_cast<i64>(q);
}

// Signed (a << shift) / b, floored.
i64 shift_div(i64 a, i64 b, int shift) {
    const bool neg = (a < 0) != (b < 0);
    const u64 ua = a < 0 ? u64{0} - static_cast<u64>(a) : static_cast<u64>(a);
    const u64 ub = b < 0 ? u64{0} - static_cast<u64>(b) : static_cast<u64>(b);
    U128 n;
    n.hi = shift ? (ua >> (64 - shift)) : 0;
    n.lo = ua << shift;
    u64 rem = 0;
    u64 q = div_u128(n, ub, &rem);
    if (!neg) return static_cast<i64>(q);
    if (rem != 0) ++q;
    return -static_cast<i64>(q);
}

} // namespace

Fixed Fixed::ratio(i64 numerator, i64 denominator) { return Fixed(shift_div(numerator, denominator, kFracBits)); }

Fixed Fixed::operator*(Fixed o) const { return Fixed(mul_shift(raw_, o.raw_, kFracBits)); }

Fixed Fixed::operator/(Fixed o) const { return Fixed(shift_div(raw_, o.raw_, kFracBits)); }

i64 Fixed::scale(i64 quantity) const { return mul_shift(quantity, raw_, kFracBits); }

bool Fixed::parse(const std::string& text, Fixed& out) {
    if (text.empty()) return false;
    usize i = 0;
    bool neg = false;
    if (text[i] == '-' || text[i] == '+') {
        neg = text[i] == '-';
        ++i;
    }
    i64 whole = 0;
    bool digits = false;
    while (i < text.size() && text[i] >= '0' && text[i] <= '9') {
        whole = whole * 10 + (text[i] - '0');
        if (whole > (i64{1} << 31)) return false;
        digits = true;
        ++i;
    }
    i64 num = 0, den = 1;
    if (i < text.size() && text[i] == '.') {
        ++i;
        while (i < text.size() && text[i] >= '0' && text[i] <= '9') {
            if (den < 1000000000000000000ll / 10) {
                num = num * 10 + (text[i] - '0');
                den *= 10;
            }
            digits = true;
            ++i;
        }
    }
    if (!digits || i != text.size()) return false;
    i64 raw = whole * kOne + shift_div(num, den, kFracBits);
    out = Fixed(neg ? -raw : raw);
    return true;
}

std::string Fixed::to_string(int decimals) const {
    std::string s;
    u64 mag = raw_ < 0 ? u64{0} - static_cast<u64>(raw_) : static_cast<u64>(raw_);
    if (raw_ < 0) s += '-';
    s += std::to_string(mag >> kFracBits);
    if (decimals > 0) {
        s += '.';
        u64 frac = mag & (static_cast<u64>(kOne) - 1);
        for (int d = 0; d < decimals; ++d) {
            frac *= 10;
            s += static_cast<char>('0' + (frac >> kFracBits));
            frac &= static_cast<u64>(kOne) - 1;
        }
    }
    return s;
}

} // namespace ucbid
