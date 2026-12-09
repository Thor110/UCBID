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
//     @0 note the First Centre is proposed
//     @86400 transfer 3 5 10000
//     @172800 jump 31556952000 31556952000
//     @31557124800 end
//
// "@time" is the game time in seconds at which the entry was made; a jump gives the amount asked for and
// the amount actually run (less if it stopped early or was cancelled).
#pragma once

#include "core/seed.hpp"
#include "core/time.hpp"

#include <string>
#include <vector>

namespace ucbid::record {

enum class Verb { Note, Transfer, Jump, End };

struct Entry {
    GameSeconds time = 0;
    Verb verb = Verb::Note;
    i64 a = 0, b = 0, c = 0; // transfer: from, to, people. jump: requested, ran.
    std::string text;        // note: the text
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
