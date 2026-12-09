// render: the globe (DESIGN.md §9, §18.4), drawn with SDL's renderer.
//
// The cells in sight (view::GlobeView) are drawn as fans of triangles, lit corner by corner from the
// Sun so the line between day and night is soft; then the thin blue of the atmosphere round the edge,
// the stars behind, and the Sun when it is in view. SDL's renderer draws on every system and every
// graphics card, the software one included; the close-up world, which needs depth, moves to SDL_GPU
// when it comes (roadmap step 6).
#pragma once

#include "view/globe.hpp"
#include "view/scene.hpp"

#include <memory>
#include <vector>

struct SDL_Renderer;
struct SDL_Vertex;

namespace ucbid::render {

class GlobeRenderer {
public:
    // The stars are placed from sky_seed.
    GlobeRenderer(const planet::Grid& grid, std::shared_ptr<const view::PlanetLook> look, u64 sky_seed);
    ~GlobeRenderer();

    void draw(SDL_Renderer* r, const view::Scene& scene, float width, float height, float brightness);

    // What the last frame drew (for the settings screen and the checks).
    struct Stats {
        usize cells = 0, under = 0, triangles = 0;
        int finest = 0;
    };
    const Stats& stats() const { return stats_; }
    view::GlobeView& globe() { return *globes_[0]; }

    // The look of a view beneath the surface (§9.6); each keeps its own cells, so switching back is
    // instant. Null takes it away (the scene then shows the surface).
    void set_layer(view::Layer layer, std::shared_ptr<const view::PlanetLook> look);

private:
    const planet::Grid& grid_;
    std::vector<std::unique_ptr<view::GlobeView>> globes_; // by layer; [0], the surface, always there
    std::vector<view::V3> stars_;
    std::vector<float> star_light_;
    std::vector<SDL_Vertex>* verts_;
    std::vector<int> index_;
    std::vector<const view::CellShape*> under_, cells_;
    Stats stats_;
};

} // namespace ucbid::render
