#include "view/camera.hpp"
#include "view/scene.hpp"

#include <algorithm>

namespace ucbid::view {

std::optional<Frame::Projected> Frame::project(V3 p) const {
    const V3 d = p - eye;
    const double z = dot(d, forward);
    if (z <= near) return std::nullopt;
    return Projected{width / 2 + focal * dot(d, right) / z, height / 2 - focal * dot(d, up) / z, z};
}

V3 Frame::ray(double sx, double sy) const {
    return normalise(forward + right * ((sx - width / 2) / focal) + up * ((height / 2 - sy) / focal));
}

std::optional<V3> Frame::pick(double sx, double sy) const {
    const V3 d = ray(sx, sy);
    // |eye + t d|² = 1
    const double b = dot(eye, d), c = dot(eye, eye) - 1;
    const double disc = b * b - c;
    if (disc < 0) return std::nullopt;
    const double t = -b - std::sqrt(disc);
    if (t <= 0) return std::nullopt;
    return normalise(eye + d * t);
}

V3 Frame::grab(double sx, double sy) const {
    if (const auto hit = pick(sx, sy)) return *hit;
    const V3 d = ray(sx, sy);
    const double dist = length(eye);
    const V3 e = eye * (1.0 / dist);
    // the direction across the view towards the cursor, as seen from the planet's centre
    V3 u = d - e * dot(d, e);
    if (length(u) < 1e-12) u = up; // (the cursor straight away from the planet)
    u = normalise(u);
    // the edge seen from the eye: the planet's angular radius, and the angle out to the edge from the
    // centre, at the planet's centre
    const double seen = std::asin(std::min(1.0, 1.0 / dist));
    const double edge = std::acos(std::min(1.0, 1.0 / dist));
    const double off = std::acos(clampd(dot(d, -e), -1, 1)) - seen; // how far beyond the edge, as seen
    const double beyond = std::max(0.0, off) / std::max(seen, 1e-6) * (kPi / 2);
    const double a = std::min(edge + beyond, kPi - 0.01);
    return normalise(e * std::cos(a) + u * std::sin(a));
}

bool Frame::sees(V3 centre, double radius) const {
    const V3 d = centre - eye;
    const double z = dot(d, forward);
    if (z < -radius) return false;
    // the four side planes of the view, each through the eye
    const double tx = (width / 2) / focal, ty = (height / 2) / focal;
    const V3 planes[4] = {
        normalise(forward * tx - right),  // right edge: inside when dot >= 0
        normalise(forward * tx + right),  // left edge
        normalise(forward * ty - up),     // top
        normalise(forward * ty + up),     // bottom
    };
    for (const V3& n : planes)
        if (dot(d, n) < -radius) return false;
    return true;
}

Frame GlobeCamera::frame(double width, double height) const {
    const V3 p = unit_from(lat, lng);
    const V3 pole{0, 0, 1};
    V3 east = cross(pole, p);
    east = length(east) < 1e-9 ? V3{0, 1, 0} : normalise(east);
    const V3 north = cross(p, east);
    const V3 ahead = north * std::cos(heading) + east * std::sin(heading); // on the ground, screen-up
    const double a = height_km / kEarthRadiusKm;

    Frame f;
    f.eye = p + (p * std::cos(tilt) - ahead * std::sin(tilt)) * a;
    f.forward = -p * std::cos(tilt) + ahead * std::sin(tilt);
    f.up = ahead * std::cos(tilt) + p * std::sin(tilt);
    f.right = cross(f.forward, f.up);
    f.width = width;
    f.height = height;
    f.focal = (height / 2) / std::tan(fov / 2);
    f.near = a * 1e-3;
    return f;
}

V3 rotate_between(V3 p, V3 u, V3 v) {
    const V3 axis = cross(u, v);
    const double s = length(axis), c = dot(u, v);
    if (s < 1e-12) return p;
    return rotate(p, axis * (1.0 / s), std::atan2(s, c));
}

void GlobeCamera::drag_to(V3 grabbed, double sx, double sy, double width, double height) {
    // The cursor shows some point `now`; turn the whole camera rigidly about the planet's centre by the
    // rotation that takes `now` to `grabbed`, and the cursor shows `grabbed`. The place looked at and the
    // direction ahead turn with it, so the heading is kept relative to the camera, not to north. (The
    // tilt is unchanged by a rigid turn.) Repeated a few times for the poles' clamp.
    for (int i = 0; i < 4; ++i) {
        const Frame f = frame(width, height);
        const V3 now = f.grab(sx, sy);
        const V3 axis = cross(now, grabbed);
        const double s = length(axis), c = dot(now, grabbed);
        if (s < 1e-14) return;
        const V3 k = axis * (1.0 / s);
        const double angle = std::atan2(s, c);

        const V3 p = unit_from(lat, lng);
        const V3 pole{0, 0, 1};
        V3 east = cross(pole, p);
        east = length(east) < 1e-9 ? V3{0, 1, 0} : normalise(east);
        const V3 north = cross(p, east);
        const V3 ahead = north * std::cos(heading) + east * std::sin(heading);

        const V3 p2 = normalise(rotate(p, k, angle));
        const V3 ahead2 = rotate(ahead, k, angle);
        lat = lat_of(p2);
        lng = lng_of(p2);
        V3 east2 = cross(pole, p2);
        east2 = length(east2) < 1e-9 ? V3{0, 1, 0} : normalise(east2);
        const V3 north2 = cross(p2, east2);
        heading = std::atan2(dot(ahead2, east2), dot(ahead2, north2));
        clamp();
        if (angle < 1e-12) break;
    }
}

void GlobeCamera::zoom_at(double factor, double sx, double sy, double width, double height) {
    const auto before = frame(width, height).pick(sx, sy);
    set_height(height_km * factor);
    if (before) drag_to(*before, sx, sy, width, height);
}

void GlobeCamera::orbit(double dturn, double dtilt) {
    heading += dturn;
    tilt += dtilt;
    clamp();
}

void GlobeCamera::move(double right, double forward) {
    // a share of the ground the view covers, so it feels the same at every height
    const double span = (height_km / kEarthRadiusKm) * std::tan(fov / 2) * 2;
    const V3 p = unit_from(lat, lng);
    const V3 pole{0, 0, 1};
    V3 east = cross(pole, p);
    east = length(east) < 1e-9 ? V3{0, 1, 0} : normalise(east);
    const V3 north = cross(p, east);
    const V3 ahead = north * std::cos(heading) + east * std::sin(heading);
    const V3 side = cross(ahead, p);
    V3 moved = p;
    if (forward != 0) moved = rotate(moved, side, -forward * span);
    if (right != 0) moved = rotate(moved, ahead, right * span);
    moved = normalise(moved);
    lat = lat_of(moved);
    lng = lng_of(moved);
    clamp();
}

void GlobeCamera::set_height(double km) {
    height_km = km;
    clamp();
}

void GlobeCamera::home() { fly_to(lat, lng, kHomeHeightKm); }

void GlobeCamera::fly_to(double tlat, double tlng, double th, double seconds, double ttilt) {
    fly_from_[0] = lat;
    fly_from_[1] = lng;
    fly_from_[2] = height_km;
    fly_from_[3] = tilt;
    fly_to_[3] = ttilt;
    // the short way round in longitude
    double d = tlng - lng;
    while (d > kPi) d -= 2 * kPi;
    while (d < -kPi) d += 2 * kPi;
    fly_to_[0] = tlat;
    fly_to_[1] = lng + d;
    fly_to_[2] = th;
    fly_total_ = fly_left_ = std::max(seconds, 1e-3) * 1000;
}

void GlobeCamera::update(double ms) {
    if (fly_left_ <= 0) return;
    fly_left_ = std::max(0.0, fly_left_ - ms);
    const double t = smoothstep(0, 1, 1 - fly_left_ / fly_total_);
    lat = fly_from_[0] + (fly_to_[0] - fly_from_[0]) * t;
    lng = fly_from_[1] + (fly_to_[1] - fly_from_[1]) * t;
    // height eases in log space, so a long zoom feels even
    height_km = std::exp(std::log(fly_from_[2]) + (std::log(fly_to_[2]) - std::log(fly_from_[2])) * t);
    if (fly_to_[3] >= 0) tilt = fly_from_[3] + (fly_to_[3] - fly_from_[3]) * t;
    else if (fly_to_[2] >= kHomeHeightKm) tilt *= 0.85;
    clamp();
}

void GlobeCamera::clamp() {
    lat = clampd(lat, -1.5690, 1.5690); // (a hair short of the poles, where north is undefined)
    while (lng > kPi) lng -= 2 * kPi;
    while (lng < -kPi) lng += 2 * kPi;
    height_km = clampd(height_km, kMinHeightKm, kMaxHeightKm);
    // the higher up, the less tilt makes sense: straight down from orbit
    const double max_tilt = limit_tilt ? kMaxTilt * (1 - smoothstep(3000, kHomeHeightKm, height_km)) : kMaxTilt;
    tilt = clampd(tilt, 0, std::max(0.0, max_tilt));
    while (heading > kPi) heading -= 2 * kPi;
    while (heading < -kPi) heading += 2 * kPi;
}

Frame look_at(const FreeView& v, double width, double height) {
    Frame f;
    f.eye = v.eye;
    f.forward = normalise(v.target - v.eye);
    f.right = normalise(cross(f.forward, v.up));
    f.up = cross(f.right, f.forward);
    f.width = width;
    f.height = height;
    f.focal = (height / 2) / std::tan(v.fov / 2);
    f.near = std::max(length(v.eye) - 1, 1e-4) * 1e-3;
    return f;
}

} // namespace ucbid::view

namespace ucbid::view {

const char* layer_name(Layer layer) {
    switch (layer) {
    case Layer::Surface: return "Surface";
    case Layer::Geology: return "Geology";
    case Layer::Heat: return "Heat";
    case Layer::Provenance: return "Provenance";
    default: return "";
    }
}

} // namespace ucbid::view
