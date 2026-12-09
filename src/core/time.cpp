#include "core/time.hpp"

namespace ucbid {

namespace {

// Howard Hinnant's days-from-civil and civil-from-days, exact for any year.
i64 days_from_civil(i64 y, i64 m, i64 d) {
    y -= m <= 2;
    const i64 era = (y >= 0 ? y : y - 399) / 400;
    const i64 yoe = y - era * 400;
    const i64 doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    const i64 doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe - 719468;
}

void civil_from_days(i64 z, i64& y, int& m, int& d) {
    z += 719468;
    const i64 era = (z >= 0 ? z : z - 146096) / 146097;
    const i64 doe = z - era * 146097;
    const i64 yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    y = yoe + era * 400;
    const i64 doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    const i64 mp = (5 * doy + 2) / 153;
    d = static_cast<int>(doy - (153 * mp + 2) / 5 + 1);
    m = static_cast<int>(mp < 10 ? mp + 3 : mp - 9);
    y += m <= 2;
}

i64 floor_div(i64 a, i64 b) { return a / b - ((a % b != 0) && ((a < 0) != (b < 0))); }

std::string two(int v) { return (v < 10 ? "0" : "") + std::to_string(v); }

} // namespace

CivilDate civil_date(GameSeconds t) {
    static const i64 start_day = days_from_civil(kStartYear, 1, 1);
    const i64 days = floor_div(t, kDay);
    i64 secs = t - days * kDay;
    CivilDate c;
    civil_from_days(start_day + days, c.year, c.month, c.day);
    c.hour = static_cast<int>(secs / kHour);
    secs %= kHour;
    c.minute = static_cast<int>(secs / kMinute);
    c.second = static_cast<int>(secs % kMinute);
    return c;
}

std::string group_thousands(i64 v) {
    const bool neg = v < 0;
    u64 m = neg ? u64{0} - static_cast<u64>(v) : static_cast<u64>(v);
    std::string digits = std::to_string(m), out;
    int n = 0;
    for (auto it = digits.rbegin(); it != digits.rend(); ++it) {
        if (n && n % 3 == 0) out.insert(out.begin(), ',');
        out.insert(out.begin(), *it);
        ++n;
    }
    return neg ? "-" + out : out;
}

std::string format_game_time(GameSeconds t) {
    const CivilDate c = civil_date(t);
    if (c.year < kStartYear + 10000)
        return std::to_string(c.year) + "-" + two(c.month) + "-" + two(c.day) + " " + two(c.hour) + ":" +
               two(c.minute);
    return "year " + group_thousands(c.year);
}

std::string format_duration(GameSeconds d) {
    struct Unit {
        GameSeconds size;
        const char* one;
        const char* many;
    };
    static const Unit units[] = {
        {kYear * 1000000000, "billion years", "billion years"},
        {kYear * 1000000, "million years", "million years"},
        {kYear, "year", "years"},
        {kDay, "day", "days"},
        {kHour, "hour", "hours"},
        {kMinute, "minute", "minutes"},
        {1, "second", "seconds"},
    };
    if (d == 0) return "0 seconds";
    for (const Unit& u : units) {
        if (d >= u.size) {
            const i64 whole = d / u.size;
            const i64 tenth = (d % u.size) * 10 / u.size;
            std::string s = group_thousands(whole);
            if (tenth && whole < 100) s += "." + std::to_string(tenth);
            return s + " " + ((whole == 1 && !tenth) ? u.one : u.many);
        }
    }
    return std::to_string(d) + " seconds";
}

} // namespace ucbid
