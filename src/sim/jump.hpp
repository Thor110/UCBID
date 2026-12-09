// sim: jumping forward (DESIGN.md §17.2).
//
// A jump moves the world forward by a chosen amount in steps whose length depends only on the amount
// asked for and on how far the jump has got, never on the machine or the frame rate: about 200 or more
// steps per jump, at the coarsest of a fixed set of step lengths that fits. The same jump from the same
// world always gives the same world, and replays the same from the decision log.
//
// A jump stops early for the kinds of event the player chose, and can be cancelled; either way the
// time already run is kept, and recorded.
#pragma once

#include "sim/world.hpp"

namespace ucbid::sim {

enum class JumpStopsOn { Everything, CriticalOnly, Nothing };

class Jump {
public:
    explicit Jump(GameSeconds requested);

    GameSeconds requested() const { return requested_; }
    GameSeconds done() const { return done_; }
    bool finished() const { return done_ >= requested_; }
    GameSeconds next_step() const; // the length of the next step

    enum class Outcome { Running, Finished, Stopped };

    // Runs up to max_steps steps. Stops (Outcome::Stopped) after a step that raised an event the
    // filter names; `stop_event` is then that event.
    Outcome run(World& world, usize max_steps, JumpStopsOn stops, std::vector<Event>& events,
                Event* stop_event = nullptr, JobSystem* jobs = nullptr);

    // Runs until exactly `target` seconds have been done, ignoring events: for replay.
    bool run_to(World& world, GameSeconds target, std::vector<Event>& events, JobSystem* jobs = nullptr);

    // The amounts the player is offered (§17.2), in seconds.
    static const std::vector<GameSeconds>& presets();

private:
    GameSeconds requested_;
    GameSeconds done_ = 0;
};

} // namespace ucbid::sim
