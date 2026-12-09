#include "sim/jump.hpp"

namespace ucbid::sim {

namespace {
constexpr GameSeconds kStepLengths[] = {
    kMinute, kHour, kDay, kDay * 7, kYear / 12, kYear, kYear * 10, kYear * 100, kYear * 1000, kYear * 10000, kYear * 100000,
    kYear * 1000000,
};
constexpr i64 kMinSteps = 200;
} // namespace

Jump::Jump(GameSeconds requested) : requested_(requested > 0 ? requested : 0) {}

GameSeconds Jump::next_step() const {
    const GameSeconds remaining = requested_ - done_;
    if (remaining <= 0) return 0;
    const GameSeconds ideal = requested_ / kMinSteps;
    GameSeconds best = 0;
    for (GameSeconds len : kStepLengths)
        if (len <= ideal && len <= remaining) best = len;
    if (best == 0) best = remaining < kMinute ? remaining : kMinute;
    return best;
}

Jump::Outcome Jump::run(World& world, usize max_steps, JumpStopsOn stops, std::vector<Event>& events,
                        Event* stop_event, JobSystem* jobs) {
    for (usize n = 0; n < max_steps && !finished(); ++n) {
        const usize before = events.size();
        const GameSeconds len = next_step();
        world.step(len, events, jobs);
        done_ += len;
        if (world.ending() != Ending::None) { // the game is over: nothing more to run
            for (usize i = before; i < events.size(); ++i)
                if (stop_event && events[i].kind == EventKind::Critical) *stop_event = events[i];
            return Outcome::Stopped;
        }
        for (usize i = before; i < events.size(); ++i) {
            const EventKind k = events[i].kind;
            const bool stop = (stops == JumpStopsOn::Everything && k != EventKind::Notice) ||
                              (stops == JumpStopsOn::CriticalOnly && k == EventKind::Critical);
            if (stop) {
                if (stop_event) *stop_event = events[i];
                return finished() ? Outcome::Finished : Outcome::Stopped;
            }
        }
    }
    return finished() ? Outcome::Finished : Outcome::Running;
}

bool Jump::run_to(World& world, GameSeconds target, std::vector<Event>& events, JobSystem* jobs) {
    if (target > requested_) return false;
    while (done_ < target) {
        const GameSeconds len = next_step();
        if (done_ + len > target) return false; // the log does not match this jump's steps
        world.step(len, events, jobs);
        done_ += len;
    }
    return true;
}

const std::vector<GameSeconds>& Jump::presets() {
    static const std::vector<GameSeconds> p = {
        kYear,          kYear * 10,      kYear * 100,      kYear * 1000,      kYear * 10000,
        kYear * 100000, kYear * 1000000, kYear * 10000000, kYear * 100000000,
    };
    return p;
}

} // namespace ucbid::sim
