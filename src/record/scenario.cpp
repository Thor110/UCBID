#include "record/scenario.hpp"

namespace ucbid::record {

namespace {

// The First Centre's pit as the AI works it out from the Earth anchor's column (gen::pit_facts): kept
// here as text, so the scenario needs neither the anchor nor the geology.
constexpr const char* kFirstPit =
    "radius=5000 depth=500 slope=45 pace=5000000000 tonnes=91272654587 volume=35368166172 loose=55771403952 "
    "useful=82519177435 placed=8753477152 strength=200 soil=30 buildable=7015 knowledge=0 "
    "uses=3737883078,61274340056,0,17506954301,8753477150,2 "
    "stages=17888636730,37415034711,56144838733,74090421202,91272654587,107708152930,123409562122,"
    "138397484893,152688531539,166295621435";
constexpr const char* kDeeperPit =
    "radius=5000 depth=1000 slope=45 pace=2000000000 tonnes=166295621435 volume=63678719700 loose=101068289596 "
    "useful=150039847598 placed=16255773837 strength=200 soil=30 buildable=7015 knowledge=0 "
    "uses=3737883078,113790416849,0,32511547671,16255773835,2 "
    "stages=17888636730,37415034711,56144838733,74090421202,91272654587,107708152930,123409562122,"
    "138397484893,152688531539,166295621435";

// The ring line from Kymenlaakso to Xizang (gen::track_for over the Earth anchor, step 11): under land
// all the way, climbing under the Tibetan plateau.
constexpr const char* kXizangLine =
    "arc=68 from=1 to=22 length=6086322 land=6086322 sea=0 longest_sea=0 deepest=-96 highest=4963 grade=40 stops=76";

u32 propose(Session& s, const char* text) {
    civic::PitDraft draft;
    civic::PitFacts facts;
    return civic::pit_from_text(text, draft, facts) ? s.propose(draft, facts) : 0;
}

} // namespace

Session standard_scenario(JobSystem* jobs) {
    Session s(kScenarioSeed, kScenarioRegions, jobs);
    s.choose_site(civic::kDefaultSite); // the opening debate settled on Kymenlaakso (step 9)
    s.set_horizon_years(1'000'000'000); // and the horizon on a billion years (step 13)
    s.note("the standard scenario begins");
    s.tick(600);                      // ten hours
    s.transfer(3, 5, 250000);         // people moved between regions
    s.tick(1440);                     // a day
    s.propose_work(civic::Work::Survey);         // the survey first (step 9),
    s.propose_work(civic::Work::SeaLoop);        // a heat loop to the sea (step 8)...
    propose(s, kFirstPit);                       // ...the First Centre's pit, assessed, decided, dug in the jump...
    s.propose_work(civic::Work::CompostPrinter); // ...and a compost printer for the camp's jars
    s.start_jump(kYear * 1000);       // a thousand years, run to the end
    while (!s.continue_jump(97, sim::JumpStopsOn::Nothing)) {}
    s.transfer(10, 11, 1000000);
    // the rest of the tutorial's works (step 9): the terraces, their water and air, the spoil's placing,
    // the first tunnel and a roof stage
    for (civic::Work w : {civic::Work::Terraces, civic::Work::Waterworks, civic::Work::AirPlant, civic::Work::Placing,
                          civic::Work::Tunnel, civic::Work::Roof})
        s.propose_work(w);
    const u32 deeper = propose(s, kDeeperPit); // deepening it to a kilometre...
    s.start_jump(kDay * 30);                   // ...assessed within the month...
    while (!s.continue_jump(7, sim::JumpStopsOn::Nothing)) {}
    s.withdraw(deeper);                        // ...and withdrawn before the decision
    propose(s, kDeeperPit);                    // put again, and left to run in the long jump
    s.propose_work(civic::Work::GridTie);      // with more of the grid,
    s.propose_work(civic::Work::Recycling);    // and a recycling centre
    s.start_jump(kYear * 1000000);    // a million years, stopped by the first critical event
    while (!s.continue_jump(13, sim::JumpStopsOn::CriticalOnly)) {}
    s.tick(60);
    {
        civic::LineFacts line;
        if (civic::line_from_text(kXizangLine, line)) s.propose_line(line); // the first ring line (step 11)
    }
    s.start_jump(kYear * 100);        // a century, cancelled part way
    s.continue_jump(50, sim::JumpStopsOn::Nothing);
    s.cancel_jump();
    s.note("the standard scenario ends");
    return s;
}

} // namespace ucbid::record
