#include "render/globe_renderer.hpp"

#include "core/random.hpp"

#include <SDL3/SDL.h>

#include <algorithm>

namespace ucbid::render {

using view::V3;

namespace {

// map: a view beneath the surface, read as a map: lit evenly enough that the night side reads too
SDL_FColor shade(const view::Rgb& base, V3 n, V3 sun, V3 eye, float fade, bool map) {
    const double l = view::dot(n, sun);
    const double day = view::smoothstep(-0.10, 0.14, l);
    const double diffuse = map ? 0.80 + 0.20 * std::max(l, 0.0) : 0.28 + 0.72 * std::max(l, 0.0);
    // the night side: the ground faint under a deep blue, as by moonlight (the lights of §18.4 come
    // with the built world)
    const double kNight = map ? 0.62 : 0.075;
    double r = base.r * (kNight + (diffuse - kNight) * day) + 0.010 * (1 - day);
    double g = base.g * (kNight + (diffuse - kNight) * day) + 0.016 * (1 - day);
    double b = base.b * (kNight + (diffuse - kNight) * day) + 0.040 * (1 - day);
    // the air seen edge-on near the limb, blue on the day side
    const V3 v = view::normalise(eye - n);
    const double f = 1 - std::max(view::dot(n, v), 0.0);
    const double air = f * f * f * (0.15 + 0.85 * view::smoothstep(-0.25, 0.30, l)) * 0.6;
    r += 0.22 * air;
    g += 0.42 * air;
    b += 0.85 * air;
    return {static_cast<float>(std::min(r, 1.0)) * fade, static_cast<float>(std::min(g, 1.0)) * fade,
            static_cast<float>(std::min(b, 1.0)) * fade, 1.0f};
}

SDL_Vertex vertex(float x, float y, SDL_FColor c) {
    SDL_Vertex v{};
    v.position = {x, y};
    v.color = c;
    return v;
}

// A soft disc: a fan from a centre colour out to a transparent edge.
void glow(std::vector<SDL_Vertex>& out, std::vector<int>& idx, float cx, float cy, float radius, SDL_FColor centre) {
    const int base = static_cast<int>(out.size());
    out.push_back(vertex(cx, cy, centre));
    constexpr int kSides = 40;
    for (int i = 0; i <= kSides; ++i) {
        const double a = 2 * view::kPi * i / kSides;
        out.push_back(vertex(cx + radius * static_cast<float>(std::cos(a)), cy + radius * static_cast<float>(std::sin(a)),
                             {centre.r, centre.g, centre.b, 0}));
    }
    for (int i = 0; i < kSides; ++i) {
        idx.push_back(base);
        idx.push_back(base + 1 + i);
        idx.push_back(base + 2 + i);
    }
}

} // namespace

GlobeRenderer::GlobeRenderer(const planet::Grid& grid, std::shared_ptr<const view::PlanetLook> look, u64 sky_seed)
    : grid_(grid), verts_(new std::vector<SDL_Vertex>) {
    globes_.resize(static_cast<usize>(view::Layer::Count));
    globes_[0] = std::make_unique<view::GlobeView>(grid, std::move(look));
    // the stars: fixed directions from the seed, brighter ones rarer
    const Seed sky{sky_seed ^ 0x57A25ull};
    auto unit = [&](u64 n) { return static_cast<double>(Rng::at(sky, n) >> 11) / 9007199254740992.0; };
    for (u64 i = 0; i < 2400; ++i) {
        const double z = unit(i * 3) * 2 - 1;
        const double a = unit(i * 3 + 1) * 2 * view::kPi;
        const double s = std::sqrt(1 - z * z);
        stars_.push_back({s * std::cos(a), s * std::sin(a), z});
        const double m = unit(i * 3 + 2);
        star_light_.push_back(static_cast<float>(0.15 + 0.85 * m * m * m * m));
    }
}

GlobeRenderer::~GlobeRenderer() { delete verts_; }

void GlobeRenderer::set_layer(view::Layer layer, std::shared_ptr<const view::PlanetLook> look) {
    const usize i = static_cast<usize>(layer);
    if (i == 0 || i >= globes_.size()) return;
    globes_[i] = look ? std::make_unique<view::GlobeView>(grid_, std::move(look)) : nullptr;
}

void GlobeRenderer::draw(SDL_Renderer* r, const view::Scene& scene, float width, float height, float brightness) {
    stats_ = {};
    if (!scene.globe || scene.fade <= 0) return;
    const view::Frame f = scene.frame(width, height);
    const float fade = scene.fade * brightness;
    std::vector<SDL_Vertex>& verts = *verts_;
    verts.clear();
    index_.clear();
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);

    // the stars, where the globe doesn't hide them
    if (scene.stars) {
        const double sc = std::cos(scene.sky_turn), ss = std::sin(scene.sky_turn);
        for (usize i = 0; i < stars_.size(); ++i) {
            const V3 d{stars_[i].x * sc - stars_[i].y * ss, stars_[i].x * ss + stars_[i].y * sc, stars_[i].z};
            const double b = view::dot(f.eye, d), c = view::dot(f.eye, f.eye) - 1;
            if (b < 0 && b * b - c > 0) continue; // behind the planet
            const auto p = f.project(f.eye + d * 1000.0);
            if (!p || p->x < 0 || p->y < 0 || p->x >= width || p->y >= height) continue;
            const float l = star_light_[i] * fade;
            SDL_SetRenderDrawColorFloat(r, l, l, l * 1.05f, 1);
            SDL_RenderPoint(r, static_cast<float>(p->x), static_cast<float>(p->y));
        }
    }

    // the Sun, when it is in view and not behind the planet
    {
        const V3 d = scene.sun;
        const double b = view::dot(f.eye, d), c = view::dot(f.eye, f.eye) - 1;
        const bool hidden = b < 0 && b * b - c > 0;
        if (!hidden)
            if (const auto p = f.project(f.eye + d * 1000.0)) {
                const float k = static_cast<float>(height) / 1080.0f;
                glow(verts, index_, static_cast<float>(p->x), static_cast<float>(p->y), 260 * k, {1.0f * fade, 0.85f * fade, 0.55f * fade, 0.35f});
                glow(verts, index_, static_cast<float>(p->x), static_cast<float>(p->y), 60 * k, {1.0f * fade, 0.97f * fade, 0.9f * fade, 1});
            }
    }

    // the atmosphere's rim: a band from the limb outwards, bright on the day side
    {
        const double e = view::length(f.eye);
        const V3 ed = f.eye * (1.0 / e);
        V3 u = view::normalise(view::cross(ed, std::fabs(ed.z) < 0.9 ? V3{0, 0, 1} : V3{1, 0, 0}));
        const V3 v = view::cross(ed, u);
        const double ring = std::sqrt(std::max(0.0, 1 - 1 / (e * e)));
        constexpr int kSides = 160;
        std::vector<int> inner(kSides + 1, -1), outer(kSides + 1, -1);
        for (int i = 0; i <= kSides; ++i) {
            const double a = 2 * view::kPi * i / kSides;
            const V3 q = ed * (1 / e) + (u * std::cos(a) + v * std::sin(a)) * ring;
            const auto pi = f.project(q);
            const auto po = f.project(q * 1.018);
            if (!pi || !po) continue;
            const double lit = view::smoothstep(-0.30, 0.35, view::dot(q, scene.sun));
            const SDL_FColor c{0.30f * fade, 0.55f * fade, 1.0f * fade, static_cast<float>(0.15 + 0.65 * lit)};
            inner[i] = static_cast<int>(verts.size());
            verts.push_back(vertex(static_cast<float>(pi->x), static_cast<float>(pi->y), c));
            outer[i] = static_cast<int>(verts.size());
            verts.push_back(vertex(static_cast<float>(po->x), static_cast<float>(po->y), {c.r, c.g, c.b, 0}));
        }
        for (int i = 0; i < kSides; ++i) {
            if (inner[i] < 0 || inner[i + 1] < 0) continue;
            index_.insert(index_.end(), {inner[i], outer[i], outer[i + 1], inner[i], outer[i + 1], inner[i + 1]});
        }
    }
    if (!index_.empty())
        SDL_RenderGeometry(r, nullptr, verts.data(), static_cast<int>(verts.size()), index_.data(),
                           static_cast<int>(index_.size()));
    verts.clear();
    index_.clear();

    // the cells: those split first, beneath, then the ones drawn
    const usize li = static_cast<usize>(scene.layer);
    view::GlobeView& globe = li < globes_.size() && globes_[li] ? *globes_[li] : *globes_[0];
    const bool map = &globe != globes_[0].get();
    globe.collect(f, scene.detail, under_, cells_);
    stats_.under = under_.size();
    stats_.cells = cells_.size();
    std::vector<SDL_FPoint> pts;
    auto add = [&](const view::CellShape& s) {
        const auto pc = f.project(s.centre);
        if (!pc) return;
        pts.clear();
        for (const V3& c : s.corners) {
            const auto p = f.project(c);
            if (!p) return;
            pts.push_back({static_cast<float>(p->x), static_cast<float>(p->y)});
        }
        const int base = static_cast<int>(verts.size());
        verts.push_back(vertex(static_cast<float>(pc->x), static_cast<float>(pc->y), shade(s.colour, s.centre, scene.sun, f.eye, fade, map)));
        for (usize i = 0; i < s.corners.size(); ++i)
            verts.push_back(vertex(pts[i].x, pts[i].y, shade(s.corner_colours[i], s.corners[i], scene.sun, f.eye, fade, map)));
        const int n = static_cast<int>(s.corners.size());
        for (int i = 0; i < n; ++i) index_.insert(index_.end(), {base, base + 1 + i, base + 1 + (i + 1) % n});
        stats_.finest = std::max(stats_.finest, s.resolution);
    };
    for (const view::CellShape* s : under_) add(*s);
    for (const view::CellShape* s : cells_) add(*s);
    stats_.triangles = index_.size() / 3;
    if (!index_.empty())
        SDL_RenderGeometry(r, nullptr, verts.data(), static_cast<int>(verts.size()), index_.data(),
                           static_cast<int>(index_.size()));

    // the cells' edges, close up, and the cell under the cursor
    auto outline = [&](const view::CellShape& s) {
        pts.clear();
        for (const V3& c : s.corners) {
            const auto p = f.project(c);
            if (!p) return false;
            pts.push_back({static_cast<float>(p->x), static_cast<float>(p->y)});
        }
        if (pts.empty()) return false;
        pts.push_back(pts.front());
        SDL_RenderLines(r, pts.data(), static_cast<int>(pts.size()));
        return true;
    };
    if (scene.grid_lines) {
        SDL_SetRenderDrawColorFloat(r, 0.75f, 0.95f, 1.0f, 0.16f * fade);
        for (const view::CellShape* s : cells_) outline(*s);
    }
    if (scene.pit) draw_pit(r, f, scene, fade);
    if (scene.highlight != planet::kNoCell) {
        SDL_SetRenderDrawColorFloat(r, 0.91f, 0.66f, 0.28f, fade);
        outline(globe.shape(scene.highlight));
    }
}

} // namespace ucbid::render
