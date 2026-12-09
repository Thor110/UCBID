#include "render/renderer2d.hpp"

#include <SDL3/SDL.h>

#include <vector>

namespace ucbid::render {

void draw(SDL_Renderer* r, const ui::DrawList& list) {
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    for (const ui::DrawCmd& c : list.commands()) {
        SDL_SetRenderDrawColor(r, c.colour.r, c.colour.g, c.colour.b, c.colour.a);
        const SDL_FRect rect{c.rect.x, c.rect.y, c.rect.w, c.rect.h};
        switch (c.kind) {
        case ui::DrawCmd::Kind::Fill: SDL_RenderFillRect(r, &rect); break;
        case ui::DrawCmd::Kind::Outline: SDL_RenderRect(r, &rect); break;
        case ui::DrawCmd::Kind::Text:
            // the built-in 8x8 font, scaled; positions are given in scaled units
            SDL_SetRenderScale(r, c.scale, c.scale);
            SDL_RenderDebugText(r, c.rect.x / c.scale, c.rect.y / c.scale, c.text.c_str());
            SDL_SetRenderScale(r, 1, 1);
            break;
        case ui::DrawCmd::Kind::Triangles: {
            std::vector<SDL_Vertex> v(c.verts.size());
            for (usize i = 0; i < v.size(); ++i) {
                const ui::Vtx& s = c.verts[i];
                v[i].position = {s.x, s.y};
                v[i].color = {s.colour.r / 255.0f, s.colour.g / 255.0f, s.colour.b / 255.0f, s.colour.a / 255.0f};
            }
            SDL_RenderGeometry(r, nullptr, v.data(), static_cast<int>(v.size()), nullptr, 0);
            break;
        }
        }
    }
}

} // namespace ucbid::render
