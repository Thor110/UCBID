#include "sim/clock.hpp"

namespace ucbid::sim {

void Clock::set_speed_index(int i) {
    if (i < 0) i = 0;
    if (i > static_cast<int>(kSpeeds.size()) - 1) i = static_cast<int>(kSpeeds.size()) - 1;
    speed_ = i;
}

i64 Clock::advance(i64 real_ms, i64 max_ticks) {
    if (paused_ || real_ms <= 0) return 0;
    carry_game_ms_ += real_ms * speed();
    const i64 tick_ms = kCloseTick * 1000;
    i64 ticks = carry_game_ms_ / tick_ms;
    carry_game_ms_ %= tick_ms;
    if (ticks > max_ticks) ticks = max_ticks;
    return ticks;
}

} // namespace ucbid::sim
