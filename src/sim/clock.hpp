// sim: the time controls (DESIGN.md §17.1).
//
// Pause, real time (x1, key 0) and nine faster speeds (keys 1 to 9). In play the world moves in close
// ticks of one game minute; the clock turns real time into a whole number of ticks.
#pragma once

#include "core/time.hpp"

#include <array>

namespace ucbid::sim {

constexpr GameSeconds kCloseTick = kMinute;
constexpr std::array<i64, 10> kSpeeds{1, 2, 5, 10, 20, 50, 100, 200, 500, 1000}; // index = key

class Clock {
public:
    bool paused() const { return paused_; }
    void set_paused(bool p) { paused_ = p; }
    void toggle_pause() { paused_ = !paused_; }

    int speed_index() const { return speed_; }
    i64 speed() const { return kSpeeds[static_cast<usize>(speed_)]; }
    void set_speed_index(int i);
    void slower() { set_speed_index(speed_ - 1); }
    void faster() { set_speed_index(speed_ + 1); }

    // Real milliseconds passed; returns how many close ticks to run now (at most max_ticks; the rest
    // is dropped rather than piling up behind a slow frame).
    i64 advance(i64 real_ms, i64 max_ticks = 1000);

private:
    bool paused_ = false;
    int speed_ = 0;
    i64 carry_game_ms_ = 0;
};

} // namespace ucbid::sim
