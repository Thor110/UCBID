// sim: the long horizon (DESIGN.md §5, §5.1, §17.3; roadmap step 13).
//
// Every game has a horizon: the time from its start (2126) to the end of the planet's habitability,
// 500 million years unless the player sets another at the start (half a billion to two billion, in
// steps, or any number of years typed in). Over it the Sun brightens on its real curve (Gough 1981:
// L/L☉ = 1 / (1 + 2/5 (1 − t/t☉)), t☉ the Sun's age now, 4.57 billion years), and the surface fails in
// the stages of §5.1, each at its time whatever the horizon: those before the horizon happen in the
// game, and change it. At the horizon the game ends: the Long Wait if anyone lives in a habitat that
// keeps itself, the people still at the surface counted as those who stayed; otherwise, and whenever
// humanity dies out, the game is lost. Every ending closes on the scoreboard (sim/score.hpp).
//
// The snapshot stone (§17.3): laid when the First Centre first keeps its people on its own loops (the
// tutorial's end), and from then a snapshot taken every generation and at every great moment. A
// snapshot is a few numbers kept in the world (when, why, the sky, the ground round the stone, the
// people and the crowd who gather): the time-lapse is drawn from them, and replays with the log.
// Whole numbers throughout: all of it is the simulation's state.
#pragma once

#include "core/time.hpp"
#include "core/types.hpp"

#include <array>
#include <string>
#include <vector>

namespace ucbid::sim {

constexpr i64 kSunAgeYears = 4'570'000'000;
constexpr GameSeconds kDefaultHorizon = kYear * 500'000'000;
constexpr GameSeconds kLongestHorizon = kYear * 2'000'000'000;
constexpr GameSeconds kGeneration = kYear * 25; // between the stone's snapshots (§17.3)

// The Sun's brightness, in millionths of today's, so many seconds after the game's start.
i64 sun_brightness_ppm(GameSeconds since_start);
// "100.000%", from millionths.
std::string brightness_text(i64 ppm);

// The horizons offered at the start (§5): half a billion to two billion years, in steps of half.
const std::vector<GameSeconds>& horizon_presets();

// The stages of the end (§5.1), in order.
struct EndStage {
    i64 years;              // after the start
    const char* title;      // "Most land plants fail"
    const char* text;       // what changes, at the surface and below
    const char* source;
    i32 surface_left_pct;   // what the surface can still carry, of what it could before
};
const std::array<EndStage, 4>& end_stages();

// Dismissed (step 14): the General Meeting dismissed the AI, and the player chose at the start that
// dismissal ends the game; it is a loss.
// The far end-game's two (roadmap 16, §15.5, §15.6): the orbit widened so the planet stays habitable past
// the horizon; and Departure, the planet thrown out of its star's system with everyone on it.
enum class Ending : u8 { None, Lost, LongWait, Dismissed, WidenedOrbit, Departure };
const char* ending_name(Ending e); // "Lost", "The Long Wait", "Dismissed", "The Widened Orbit", "Departure"

// What the lives lost were lost to (§5): the weather, the sea and the other disasters; the stages of
// the end; and, at the horizon, those who stayed at the surface.
enum class Loss : u8 { Disasters, Stages, Stayed, Count };
constexpr usize kLosses = static_cast<usize>(Loss::Count);
const char* loss_name(Loss l);

// Why a snapshot was taken.
enum class Moment : u8 { Founding, Generation, Round, Stage, Lost, Ending };
const char* moment_name(Moment m);

// What the ground round the stone looks like: green, then failing as the plants go, then dead, then
// dry once the oceans have gone.
enum class Ground : u8 { Green, Failing, Dead, Dry };

struct Snapshot {
    GameSeconds time = 0;
    Moment moment = Moment::Generation;
    u8 stage = 0;             // the stages of the end passed by then
    Ground ground = Ground::Green;
    i64 brightness_ppm = 1'000'000;
    i64 population = 0;       // humanity, all of it
    i64 residents = 0;        // in the First Centre
    i32 wellbeing = 0;        // its dividend, 0 to 100
    i32 crowd = 0;            // the people at the stone for it
    i32 trust = 50;           // the General Meeting's trust in the AI (step 14)
    bool operator==(const Snapshot&) const = default;
};

// The crowd at the stone (§17.3): drawn from the First Centre's people, how well they are and how far
// they trust the AI (step 14); a lone caretaker once no one lives there; no one once humanity is gone.
i32 crowd_for(i64 residents, i32 wellbeing, i64 population, i32 trust = 50);

// The most snapshots kept: past it, every other generation's is let go (the great moments stay), so a
// game of any length keeps a time-lapse of about the same size.
constexpr usize kMostSnapshots = 1024;
void thin_snapshots(std::vector<Snapshot>& shots);

} // namespace ucbid::sim
