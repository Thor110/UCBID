#include "sim/motions.hpp"

namespace ucbid::sim {

std::string motion_text(const Motion& m) {
    switch (m.kind) {
    case MotionKind::Relief: return "that a relief city be built in region " + std::to_string(m.region);
    case MotionKind::Defence: return "that planetary defence be researched next";
    case MotionKind::Vaccines: return "that vaccines in a hundred days be researched next";
    case MotionKind::Power: return "that the First Centre build power of its own before the uranium runs out";
    case MotionKind::Upkeep: return "that a mine be opened to keep the works in repair";
    default: return "?";
    }
}

const char* motion_state_name(MotionState s) {
    switch (s) {
    case MotionState::Open: return "open";
    case MotionState::Honoured: return "honoured";
    case MotionState::Ignored: return "ignored";
    case MotionState::Lost: return "lost";
    }
    return "?";
}

} // namespace ucbid::sim
