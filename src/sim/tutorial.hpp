// sim: the tutorial, step by step (DESIGN.md §6.2; roadmap step 9).
//
// The tutorial is the First Centre itself: nine steps, each done when the world says so, in whatever
// order they are done. Nothing here changes the world; it reads it, for the tutorial's panel (T) and
// the tests.
//
//   1. the site            chosen in the opening debate (or fixed by the first proposal)
//   2. the survey          a survey in service
//   3. the first bench     the pit approved
//   4. the spoil           a placing in service
//   5. the terraces        a terrace level in service
//   6. life support        waterworks, an air plant, a recycling centre and a heat loop in service
//   7. the roof question   a roof stage decided, whichever way
//   8. the first tunnel    in service
//   9. self-sustaining     the first 50,000 people kept on the site's own loops
#pragma once

#include "sim/world.hpp"

#include <string>
#include <vector>

namespace ucbid::sim {

struct TutorialStep {
    std::string title; // "The survey"
    bool done = false;
    std::string now;   // what to do for it, while it is not done
    civic::Work work = civic::Work::Count; // the work that does it, if one does
};

std::vector<TutorialStep> tutorial(const World& world);
// The first step not done, or the count of steps when all are.
usize tutorial_next(const std::vector<TutorialStep>& steps);

} // namespace ucbid::sim
