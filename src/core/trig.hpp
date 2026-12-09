// core: angles and directions in whole numbers (DESIGN.md §16.3; roadmap step 11).
//
// The OLAP grid's stations and rings, and the maglev lines along them, are placed on the sphere by
// rotations, sines and arc tangents. Floating point never touches a kept result, so these are done in
// fixed point: Q60, a signed 64-bit integer with 60 bits of fraction (1.0 is 2^60; the range is under
// ±8, the precision about 9e-19, far finer than a millimetre on the Earth). Angles are whole
// nanodegrees (360° is 360,000,000,000). Every operation is exact integer arithmetic with one rounding
// rule (to the nearest, halves away from zero), so the results are the same on every platform.
//
// sin and cos are their Taylor series on a reduced angle (within 45° of a right angle's multiple);
// atan2 its series after two reductions (to under 22.5°); sqrt Newton's method on the 128-bit square.
// All are good to a few units in the last place: well under a nanodegree.
#pragma once

#include "core/types.hpp"

namespace ucbid {

constexpr i64 kQ60 = i64{1} << 60;
constexpr i64 kNanodegreesPerDegree = 1'000'000'000;
constexpr i64 kFullTurnNd = 360 * kNanodegreesPerDegree;
constexpr i64 kPiQ60 = 3622009729038561421; // pi * 2^60, rounded

i64 q_mul(i64 a, i64 b); // a * b, both Q60
i64 q_div(i64 a, i64 b); // a / b, both Q60; |a / b| must be under 8
i64 q_sqrt(i64 a);       // the square root of a Q60 >= 0 (0 for less)

// An angle in nanodegrees to radians in Q60, and back (|angle| up to a full turn).
i64 radians_q60(i64 nanodegrees);
i64 nanodegrees_of(i64 radians_q60);

struct SinCos {
    i64 sin = 0, cos = 0; // Q60
};
SinCos sin_cos(i64 nanodegrees);
// The angle of (x, y) from the x axis, in nanodegrees, in (-180°, 180°]; 0 for (0, 0). Any scale.
i64 atan2_nd(i64 y, i64 x);

// A direction (or any vector) in Q60.
struct Q3 {
    i64 x = 0, y = 0, z = 0;
    constexpr Q3 operator+(Q3 o) const { return {x + o.x, y + o.y, z + o.z}; }
    constexpr Q3 operator-(Q3 o) const { return {x - o.x, y - o.y, z - o.z}; }
    constexpr Q3 operator-() const { return {-x, -y, -z}; }
    constexpr bool operator==(const Q3&) const = default;
};
Q3 q_scale(Q3 v, i64 k); // each times k, Q60
i64 q_dot(Q3 a, Q3 b);
Q3 q_cross(Q3 a, Q3 b);
Q3 q_normalise(Q3 v); // to unit length; (0, 0, 0) stays so

// A point on the unit sphere from a latitude and longitude, and back (nanodegrees).
struct LatLngNd {
    i64 lat = 0, lng = 0;
    constexpr bool operator==(const LatLngNd&) const = default;
};
Q3 unit_at(LatLngNd ll);
LatLngNd lat_lng_of(Q3 unit);
// The angle between two unit vectors, in nanodegrees (0 to 180°).
i64 angle_between_nd(Q3 a, Q3 b);

// A rotation, as its three rows.
struct Rotation {
    Q3 r0{kQ60, 0, 0}, r1{0, kQ60, 0}, r2{0, 0, kQ60};
    Q3 apply(Q3 v) const { return {q_dot(r0, v), q_dot(r1, v), q_dot(r2, v)}; }
    Rotation then(const Rotation& next) const; // this, then next: next * this
    static Rotation about_z(i64 nanodegrees);
    static Rotation about_y(i64 nanodegrees);
};

} // namespace ucbid
