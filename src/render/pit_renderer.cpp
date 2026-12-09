// render: the First Centre's pit and its spoil heap (DESIGN.md §6; roadmap step 6).
//
// SDL's renderer has no depth buffer, so the pit is drawn as a painter would: its triangles that face
// the camera, sorted far to near. The ground round the pit is already drawn; seen from low down, the
// ground's near edge hides the pit's near wall and the floor below it. So the pit's triangles are
// clipped to the rim as the camera sees it: a pixel shows the pit only where its ray crosses the rim's
// plane inside the rim. Each triangle is lit flat from the Sun, and at night by the site's floodlights.
#include "render/globe_renderer.hpp"

#include <SDL3/SDL.h>

#include <algorithm>

namespace ucbid::render {

using view::V3;

namespace {

// Lit by the Sun by day; by night the work goes on under floodlights, warm and dim, from masts round
// the rim (one direction, `flood`, gives the benches their shape).
SDL_FColor lit(const view::Rgb& base, V3 n, V3 site, V3 sun, V3 flood, float fade, bool map) {
    const double l = view::dot(n, sun);
    const double day = view::smoothstep(-0.10, 0.14, view::dot(site, sun));
    const double diffuse = map ? 0.70 + 0.30 * std::max(l, 0.0) : 0.25 + 0.75 * std::max(l, 0.0);
    const double fl = std::max(view::dot(n, flood), 0.0);
    const double night = map ? 0.45 + 0.20 * fl : 0.10 + 0.45 * fl * fl;
    const double warm[3] = {1.0, map ? 1.0 : 0.86, map ? 1.0 : 0.66};
    auto c = [&](float v, int k) {
        return static_cast<float>(std::min(1.0, v * (diffuse * day + night * warm[k] * (1 - day)))) * fade;
    };
    return {c(base.r, 0), c(base.g, 1), c(base.b, 2), 1.0f};
}

struct ScreenPt {
    float x, y;
    SDL_FColor c;
};

} // namespace

void GlobeRenderer::draw_pit(SDL_Renderer* r, const view::Frame& f, const view::Scene& scene, float fade) {
    const view::PitShape& s = *scene.pit;
    if (!f.faces(s.centre)) return;
    constexpr double kR = view::kEarthRadiusKm;
    const double dist_km = view::length(f.eye - s.centre) * kR;

    // the plan's footprint: the rim as designed, a faint line, brighter from far off where it marks the site
    {
        std::vector<SDL_FPoint> ring;
        constexpr int kSides = 96;
        for (int i = 0; i <= kSides; ++i) {
            const auto p = f.project(view::pit_point(s, s.rim_km, 2 * view::kPi * i / kSides, 0));
            if (!p) {
                ring.clear();
                break;
            }
            ring.push_back({static_cast<float>(p->x), static_cast<float>(p->y)});
        }
        if (ring.size() > 1) {
            const float a = dist_km > 400 ? 0.9f : s.rings.empty() ? 0.55f : 0.25f;
            SDL_SetRenderDrawColorFloat(r, 0.91f, 0.66f, 0.28f, a * fade);
            SDL_RenderLines(r, ring.data(), static_cast<int>(ring.size()));
        }
    }
    if (dist_km > 2500) return;

    const int segments = dist_km < 60 ? 192 : dist_km < 400 ? 96 : 48;
    if (s.key != pit_key_ || segments != pit_segments_) {
        view::pit_mesh(s, segments, pit_tris_);
        pit_key_ = s.key;
        pit_segments_ = segments;
    }
    const bool map = scene.layer != view::Layer::Surface;
    const V3 flood = view::normalise(s.centre * 0.75 - s.north * 0.5 - s.east * 0.45);

    // the rim's ellipse on the screen: inside it, a pixel's ray meets the rim's plane within the rim
    const double rim = s.rings.empty() ? 0 : s.rings.front().radius_km;
    const V3 axis = s.centre;
    const V3 eye_flat = f.eye - axis * view::dot(f.eye, axis);
    const bool above = view::length(eye_flat) * kR < rim; // over the pit: nothing round it hides it
    auto inside = [&](double sx, double sy) {
        const V3 d = f.ray(sx, sy);
        const double den = view::dot(d, axis);
        if (den >= 0) return false;
        const double t = view::dot(axis - f.eye, axis) / den;
        if (t <= 0) return false;
        const V3 q = f.eye + d * t - axis;
        return view::length(q) * kR < rim;
    };

    // facing the camera, far to near
    pit_order_.clear();
    for (u32 i = 0; i < pit_tris_.size(); ++i) {
        const view::PitTri& t = pit_tris_[i];
        const V3 mid = (t.p[0] + t.p[1] + t.p[2]) * (1.0 / 3);
        if (view::dot(t.normal, f.eye - mid) <= 0) continue;
        pit_order_.push_back({view::dot(f.eye - mid, f.eye - mid), i});
    }
    std::sort(pit_order_.begin(), pit_order_.end(), [](const auto& a, const auto& b) { return a.first > b.first; });

    std::vector<SDL_Vertex>& verts = *verts_;
    verts.clear();
    index_.clear();
    std::vector<ScreenPt> poly;
    for (const auto& [d, i] : pit_order_) {
        (void)d;
        const view::PitTri& t = pit_tris_[i];
        ScreenPt p[3];
        bool ok = true;
        for (int k = 0; k < 3 && ok; ++k) {
            const auto q = f.project(t.p[k]);
            if (!q) ok = false;
            else p[k] = {static_cast<float>(q->x), static_cast<float>(q->y), {}};
        }
        if (!ok) continue;
        const SDL_FColor c = lit(t.colour, t.normal, s.centre, scene.sun, flood, fade, map);
        poly.clear();
        if (!t.in_pit || above || rim <= 0) {
            for (const ScreenPt& q : p) poly.push_back(q);
        } else {
            bool in[3];
            int n_in = 0;
            for (int k = 0; k < 3; ++k) {
                in[k] = inside(p[k].x, p[k].y);
                if (in[k]) ++n_in;
            }
            if (n_in == 0) continue;
            if (n_in == 3) {
                for (const ScreenPt& q : p) poly.push_back(q);
            } else {
                for (int k = 0; k < 3; ++k) {
                    const ScreenPt& a = p[k];
                    const ScreenPt& b = p[(k + 1) % 3];
                    if (in[k]) poly.push_back(a);
                    if (in[k] != in[(k + 1) % 3]) {
                        // where the edge crosses the rim, by halving
                        float lo = 0, hi = 1;
                        for (int it = 0; it < 14; ++it) {
                            const float m = (lo + hi) / 2;
                            const bool mi = inside(a.x + (b.x - a.x) * m, a.y + (b.y - a.y) * m);
                            ((mi == in[k]) ? lo : hi) = m;
                        }
                        const float m = (lo + hi) / 2;
                        poly.push_back({a.x + (b.x - a.x) * m, a.y + (b.y - a.y) * m, {}});
                    }
                }
            }
        }
        if (poly.size() < 3) continue;
        const int base = static_cast<int>(verts.size());
        for (const ScreenPt& q : poly) {
            SDL_Vertex v{};
            v.position = {q.x, q.y};
            v.color = c;
            verts.push_back(v);
        }
        for (int k = 1; k + 1 < static_cast<int>(poly.size()); ++k) index_.insert(index_.end(), {base, base + k, base + k + 1});
    }
    stats_.pit_triangles = index_.size() / 3;
    if (!index_.empty())
        SDL_RenderGeometry(r, nullptr, verts.data(), static_cast<int>(verts.size()), index_.data(),
                           static_cast<int>(index_.size()));
    verts.clear();
    index_.clear();
}

} // namespace ucbid::render
