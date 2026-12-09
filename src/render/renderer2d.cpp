#include "render/renderer2d.hpp"

#include <SDL3/SDL.h>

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
        }
    }
}

} // namespace ucbid::render
