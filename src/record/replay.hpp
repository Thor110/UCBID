// record: a game in progress, recorded as it goes, and replay from a log (DESIGN.md §16.4).
//
// Session is the one way the game (and the headless tool) changes a world: every decision goes through
// it, so every decision is in the log, and replaying the log gives back the same world, digest for
// digest.
#pragma once

#include "record/log.hpp"
#include "sim/clock.hpp"
#include "sim/jump.hpp"

#include <optional>

namespace ucbid::record {

class Session {
public:
    Session(Seed seed, i32 regions, JobSystem* jobs = nullptr);

    const sim::World& world() const { return world_; }
    const DecisionLog& log() const { return log_; }

    // Runs `ticks` close ticks (one game minute each).
    void tick(i64 ticks);

    // Decisions.
    void note(const std::string& text);
    bool transfer(i32 from, i32 to, i64 people);
    // Where the First Centre starts (step 9): one of civic::sites(), before anything is proposed.
    bool choose_site(u8 site);
    // A random planet (roadmap 15): its numbers, its name, the seed its surface was made from, and its
    // sites, at the start, before a site is chosen or anything proposed.
    bool set_planet(const gen::PlanetParams& params, const std::string& name, Seed surface, const civic::SiteTable& sites);
    // The horizon (step 13), in whole years: at the start, before anything is proposed.
    bool set_horizon_years(i64 years);
    // What the General Meeting's dismissal of the AI means (step 14): at the start, before anything is
    // proposed. The debate logs it only when the player chooses that dismissal ends the game.
    bool set_dismissal_ends(bool ends);
    // The asteroid programme's aim (roadmap 16): before its first pass.
    bool set_aim(olap::Aim aim);
    // Where the trained go, the standing orders (the night's N12).
    bool set_orders(sim::Orders o);
    // Puts a topic of the research tree next (the night's N5).
    bool research(u8 topic);
    // The First Centre's pit put to the committees (step 7): its id, or 0 if refused.
    u32 propose(const civic::PitDraft& draft, const civic::PitFacts& facts);
    // Another work put to the committees (step 8), logged as "kind=sea_loop": its id, or 0 if refused.
    u32 propose_work(civic::Work kind);
    u32 propose_line(const civic::LineFacts& facts); // a section of ring line (step 11)
    u32 propose_relief(i32 region);                  // a relief city, logged as "kind=relief_city region=3"
    // A work begun at once under emergency powers (the night's N13), logged with " emergency" after it.
    u32 propose_emergency(civic::Work kind, i32 region = -1);
    bool withdraw(u32 id);
    // How long until an open proposal next moves on by itself (assessed, decided, begun, done), or 0.
    GameSeconds until_next_stage() const;

    // Jumping forward: start one, run it a little each frame, cancel it. The jump is logged when it ends.
    bool jumping() const { return jump_.has_value(); }
    const sim::Jump* jump() const { return jump_ ? &*jump_ : nullptr; }
    void start_jump(GameSeconds amount);
    // Runs up to max_steps; returns true when the jump has ended (finished, stopped or cancelled).
    bool continue_jump(usize max_steps, sim::JumpStopsOn stops, sim::Event* stop_event = nullptr);
    void cancel_jump();

    // The log as it would be saved now (with an "end" entry at the current time).
    DecisionLog save() const;

    // Events since the last call.
    std::vector<sim::Event> take_events();

    // Rebuilds a session from a saved log. False, with the reason, if the log does not replay.
    static std::optional<Session> replay(const DecisionLog& log, std::string* error = nullptr,
                                         JobSystem* jobs = nullptr);

private:
    void end_jump();

    sim::World world_;
    DecisionLog log_;
    std::optional<sim::Jump> jump_;
    GameSeconds jump_started_ = 0;
    std::vector<sim::Event> events_;
    JobSystem* jobs_;
};

} // namespace ucbid::record
