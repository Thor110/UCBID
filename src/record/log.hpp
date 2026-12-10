// record: the decision log (DESIGN.md §7, §16.4).
//
// The log is the save, the story and the audit. A save is the planet's seed, the anchor's version and
// the log; replaying the log on any machine reproduces the same world. It is plain text, one entry per
// line, readable and checkable outside the game:
//
//     ucbid-log 1
//     seed 0x00000000000005ee
//     anchor none
//     regions 64
//     @0 site kymenlaakso
//     @0 note the First Centre is proposed
//     @86400 transfer 3 5 10000
//     @90000 propose 1 radius=5000 depth=500 slope=45 pace=5000000000 tonnes=... stages=...
//     @172800 jump 31556952000 31556952000
//     @200000 withdraw 1
//     @250000 propose 2 kind=sea_loop
//     @260000 propose 3 kind=ring_line arc=12 from=4 to=21 length=6085843 land=... stops=40
//     @31557124800 end
//
// "@time" is the game time in seconds at which the entry was made; a jump gives the amount asked for and
// the amount actually run (less if it stopped early or was cancelled). A proposal (step 7) carries its
// draft and the AI's figures for it, so the log replays without the Earth anchor; what the committees
// make of it follows from those, the seed and the time. "site" (step 9) is where the First Centre starts,
// chosen in the opening debate, by its id in civic::sites(). A ring line (step 11) carries
// its arc of the OLAP grid and the AI's figures for it (civic::line_to_text), like the pit. "horizon"
// (step 13) is the game's horizon in whole years, set at the start: "@0 horizon 1000000000".
// "dismissal" (step 14) is what the General Meeting's dismissal of the AI means, chosen at the start:
// "@0 dismissal ends" (the game ends) or "@0 dismissal succeeds" (a new AI takes over, the default).
// "research" (the night's N5) puts a topic of the research tree next, by its id: "@0 research fusion_gain".
// "planet" (roadmap 15) makes the game's planet a random one, by its numbers (gen::planet_to_text), and each
// "place" after it is one of its sites (civic::place_to_text), all at the start: "@0 planet name=... ".
// "aim" (roadmap 16) is the asteroid programme's, chosen before its first pass: "@... aim depart" (stretch
// the orbit towards Jupiter and leave) or "aim widen" (widen it to keep the sunlight; the default).
#pragma once

#include "core/seed.hpp"
#include "core/time.hpp"

#include <string>
#include <vector>

namespace ucbid::record {

enum class Verb { Note, Transfer, Jump, Propose, Withdraw, Site, Horizon, Dismissal, Research, Orders, Planet, Place, Aim, End };

struct Entry {
    GameSeconds time = 0;
    Verb verb = Verb::Note;
    i64 a = 0, b = 0, c = 0; // transfer: from, to, people. jump: requested, ran. propose, withdraw: the id.
                             // horizon: its years. dismissal: 1 if it ends the game, 0 if not.
    std::string text;        // note: the text. propose: the pit's draft and its figures (civic::pit_to_text),
                             // or another work's kind ("kind=grid_tie"). site: the site's id. research: the topic's id. orders: "shortest" or "even".
};

struct DecisionLog {
    static constexpr int kFormat = 1;

    Seed seed;
    std::string anchor = "none"; // the Earth anchor's version; "none" until the baker makes one
    i32 regions = 64;
    std::vector<Entry> entries;

    std::string to_text() const;
    // Parses a log; on failure returns false and says why (with the line number) in *error.
    static bool parse(const std::string& text, DecisionLog& out, std::string* error = nullptr);
};

} // namespace ucbid::record
