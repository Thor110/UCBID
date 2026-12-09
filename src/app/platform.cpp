#include "app/platform.hpp"

#include "core/text.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <set>

namespace ucbid::app {

namespace {

SDL_DisplayID display_for(const ui::Settings& s) {
    int count = 0;
    SDL_DisplayID* ids = SDL_GetDisplays(&count);
    SDL_DisplayID id = SDL_GetPrimaryDisplay();
    const i64 want = s.get_int("display.screen");
    if (ids && want >= 0 && want < count) id = ids[want];
    SDL_free(ids);
    return id;
}

std::string refresh_text(float hz) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%.2f", static_cast<double>(hz));
    std::string s = buf;
    while (s.back() == '0') s.pop_back();
    if (s.back() == '.') s.pop_back();
    return s;
}

bool parse_resolution(const std::string& text, int& w, int& h) {
    const usize x = text.find('x');
    if (x == std::string::npos) return false;
    const auto a = parse_i64(text.substr(0, x)), b = parse_i64(text.substr(x + 1));
    if (!a || !b || *a < 320 || *b < 200 || *a > 16384 || *b > 16384) return false;
    w = static_cast<int>(*a);
    h = static_cast<int>(*b);
    return true;
}

} // namespace

std::string input_name(const SDL_Event& e) {
    switch (e.type) {
    case SDL_EVENT_KEY_DOWN:
        if (e.key.repeat) return {};
        return SDL_GetScancodeName(e.key.scancode);
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
        switch (e.button.button) {
        case SDL_BUTTON_LEFT: return "Mouse Left";
        case SDL_BUTTON_MIDDLE: return "Mouse Middle";
        case SDL_BUTTON_RIGHT: return "Mouse Right";
        default: return "Mouse " + std::to_string(e.button.button);
        }
    default: return {};
    }
}

void detect_first_start(ui::Settings& s) {
    const SDL_DisplayID id = SDL_GetPrimaryDisplay();
    int count = 0;
    SDL_DisplayID* ids = SDL_GetDisplays(&count);
    for (int i = 0; ids && i < count; ++i)
        if (ids[i] == id) s.set("display.screen", std::to_string(i));
    SDL_free(ids);

    if (const SDL_DisplayMode* m = SDL_GetDesktopDisplayMode(id)) {
        // the native size in pixels, not the scaled one
        const int w = static_cast<int>(std::lround(static_cast<float>(m->w) * m->pixel_density));
        const int h = static_cast<int>(std::lround(static_cast<float>(m->h) * m->pixel_density));
        s.set("display.resolution", std::to_string(w) + "x" + std::to_string(h));
        if (m->refresh_rate > 0) s.set("display.refresh_rate", refresh_text(m->refresh_rate));
    }
    s.set("display.window_mode", "borderless");

    const float scale = SDL_GetDisplayContentScale(id);
    if (scale > 0) {
        const i64 pct = std::clamp<i64>(static_cast<i64>(std::lround(scale * 10.0f)) * 10, 50, 300);
        s.set("interface.ui_scale", std::to_string(pct));
    }

    int nloc = 0;
    if (SDL_Locale** loc = SDL_GetPreferredLocales(&nloc)) {
        if (nloc > 0 && loc[0]->language) {
            std::string lang = loc[0]->language;
            if (loc[0]->country) lang += std::string("-") + loc[0]->country;
            s.set("interface.language", lang);
        }
        SDL_free(loc);
    }
}

std::string graphics_test(SDL_Renderer* r) {
    const char* name = SDL_GetRendererName(r);
    if (name && std::string(name) == "software") return "low";
    int vsync = 0;
    SDL_GetRenderVSync(r, &vsync);
    SDL_SetRenderVSync(r, 0);
    int w = 0, h = 0;
    SDL_GetCurrentRenderOutputSize(r, &w, &h);
    // Drawn off the screen, into a texture the window's size, so the player never sees it.
    SDL_Texture* target = SDL_CreateTexture(r, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET, std::max(1, w), std::max(1, h));
    if (target) SDL_SetRenderTarget(r, target);
    // Two seconds at most of thousands of translucent rectangles: a rough measure of fill rate.
    const SDL_Rect one_pixel{0, 0, 1, 1}; // reading one back makes the card finish the frame
    const Uint64 start = SDL_GetTicksNS();
    int frames = 0;
    while (frames < 120 && SDL_GetTicksNS() - start < 2000000000ull) {
        SDL_SetRenderDrawColor(r, 8, 14, 20, 255);
        SDL_RenderClear(r);
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
        for (int i = 0; i < 4000; ++i) {
            SDL_SetRenderDrawColor(r, 64, 196, 200, 24);
            const float x = static_cast<float>((i * 37) % std::max(1, w)), y = static_cast<float>((i * 91) % std::max(1, h));
            const SDL_FRect rect{x, y, static_cast<float>(w) / 6, static_cast<float>(h) / 6};
            SDL_RenderFillRect(r, &rect);
        }
        // (off the screen there is nothing to present: wait for the drawing to finish instead)
        SDL_FlushRenderer(r);
        if (target) {
            if (SDL_Surface* px = SDL_RenderReadPixels(r, &one_pixel)) SDL_DestroySurface(px);
        } else {
            SDL_RenderPresent(r);
        }
        ++frames;
    }
    if (target) {
        SDL_SetRenderTarget(r, nullptr);
        SDL_DestroyTexture(target);
    }
    const double ms = static_cast<double>(SDL_GetTicksNS() - start) / 1e6 / std::max(1, frames);
    SDL_SetRenderVSync(r, vsync);
    if (ms < 4) return "ultra";
    if (ms < 9) return "high";
    if (ms < 20) return "medium";
    return "low";
}

std::vector<std::string> resolution_choices(const ui::Settings& s) {
    std::vector<std::string> out{"auto"};
    int count = 0;
    SDL_DisplayMode** modes = SDL_GetFullscreenDisplayModes(display_for(s), &count);
    std::set<std::pair<int, int>, std::greater<>> seen;
    for (int i = 0; modes && i < count; ++i) {
        const int w = static_cast<int>(std::lround(static_cast<float>(modes[i]->w) * modes[i]->pixel_density));
        const int h = static_cast<int>(std::lround(static_cast<float>(modes[i]->h) * modes[i]->pixel_density));
        seen.insert({w, h});
    }
    SDL_free(modes);
    for (auto [w, h] : seen) out.push_back(std::to_string(w) + "x" + std::to_string(h));
    return out;
}

std::vector<std::string> refresh_choices(const ui::Settings& s) {
    std::vector<std::string> out{"auto"};
    int count = 0;
    SDL_DisplayMode** modes = SDL_GetFullscreenDisplayModes(display_for(s), &count);
    std::set<float, std::greater<>> rates;
    for (int i = 0; modes && i < count; ++i)
        if (modes[i]->refresh_rate > 0) rates.insert(modes[i]->refresh_rate);
    SDL_free(modes);
    for (float hz : rates) out.push_back(refresh_text(hz));
    return out;
}

void apply_display(SDL_Window* window, SDL_Renderer* renderer, const ui::Settings& s) {
    const SDL_DisplayID id = display_for(s);
    const std::string mode = s.get("display.window_mode");
    int w = 0, h = 0;
    const bool sized = parse_resolution(s.get("display.resolution"), w, h);
    const std::string refresh = s.get("display.refresh_rate");
    float hz = 0;
    if (const auto v = parse_i64(refresh.substr(0, refresh.find('.')))) hz = static_cast<float>(*v);

    if (mode == "fullscreen") {
        SDL_DisplayMode closest;
        const SDL_DisplayMode* desk = SDL_GetDesktopDisplayMode(id);
        const int cw = sized ? w : (desk ? desk->w : 1920), ch = sized ? h : (desk ? desk->h : 1080);
        if (SDL_GetClosestFullscreenDisplayMode(id, cw, ch, hz, true, &closest))
            SDL_SetWindowFullscreenMode(window, &closest);
        else
            SDL_SetWindowFullscreenMode(window, nullptr);
        SDL_SetWindowFullscreen(window, true);
    } else if (mode == "borderless") {
        SDL_SetWindowFullscreenMode(window, nullptr); // the desktop's own mode: borderless full screen
        SDL_SetWindowPosition(window, static_cast<int>(SDL_WINDOWPOS_CENTERED_DISPLAY(id)),
                              static_cast<int>(SDL_WINDOWPOS_CENTERED_DISPLAY(id)));
        SDL_SetWindowFullscreen(window, true);
    } else {
        SDL_SetWindowFullscreen(window, false);
        if (!sized) {
            SDL_Rect usable{0, 0, 1280, 720};
            SDL_GetDisplayUsableBounds(id, &usable);
            w = usable.w * 4 / 5;
            h = usable.h * 4 / 5;
        } else {
            const float density = SDL_GetWindowPixelDensity(window);
            if (density > 0) {
                w = static_cast<int>(static_cast<float>(w) / density);
                h = static_cast<int>(static_cast<float>(h) / density);
            }
        }
        SDL_SetWindowSize(window, w, h);
        SDL_SetWindowPosition(window, static_cast<int>(SDL_WINDOWPOS_CENTERED_DISPLAY(id)),
                              static_cast<int>(SDL_WINDOWPOS_CENTERED_DISPLAY(id)));
    }
    SDL_SyncWindow(window);
    SDL_SetRenderVSync(renderer, s.get_bool("display.vsync") ? 1 : 0);
}

} // namespace ucbid::app
