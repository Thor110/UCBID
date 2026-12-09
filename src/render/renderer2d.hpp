// render: draws the interface's DrawList with SDL (DESIGN.md §16.2).
//
// For now through SDL's 2D renderer, which SDL runs on the platform's own graphics API. The globe, the
// cut-aways and the close-up world come with SDL_GPU from roadmap step 3; the interface will then be
// drawn on top of them by the same DrawList.
#pragma once

#include "ui/draw.hpp"

struct SDL_Renderer;

namespace ucbid::render {

void draw(SDL_Renderer* renderer, const ui::DrawList& list);

} // namespace ucbid::render
