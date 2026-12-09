#include "core/trig.hpp"

#include "core/fixed.hpp"

namespace ucbid {

namespace {

u64 magnitude(i64 v) { return v < 0 ? u64{0} - static_cast<u64>(v) : static_cast<u64>(v); }
i64 with_sign(u64 m, bool negative) { return negative ? -static_cast<i64>(m) : static_cast<i64>(m); }

// (hi:lo) >> s for 0 < s < 64
u64 shift_down(U128 n, int s) { return (n.hi << (64 - s)) | (n.lo >> s); }
U128 add(U128 a, u64 b) {
    U128 r{a.hi, a.lo + b};
    if (r.lo < a.lo) ++r.hi;
    return r;
}

constexpr i64 kTanPi8Q60 = 477555723559750801; // tan(22.5°) = sqrt(2) - 1
constexpr i64 kRightAngleNd = 90 * kNanodegreesPerDegree;

// The series for |x| <= pi/4 (Q60)
i64 sin_series(i64 x) {
    const i64 x2 = q_mul(x, x);
    i64 term = x, sum = x;
    for (i64 n = 2; term != 0 && n < 40; n += 2) {
        term = -q_mul(term, x2) / (n * (n + 1));
        sum += term;
    }
    return sum;
}
i64 cos_series(i64 x) {
    const i64 x2 = q_mul(x, x);
    i64 term = kQ60, sum = kQ60;
    for (i64 n = 1; term != 0 && n < 40; n += 2) {
        term = -q_mul(term, x2) / (n * (n + 1));
        sum += term;
    }
    return sum;
}
// atan for |t| <= tan(22.5°) (Q60), in radians Q60
i64 atan_series(i64 t) {
    const i64 t2 = q_mul(t, t);
    i64 power = t, sum = t;
    for (i64 n = 3; power != 0 && n < 200; n += 2) {
        power = -q_mul(power, t2);
        sum += power / n;
    }
    return sum;
}

} // namespace

i64 q_mul(i64 a, i64 b) {
    const U128 p = add(mul_u64(magnitude(a), magnitude(b)), u64{1} << 59);
    return with_sign(shift_down(p, 60), (a < 0) != (b < 0));
}

i64 q_div(i64 a, i64 b) {
    if (b == 0) return 0;
    const u64 ma = magnitude(a), mb = magnitude(b);
    // (ma << 60) / mb, rounded: (ma << 61) / mb, then halved with the carry
    const U128 n{ma >> 3, ma << 61};
    if (n.hi >= mb) return with_sign(static_cast<u64>(INT64_MAX), (a < 0) != (b < 0));
    const u64 q2 = div_u128(n, mb);
    return with_sign((q2 >> 1) + (q2 & 1), (a < 0) != (b < 0));
}

i64 q_sqrt(i64 a) {
    if (a <= 0) return 0;
    // the square root of n = a << 60, the largest r with r * r <= n, then rounded
    const U128 n{static_cast<u64>(a) >> 4, static_cast<u64>(a) << 60};
    int bits = 0;
    for (U128 m = n; m.hi || m.lo; m = {m.hi >> 1, (m.lo >> 1) | (m.hi << 63)}) ++bits;
    u64 r = u64{1} << ((bits + 1) / 2); // >= the root
    for (;;) {
        const u64 next = (r + div_u128(n, r)) / 2;
        if (next >= r) break;
        r = next;
    }
    // r is the floor of the root; round to the nearest: up if (r + 1/2)^2 <= n, i.e. r^2 + r < n
    const U128 sq = mul_u64(r, r);
    const U128 sq_r = add(sq, r);
    if (sq_r.hi < n.hi || (sq_r.hi == n.hi && sq_r.lo < n.lo)) ++r;
    return static_cast<i64>(r);
}

i64 radians_q60(i64 nanodegrees) {
    const i64 m = mul_div(static_cast<i64>(magnitude(nanodegrees)), kPiQ60, 180 * kNanodegreesPerDegree);
    return nanodegrees < 0 ? -m : m;
}

i64 nanodegrees_of(i64 radians) {
    // radians * 180e9 / pi, rounded
    const i64 m = mul_div(static_cast<i64>(magnitude(radians)) * 2, 180 * kNanodegreesPerDegree, kPiQ60);
    const i64 r = (m + 1) / 2;
    return radians < 0 ? -r : r;
}

SinCos sin_cos(i64 nd) {
    nd %= kFullTurnNd;
    if (nd < 0) nd += kFullTurnNd;
    // the nearest right angle, and what is left (within 45°)
    const i64 quadrant = (nd + kRightAngleNd / 2) / kRightAngleNd;
    const i64 x = radians_q60(nd - quadrant * kRightAngleNd);
    const i64 s = sin_series(x), c = cos_series(x);
    switch (quadrant % 4) {
    case 0: return {s, c};
    case 1: return {c, -s};
    case 2: return {-s, -c};
    default: return {-c, s};
    }
}

i64 atan2_nd(i64 y, i64 x) {
    if (x == 0 && y == 0) return 0;
    const u64 ay = magnitude(y), ax = magnitude(x);
    // the angle in the first octant, from z = small / large
    const bool steep = ay > ax;
    const u64 small = steep ? ax : ay, large = steep ? ay : ax;
    // z = small / large, Q60 (<= 1)
    const U128 n{small >> 4, small << 60};
    const i64 z = static_cast<i64>(div_u128(n, large));
    i64 a; // radians, Q60
    if (z > kTanPi8Q60) a = kPiQ60 / 4 + atan_series(q_div(z - kQ60, z + kQ60));
    else a = atan_series(z);
    i64 angle = nanodegrees_of(a);
    if (steep) angle = kRightAngleNd - angle;
    if (x < 0) angle = 2 * kRightAngleNd - angle;
    return y < 0 ? -angle : angle;
}

Q3 q_scale(Q3 v, i64 k) { return {q_mul(v.x, k), q_mul(v.y, k), q_mul(v.z, k)}; }
i64 q_dot(Q3 a, Q3 b) { return q_mul(a.x, b.x) + q_mul(a.y, b.y) + q_mul(a.z, b.z); }
Q3 q_cross(Q3 a, Q3 b) {
    return {q_mul(a.y, b.z) - q_mul(a.z, b.y), q_mul(a.z, b.x) - q_mul(a.x, b.z), q_mul(a.x, b.y) - q_mul(a.y, b.x)};
}
Q3 q_normalise(Q3 v) {
    const i64 len = q_sqrt(q_dot(v, v));
    if (len == 0) return {};
    return {q_div(v.x, len), q_div(v.y, len), q_div(v.z, len)};
}

Q3 unit_at(LatLngNd ll) {
    const SinCos la = sin_cos(ll.lat), lo = sin_cos(ll.lng);
    return {q_mul(la.cos, lo.cos), q_mul(la.cos, lo.sin), la.sin};
}

LatLngNd lat_lng_of(Q3 u) {
    const i64 across = q_sqrt(q_mul(u.x, u.x) + q_mul(u.y, u.y));
    return {atan2_nd(u.z, across), atan2_nd(u.y, u.x)};
}

i64 angle_between_nd(Q3 a, Q3 b) {
    const Q3 c = q_cross(a, b);
    return atan2_nd(q_sqrt(q_dot(c, c)), q_dot(a, b));
}

Rotation Rotation::then(const Rotation& next) const {
    // (next * this) row i = sum_k next[i][k] * this row k
    auto row = [&](Q3 n) {
        return Q3{q_mul(n.x, r0.x) + q_mul(n.y, r1.x) + q_mul(n.z, r2.x),
                  q_mul(n.x, r0.y) + q_mul(n.y, r1.y) + q_mul(n.z, r2.y),
                  q_mul(n.x, r0.z) + q_mul(n.y, r1.z) + q_mul(n.z, r2.z)};
    };
    return {row(next.r0), row(next.r1), row(next.r2)};
}

Rotation Rotation::about_z(i64 nd) {
    const SinCos t = sin_cos(nd);
    return {{t.cos, -t.sin, 0}, {t.sin, t.cos, 0}, {0, 0, kQ60}};
}

Rotation Rotation::about_y(i64 nd) {
    const SinCos t = sin_cos(nd);
    return {{t.cos, 0, t.sin}, {0, kQ60, 0}, {-t.sin, 0, t.cos}};
}

} // namespace ucbid
