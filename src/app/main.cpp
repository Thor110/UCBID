// The game (DESIGN.md §16.2: app). Opens the window, keeps the settings, turns SDL's events into the
// interface's input, and draws what the interface asks for.
#define SDL_MAIN_USE_CALLBACKS 1
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include "app/platform.hpp"
#include "core/text.hpp"
#include "gen/geology.hpp"
#include "planet/earth.hpp"
#include "render/globe_renderer.hpp"
#include "render/renderer2d.hpp"
#include "ui/screens.hpp"

#include <atomic>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <thread>
#include <memory>
#include <string>

using namespace ucbid;

namespace {

constexpr const char* kVersion = "0.1.0";

struct App {
    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;
    std::string pref; // the player's own folder (SDL's preference path), ending in a separator

    ui::Settings settings;
    ui::Bindings bindings;
    std::unique_ptr<ui::Interface> ui;
    JobSystem jobs{0};
    std::unique_ptr<record::Session> session;
    std::unique_ptr<planet::Grid> grid = planet::make_h3_grid();
    std::unique_ptr<planet::EarthMap> earth;        // the Earth anchor (data/earth.anchor), if found
    std::shared_ptr<const view::PlanetLook> earth_look;

    // The Earth loads on a thread of its own while the window shows how it is getting on.
    struct Loader {
        std::thread worker;
        std::atomic<int> step{0};
        std::atomic<bool> done{false};
        std::atomic<Uint64> step_began{0};
        Uint64 began = 0;
        std::string path, error;
        std::unique_ptr<planet::EarthMap> map;
        std::shared_ptr<view::EarthLook> look;
    };
    std::unique_ptr<Loader> loading;
    std::unique_ptr<render::GlobeRenderer> globe; // remade when the planet changes
    u64 globe_seed = 0;
    // The geological columns of the game's world (step 5): the anchor joined to its seed, remade when the
    // seed changes; and whether the renderer has the views made from them.
    std::shared_ptr<const gen::Geology> geology;
    u64 geology_seed = 0;
    bool layers_ready = false;
    i64 frames_drawn = 0;

    ui::UiInput input;
    ui::UiContext ctx;
    ui::DrawList draw;
    Uint64 last_ns = 0;
    i64 since_autosave_ms = 0;
    int autosave_next = 0;

    // For the build's checks (ci/steps/03-game-runs.sh): --frames N quits after N frames, and
    // --new-game starts a game straight away, so the game screen is drawn too.
    i64 frames_left = -1;
    bool start_new_game = false;

    std::string settings_path() const { return pref + "settings.txt"; }
    std::string saves_dir() const { return pref + "saves/"; }
};

void save_settings(App& a) {
    if (!write_text_file(a.settings_path(), a.settings.to_text()))
        SDL_Log("could not write %s", a.settings_path().c_str());
}

void refresh_choices(App& a) {
    a.ctx.choices["display.resolution"] = app::resolution_choices(a.settings);
    a.ctx.choices["display.refresh_rate"] = app::refresh_choices(a.settings);
}

bool save_game(App& a, const std::string& name) {
    if (!a.session) return false;
    std::error_code ec;
    std::filesystem::create_directories(std::filesystem::path(std::u8string(
                                            reinterpret_cast<const char8_t*>(a.saves_dir().data()), a.saves_dir().size())),
                                        ec);
    return write_text_file(a.saves_dir() + name, a.session->save().to_text());
}

void load_game(App& a, const std::string& name) {
    std::string text, error;
    if (!read_text_file(a.saves_dir() + name, text)) {
        a.ui->status("No saved game to load.");
        return;
    }
    record::DecisionLog log;
    if (!record::DecisionLog::parse(text, log, &error)) {
        a.ui->status("Could not load: " + error);
        return;
    }
    auto s = record::Session::replay(log, &error, &a.jobs);
    if (!s) {
        a.ui->status("Could not load: " + error);
        return;
    }
    a.session = std::make_unique<record::Session>(std::move(*s));
    a.ui->set_session(a.session.get());
    a.ui->show(ui::Interface::Screen::Game);
    a.ui->status("Loaded: " + format_game_time(a.session->world().time()));
}

void screenshot(App& a) {
    SDL_Surface* shot = SDL_RenderReadPixels(a.renderer, nullptr);
    if (!shot) return;
    const std::string dir = a.pref + "screenshots/";
    SDL_CreateDirectory(dir.c_str());
    const std::string path = dir + "ucbid-" + std::to_string(SDL_GetTicks()) + ".png";
    a.ui->status(SDL_SavePNG(shot, path.c_str()) ? "Screenshot saved: " + path : "Could not save the screenshot.");
    SDL_DestroySurface(shot);
}

// The steps of loading the Earth, as the loading screen names them.
const std::vector<std::string> kLoadingSteps{
    "Reading the Earth (data/earth.anchor)",
    "Checking its 2,016,842 cells and their digest",
    "Joining it to the hexagonal grid; drawing up the sectors",
    "Averaging the land and sea for the views from afar",
};

// The Earth anchor: beside the game (the build copies it there), or in the source tree's data folder.
// Found here; loaded on a thread of its own (finish_loading takes it when it is done).
void start_loading(App& a) {
    auto l = std::make_unique<App::Loader>();
    l->began = SDL_GetTicksNS();
    l->step_began = l->began;
    std::vector<std::string> places;
    if (const char* base = SDL_GetBasePath()) places.push_back(std::string(base) + "data/earth.anchor");
    places.push_back("data/earth.anchor");
#ifdef UCBID_SOURCE_DIR
    places.push_back(std::string(UCBID_SOURCE_DIR) + "/data/earth.anchor");
#endif
    for (const std::string& p : places)
        if (std::filesystem::exists(p)) {
            l->path = p;
            break;
        }
    App::Loader* raw = l.get();
    const planet::Grid* grid = a.grid.get();
    l->worker = std::thread([raw, grid] {
        auto next = [raw] {
            raw->step_began = SDL_GetTicksNS();
            ++raw->step;
        };
        if (raw->path.empty()) {
            raw->error = "data/earth.anchor was not found";
            raw->done = true;
            return;
        }
        std::vector<u8> bytes;
        {
            std::ifstream f(raw->path, std::ios::binary);
            bytes.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
        }
        next();
        planet::EarthLoad l2 = planet::decode_earth(bytes, *grid);
        bytes = {};
        if (!l2.earth) {
            raw->error = raw->path + ": " + l2.error;
            raw->done = true;
            return;
        }
        next();
        raw->map = std::make_unique<planet::EarthMap>(*grid, std::move(*l2.earth));
        next();
        raw->look = std::make_shared<view::EarthLook>(*raw->map);
        next();
        raw->done = true;
    });
    a.loading = std::move(l);
}

// When the Earth has loaded: hands it to the interface, and the opening begins.
void finish_loading(App& a) {
    App::Loader& l = *a.loading;
    l.worker.join();
    if (l.map) {
        a.earth = std::move(l.map);
        a.earth_look = std::move(l.look);
        SDL_Log("the Earth: %s, %zu cells, %zu sectors, loaded in %.0f ms", l.path.c_str(), a.earth->size(),
                a.earth->sectors().size(), static_cast<double>(SDL_GetTicksNS() - l.began) / 1e6);
    } else {
        SDL_Log("the Earth could not be loaded (%s); showing a stand-in planet", l.error.c_str());
    }
    a.loading.reset();
    a.ui->set_earth(a.earth.get());
    if (!a.start_new_game) a.ui->start_opening();
    a.last_ns = SDL_GetTicksNS(); // the opening's clock starts now
}

} // namespace

SDL_AppResult SDL_AppInit(void** appstate, int argc, char** argv) {
    SDL_SetAppMetadata("UCBID", kVersion, "org.potentia.ucbid");
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS)) {
        SDL_Log("SDL_Init failed: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }
    auto* a = new App;
    *appstate = a;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--frames" && i + 1 < argc) {
            if (const auto n = parse_i64(argv[++i]); n && *n > 0) a->frames_left = *n;
        } else if (arg == "--new-game") {
            a->start_new_game = true;
        }
    }

    if (char* p = SDL_GetPrefPath("Potentia", "UCBID")) {
        a->pref = p;
        SDL_free(p);
    }
    std::string text;
    const bool first_start = !read_text_file(a->settings_path(), text);
    if (!first_start) {
        std::vector<std::string> problems;
        a->settings = ui::Settings::parse(text, &problems);
        for (const auto& pr : problems) SDL_Log("settings.txt %s", pr.c_str());
    }
    if (first_start || !a->settings.get_bool("meta.first_start_done")) app::detect_first_start(a->settings);
    a->bindings.load(a->settings);

    a->window = SDL_CreateWindow("UCBID", 1280, 720, SDL_WINDOW_HIGH_PIXEL_DENSITY | SDL_WINDOW_RESIZABLE);
    if (!a->window) {
        SDL_Log("SDL_CreateWindow failed: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }
    a->renderer = SDL_CreateRenderer(a->window, nullptr);
    if (!a->renderer) {
        SDL_Log("SDL_CreateRenderer failed: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }
    app::apply_display(a->window, a->renderer, a->settings);

    if (!a->settings.get_bool("meta.first_start_done")) {
        const std::string preset = app::graphics_test(a->renderer);
        a->settings.set("graphics.preset", preset);
        a->settings.set("meta.first_start_done", "on");
        SDL_Log("first start: %s, %s, interface %s%%, graphics %s", a->settings.get("display.resolution").c_str(),
                a->settings.get("display.window_mode").c_str(), a->settings.get("interface.ui_scale").c_str(),
                preset.c_str());
        save_settings(*a);
    }

    a->ui = std::make_unique<ui::Interface>(a->settings, a->bindings);
    a->ui->set_grid(a->grid.get());
    start_loading(*a);
    a->ctx.version = kVersion;
    if (const char* name = SDL_GetRendererName(a->renderer)) a->ctx.renderer = name;
    refresh_choices(*a);
    a->last_ns = SDL_GetTicksNS();
    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppEvent(void* appstate, SDL_Event* e) {
    auto* a = static_cast<App*>(appstate);
    if (e->type == SDL_EVENT_QUIT) return SDL_APP_SUCCESS;
    SDL_ConvertEventToRenderCoordinates(a->renderer, e);
    switch (e->type) {
    case SDL_EVENT_MOUSE_MOTION:
        a->input.mouse_x = e->motion.x;
        a->input.mouse_y = e->motion.y;
        a->input.mouse_moved = true;
        break;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
        a->input.mouse_x = e->button.x;
        a->input.mouse_y = e->button.y;
        if (e->button.button == SDL_BUTTON_LEFT) a->input.left_click = true;
        if (e->button.button == SDL_BUTTON_LEFT && e->button.clicks == 2) a->input.double_click = true;
        if (e->button.button == SDL_BUTTON_RIGHT) a->input.right_click = true;
        break;
    case SDL_EVENT_MOUSE_WHEEL: a->input.wheel += e->wheel.y; break;
    case SDL_EVENT_DISPLAY_ADDED:
    case SDL_EVENT_DISPLAY_REMOVED:
    case SDL_EVENT_DISPLAY_CURRENT_MODE_CHANGED: refresh_choices(*a); break;
    default: break;
    }
    const std::string name = app::input_name(*e);
    // While the settings screen waits for a key to bind, mouse clicks count as inputs too; otherwise a
    // click is a click, handled above.
    if (!name.empty() && (e->type == SDL_EVENT_KEY_DOWN || a->ui->capturing())) a->input.pressed.push_back(name);
    else if (!name.empty() && a->ui->screen() == ui::Interface::Screen::Game) a->input.pressed.push_back(name);
    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppIterate(void* appstate) {
    auto* a = static_cast<App*>(appstate);
    const Uint64 now = SDL_GetTicksNS();
    a->input.real_ms = static_cast<i64>((now - a->last_ns) / 1000000);
    if (a->input.real_ms > 0) a->last_ns = now - (now - a->last_ns) % 1000000;

    int w = 0, h = 0;
    SDL_GetCurrentRenderOutputSize(a->renderer, &w, &h);

    // Loading the Earth: its screen, until it is done (these frames don't count towards --frames).
    if (a->loading) {
        if (a->loading->done) {
            finish_loading(*a);
            a->input.real_ms = 0; // (the time spent loading is not the opening's)
        } else {
            ui::LoadingView v;
            v.steps = kLoadingSteps;
            v.step = a->loading->step;
            v.seconds = static_cast<double>(now - a->loading->began) / 1e9;
            v.step_seconds = static_cast<double>(now - a->loading->step_began.load()) / 1e9;
#ifndef NDEBUG
            v.debug_build = true;
#endif
            a->ui->loading_screen(v, static_cast<float>(w), static_cast<float>(h), a->draw);
            SDL_SetRenderDrawColor(a->renderer, 2, 4, 8, 255);
            SDL_RenderClear(a->renderer);
            render::draw(a->renderer, a->draw);
            SDL_RenderPresent(a->renderer);
            a->input = ui::UiInput{};
            return SDL_APP_CONTINUE;
        }
    }

    // what is held down now: keys by name, and the mouse buttons
    a->input.held.clear();
    {
        int numkeys = 0;
        const bool* keys = SDL_GetKeyboardState(&numkeys);
        for (int k = 0; keys && k < numkeys; ++k)
            if (keys[k]) a->input.held.emplace_back(SDL_GetScancodeName(static_cast<SDL_Scancode>(k)));
    }
    const SDL_MouseButtonFlags buttons = SDL_GetMouseState(nullptr, nullptr);
    if (buttons & SDL_BUTTON_LMASK) a->input.held.emplace_back("Mouse Left");
    if (buttons & SDL_BUTTON_MMASK) a->input.held.emplace_back("Mouse Middle");
    if (buttons & SDL_BUTTON_RMASK) a->input.held.emplace_back("Mouse Right");
    if (buttons & SDL_BUTTON_X1MASK) a->input.held.emplace_back("Mouse 4");
    if (buttons & SDL_BUTTON_X2MASK) a->input.held.emplace_back("Mouse 5");

    // the world's geology, for the views beneath the surface and the cut-away
    if (a->earth && a->session && (!a->geology || a->geology_seed != a->session->world().seed().value)) {
        a->geology_seed = a->session->world().seed().value;
        a->geology = std::make_shared<gen::Geology>(*a->earth, Seed{a->geology_seed});
        a->ui->set_geology(a->geology.get());
        a->layers_ready = false;
    }

    ui::UiRequests req;
    if (a->start_new_game) req.new_game = true, a->start_new_game = false;
    a->ui->frame(a->input, a->ctx, static_cast<float>(w), static_cast<float>(h), a->draw, req);
    const float mx = a->input.mouse_x, my = a->input.mouse_y;
    a->input = ui::UiInput{};
    a->input.mouse_x = mx;
    a->input.mouse_y = my;

    if (req.new_game) {
        const Seed seed{mix64(SDL_GetPerformanceCounter() ^ static_cast<u64>(SDL_GetTicksNS()))};
        a->session = std::make_unique<record::Session>(seed, 64, &a->jobs);
        a->session->note("a new game");
        a->ui->set_session(a->session.get());
        a->ui->show(ui::Interface::Screen::Game);
        a->since_autosave_ms = 0;
    }
    if (req.settings_changed) save_settings(*a);
    if (req.display_changed) {
        app::apply_display(a->window, a->renderer, a->settings);
        refresh_choices(*a);
    }
    if (req.quick_save) a->ui->status(save_game(*a, "quick.ucbidlog") ? "Saved." : "Could not save.");
    if (req.quick_load) load_game(*a, "quick.ucbidlog");

    // autosave, every so many minutes of play (§18.2), keeping the newest few
    const i64 every = a->settings.get_int("gameplay.autosave_minutes");
    if (a->session && every > 0 && a->ui->screen() == ui::Interface::Screen::Game) {
        a->since_autosave_ms += a->input.real_ms;
        if (a->since_autosave_ms >= every * 60000) {
            a->since_autosave_ms = 0;
            const i64 keep = std::max<i64>(1, a->settings.get_int("gameplay.autosave_keep"));
            save_game(*a, "autosave-" + std::to_string(a->autosave_next) + ".ucbidlog");
            a->autosave_next = static_cast<int>((a->autosave_next + 1) % keep);
        }
    }

    SDL_SetRenderDrawColor(a->renderer, 2, 4, 8, 255);
    SDL_RenderClear(a->renderer);
    const view::Scene& scene = a->ui->scene();
    if (scene.globe) {
        // The Earth when its anchor is loaded, drawn once; otherwise the stand-in for this seed.
        if (!a->globe || (!a->earth_look && a->globe_seed != scene.planet_seed)) {
            std::shared_ptr<const view::PlanetLook> look = a->earth_look;
            if (!look) look = std::make_shared<view::StandInPlanet>(scene.planet_seed);
            a->globe = std::make_unique<render::GlobeRenderer>(*a->grid, look, scene.planet_seed);
            a->globe_seed = scene.planet_seed;
            a->layers_ready = false;
        }
        if (a->geology && !a->layers_ready) {
            using Mode = view::GeologyLook::Mode;
            a->globe->set_layer(view::Layer::Geology, std::make_shared<view::GeologyLook>(a->geology, Mode::Geology));
            a->globe->set_layer(view::Layer::Heat, std::make_shared<view::GeologyLook>(a->geology, Mode::Heat));
            a->globe->set_layer(view::Layer::Provenance, std::make_shared<view::GeologyLook>(a->geology, Mode::Provenance));
            a->layers_ready = true;
        }
        const float brightness = static_cast<float>(a->settings.get_int("display.brightness")) / 100.0f;
        a->globe->draw(a->renderer, scene, static_cast<float>(w), static_cast<float>(h), brightness);
    }
    render::draw(a->renderer, a->draw);
    ++a->frames_drawn;
    if (req.screenshot) screenshot(*a);
    SDL_RenderPresent(a->renderer);

    // the frame limit: a lower one in the menus, so the menu doesn't make the graphics card run hot
    const bool menus = a->ui->screen() != ui::Interface::Screen::Game;
    const i64 limit = a->settings.get_int(menus ? "display.menu_frame_limit" : "display.frame_limit");
    if (limit > 0) {
        const Uint64 frame_ns = 1000000000ull / static_cast<Uint64>(limit);
        const Uint64 spent = SDL_GetTicksNS() - now;
        if (spent < frame_ns) SDL_DelayPrecise(frame_ns - spent);
    }
    if (a->frames_left > 0 && --a->frames_left == 0) {
        const auto* st = a->globe ? &a->globe->stats() : nullptr;
        SDL_Log("ran the frames asked for: %s, state %s; the globe drew %zu cells (%zu beneath), %zu triangles, finest res %d",
                a->session ? "in a game" : "in the menu",
                a->session ? hex_u64(a->session->world().state_hash()).c_str() : "-", st ? st->cells : usize{0},
                st ? st->under : usize{0}, st ? st->triangles : usize{0}, st ? st->finest : 0);
        return SDL_APP_SUCCESS;
    }
    return req.quit ? SDL_APP_SUCCESS : SDL_APP_CONTINUE;
}

void SDL_AppQuit(void* appstate, SDL_AppResult result) {
    (void)result;
    auto* a = static_cast<App*>(appstate);
    if (!a) return;
    if (a->loading && a->loading->worker.joinable()) a->loading->worker.join();
    if (a->session) save_game(*a, "last.ucbidlog");
    a->ui.reset();
    if (a->renderer) SDL_DestroyRenderer(a->renderer);
    if (a->window) SDL_DestroyWindow(a->window);
    delete a;
}
