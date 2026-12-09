// sim: shareholder motions at the General Meeting, and the AI's emergency powers (DESIGN.md §7, §8.4;
// the night's N13).
//
// Motions. The shareholders do not only vote on the AI: at a meeting they may table a motion of their
// own, from what they see happening, and the AI must answer it by the next. At most one a meeting, the
// most pressing of:
//   - relief: a region that lost more than a thousandth of its people to disasters in the last ten
//     years, or a twentieth of its room to the sea, and has no relief city: "that a relief city be built
//     there";
//   - defence: an impactor found and planetary defence not yet researched: "that it be researched next";
//   - vaccines: a pandemic coming, or one in the last ten years, and no vaccines in a hundred days;
//   - power: the old cities' uranium with fewer than fifty years left and no power of the First
//     Centre's own: "that it build some";
//   - upkeep: the works at less than nine-tenths of their condition: "that a mine be opened".
// Its support is drawn from the meeting's mood (its trust in the AI, the seed): carried at half the
// valid votes; the same motion is not tabled again within five meetings. A carried motion the AI
// answers by the next meeting (the work proposed, the research put next) raises the meeting's trust
// by 4; one ignored lowers it by 6. A motion lost asks nothing.
//
// Emergency powers. While an extinction-class threat is known (one that would kill a twentieth of the
// world or more) and has not yet struck, the AI may act first and explain afterwards: a work begins
// at once, without the committees' assessment and deliberation, in a week. Every committee's trust
// falls by 4 at once, and the next General Meeting takes 3 more for each use.
#pragma once

#include "core/time.hpp"
#include "core/types.hpp"

#include <string>

namespace ucbid::sim {

enum class MotionKind : u8 { Relief, Defence, Vaccines, Power, Upkeep, Count };
enum class MotionState : u8 { Open, Honoured, Ignored, Lost };

struct Motion {
    u32 meeting = 0;          // the term it was tabled at
    GameSeconds tabled = 0;
    MotionKind kind = MotionKind::Relief;
    i32 region = -1;          // a relief motion's
    i32 support_pct = 0;
    MotionState state = MotionState::Open;
    bool operator==(const Motion&) const = default;
};

std::string motion_text(const Motion& m);       // "that a relief city be built in region 3"
const char* motion_state_name(MotionState s);   // "honoured"

constexpr i32 kMotionHonoured = 4;
constexpr i32 kMotionIgnored = 6;
constexpr i64 kExtinctionClassPpm = 50'000;
constexpr i32 kTrustEmergency = 4;
constexpr i32 kTrustEmergencyMeeting = 3;
constexpr GameSeconds kEmergencyStart = 7 * kDay;

} // namespace ucbid::sim
