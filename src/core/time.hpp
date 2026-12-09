// core: game time (DESIGN.md §17).
//
// Game time is a signed count of seconds since the start, 1 January 2126 00:00 UTC (DESIGN §3). 64 bits
// of seconds reach 292 billion years, past the 2-billion-year horizon with room to spare. The calendar is
// the proleptic Gregorian one, computed with integers only.
#pragma once

#include "core/types.hpp"

#include <string>

namespace ucbid {

using GameSeconds = i64;

constexpr GameSeconds kMinute = 60;
constexpr GameSeconds kHour = 3600;
constexpr GameSeconds kDay = 86400;
// The mean Gregorian year (365.2425 days) is a whole number of seconds: 31,556,952.
constexpr GameSeconds kYear = 31556952;
constexpr i64 kStartYear = 2126;

struct CivilDate {
    i64 year = kStartYear;
    int month = 1; // 1..12
    int day = 1;   // 1..31
    int hour = 0, minute = 0, second = 0;
};

// The calendar date at a game time. Beyond a few thousand years the calendar stops meaning much; the
// interface then shows years from the start instead (format_game_time).
CivilDate civil_date(GameSeconds t);

// "2126-03-04 13:00" near the start; "year 1,204,566" further out.
std::string format_game_time(GameSeconds t);

// "1 hour", "100 years", "1.5 million years": a duration in plain words.
std::string format_duration(GameSeconds d);

// "12,345,678"
std::string group_thousands(i64 v);

} // namespace ucbid
