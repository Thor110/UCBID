// app: the game's side of SDL: input names, the display, the first start (DESIGN.md §18.1).
#pragma once

#include "ui/settings.hpp"

#include <string>
#include <vector>

union SDL_Event;
struct SDL_Window;
struct SDL_Renderer;

namespace ucbid::app {

// The name of the key or mouse button an event pressed ("Space", "F5", "Mouse Left"), or "" if the
// event pressed nothing. Keys are named by their place on the keyboard (SDL scancodes), so WASD stays
// where it is on any layout.
std::string input_name(const SDL_Event& e);

// The first start (§18.1): the screen's native resolution and refresh rate, borderless full screen,
// the interface scale from the screen's pixel density, the language from the system's. Fills the
// display and interface settings; the graphics preset is chosen afterwards by graphics_test().
void detect_first_start(ui::Settings& settings);

// A few seconds' test of the graphics, choosing a preset: a stand-in until the globe exists to test
// with (roadmap step 3). Returns the preset chosen.
std::string graphics_test(SDL_Renderer* renderer);

// The resolutions and refresh rates the chosen screen offers ("auto" first), for the settings screen.
std::vector<std::string> resolution_choices(const ui::Settings& settings);
std::vector<std::string> refresh_choices(const ui::Settings& settings);

// Puts the window on its screen, in its mode, at its size, as the display settings say.
void apply_display(SDL_Window* window, SDL_Renderer* renderer, const ui::Settings& settings);

} // namespace ucbid::app
