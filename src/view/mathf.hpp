// view: small vector maths for drawing (DESIGN.md §16.2: render).
//
// The view module is the drawing side's own arithmetic, with no SDL, so it can be tested anywhere:
// the camera, the Sun, which cells are in sight. It uses floating point freely, as drawing may
// (§16.3); nothing here is ever part of the simulation's state.
#pragma once

#include <cmath>

namespace ucbid::view {

constexpr double kPi = 3.14159265358979323846;

struct V3 {
    double x = 0, y = 0, z = 0;
    constexpr V3 operator+(V3 o) const { return {x + o.x, y + o.y, z + o.z}; }
    constexpr V3 operator-(V3 o) const { return {x - o.x, y - o.y, z - o.z}; }
    constexpr V3 operator*(double k) const { return {x * k, y * k, z * k}; }
    constexpr V3 operator-() const { return {-x, -y, -z}; }
};

constexpr double dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
constexpr V3 cross(V3 a, V3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline double length(V3 a) { return std::sqrt(dot(a, a)); }
inline V3 normalise(V3 a) {
    const double l = length(a);
    return l > 0 ? a * (1.0 / l) : V3{0, 0, 1};
}

// Rotates v about the unit axis by the angle (Rodrigues).
inline V3 rotate(V3 v, V3 axis, double angle) {
    const double c = std::cos(angle), s = std::sin(angle);
    return v * c + cross(axis, v) * s + axis * (dot(axis, v) * (1 - c));
}

// A direction on the unit sphere from latitude and longitude (radians): x towards 0° 0°, z north.
inline V3 unit_from(double lat, double lng) {
    return {std::cos(lat) * std::cos(lng), std::cos(lat) * std::sin(lng), std::sin(lat)};
}
inline double lat_of(V3 u) { return std::atan2(u.z, std::sqrt(u.x * u.x + u.y * u.y)); }
inline double lng_of(V3 u) { return std::atan2(u.y, u.x); }

inline double clampd(double v, double lo, double hi) { return v < lo ? lo : v > hi ? hi : v; }
inline double smoothstep(double a, double b, double x) {
    const double t = clampd((x - a) / (b - a), 0, 1);
    return t * t * (3 - 2 * t);
}

} // namespace ucbid::view
