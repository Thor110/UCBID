// view: the globe's camera (DESIGN.md §18.3).
//
// The camera looks at a point on the ground (its latitude and longitude) from a height above it, turned
// by a heading and tilted from straight down. The globe has radius 1 here; heights are in kilometres.
// The mouse turns the globe so the point under the cursor stays under it, the wheel zooms towards the
// cursor, the middle button turns and tilts; the keys move, turn, tilt and zoom (§18.3).
#pragma once

#include "view/mathf.hpp"

#include <optional>

namespace ucbid::view {

constexpr double kEarthRadiusKm = 6371.007180918475;

// What the camera sees this frame, in the globe's own space (radius 1).
struct Frame {
    V3 eye, forward, right, up;
    double focal = 1;  // pixels per unit at distance 1
    double width = 1, height = 1;
    double near = 1e-4;

    struct Projected {
        double x, y, depth;
    };
    // Where a point lands on the screen; nothing if it is behind the camera.
    std::optional<Projected> project(V3 p) const;
    // The ray through a pixel, and the point of the globe it meets first.
    V3 ray(double sx, double sy) const;
    std::optional<V3> pick(double sx, double sy) const;
    // A point of the globe for every pixel, for turning the globe with the mouse: the picked point on
    // the globe; off it, the point on the edge nearest the cursor, carried on round the far side the
    // further the cursor is beyond the edge (a globe's radius further on the screen, a quarter turn
    // further round). So a drag keeps turning the globe wherever the cursor goes.
    V3 grab(double sx, double sy) const;
    // Whether a point of the globe faces the camera (is on the near side of the horizon).
    bool faces(V3 unit) const { return dot(unit, eye) > 1.0; }
    // Whether a sphere is at least partly inside the view.
    bool sees(V3 centre, double radius) const;
};

class GlobeCamera {
public:
    static constexpr double kMinHeightKm = 2;
    static constexpr double kMaxHeightKm = 60000;
    static constexpr double kHomeHeightKm = 14000; // the whole Earth in view
    static constexpr double kMaxTilt = 1.30;       // radians from straight down (about 75°)

    double lat = 0.35, lng = 0.15; // the point looked at, radians
    double heading = 0;            // radians, 0 = north up
    double tilt = 0;               // radians from straight down
    double height_km = kHomeHeightKm;
    double fov = 0.75; // vertical field of view, radians (about 43°)
    // The player's camera may tilt less the higher it is (straight down from orbit); the menu's and the
    // opening's cameras are free to look past the planet.
    bool limit_tilt = true;

    Frame frame(double width, double height) const;

    // The mouse (§18.3).
    // Turns the globe so that `grabbed` (a point of the globe) comes under the cursor at (sx, sy), as
    // Frame::grab places it: on the globe or anywhere off it.
    void drag_to(V3 grabbed, double sx, double sy, double width, double height);
    // Zooms by a factor (below 1 in, above 1 out), keeping the point under the cursor in place.
    void zoom_at(double factor, double sx, double sy, double width, double height);
    // Turns (dx) and tilts (dy) the camera, in radians.
    void orbit(double dturn, double dtilt);

    // The keys (§18.3): moves across the ground, in screen directions, by a share of the view's width.
    void move(double right, double forward);
    void set_height(double km);
    // Back out to the whole globe (Home), keeping the place looked at.
    void home();

    // Eases towards a target over time (Home, a double click); `ms` of real time. A tilt of 0 or more is
    // eased to as well (as the height allows); a negative one leaves the tilt as it is.
    void fly_to(double target_lat, double target_lng, double target_height_km, double seconds = 0.6,
                double target_tilt = -1);
    void update(double ms);
    bool flying() const { return fly_left_ > 0; }
    void clamp_now() { clamp(); }

private:
    double fly_from_[4]{}, fly_to_[4]{-1, -1, -1, -1};
    double fly_total_ = 0, fly_left_ = 0;
    void clamp();
};

// Turns u to v about the axis between them: the shortest rotation.
V3 rotate_between(V3 p, V3 u, V3 v);

} // namespace ucbid::view
