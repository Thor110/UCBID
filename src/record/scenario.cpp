#include "record/scenario.hpp"

namespace ucbid::record {

Session standard_scenario(JobSystem* jobs) {
    Session s(kScenarioSeed, kScenarioRegions, jobs);
    s.note("the standard scenario begins");
    s.tick(600);                      // ten hours
    s.transfer(3, 5, 250000);         // people moved between regions
    s.tick(1440);                     // a day
    s.start_jump(kYear * 1000);       // a thousand years, run to the end
    while (!s.continue_jump(97, sim::JumpStopsOn::Nothing)) {}
    s.transfer(10, 11, 1000000);
    s.start_jump(kYear * 1000000);    // a million years, stopped by the first critical event
    while (!s.continue_jump(13, sim::JumpStopsOn::CriticalOnly)) {}
    s.tick(60);
    s.start_jump(kYear * 100);        // a century, cancelled part way
    s.continue_jump(50, sim::JumpStopsOn::Nothing);
    s.cancel_jump();
    s.note("the standard scenario ends");
    return s;
}

} // namespace ucbid::record
