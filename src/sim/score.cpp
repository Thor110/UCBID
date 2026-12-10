#include "sim/score.hpp"

namespace ucbid::sim {

Score score(const World& w) {
    Score s;
    s.ending = w.ending();
    s.time = w.time();
    s.horizon = w.horizon();
    s.saved = w.sustained_people();
    s.alive = w.total_population() + w.site().residents;
    s.saved_ppm = s.alive > 0 ? mul_div(s.saved, 1'000'000, s.alive) : 0;
    s.lost = w.lost();
    for (i64 n : s.lost) s.lost_total += n;
    // the line's bores at 380 t a metre, placed along them, and the pit
    s.dug_t = w.pit_tonnes() + w.site().line_spoil_t;
    s.recovered_t = w.site().recovered_t + w.site().compost_t;
    for (usize m = 0; m < civic::kMaterialCount; ++m) {
        s.legacy_drawn_t += w.legacy_drawn()[m];
        s.legacy_left_t += w.legacy_total(static_cast<civic::Material>(m));
    }
    for (u8 v : w.line_state()) s.arcs += v == 2;
    s.sun_ppm = w.sun_ppm();
    s.stages = w.stages_passed();
    s.trust = w.trust().meeting;
    s.committee_trust = w.trust().mean();
    s.mandate = w.mandate();
    s.meetings = w.meetings_held();
    s.ais = w.ai();
    s.passes = w.passes();
    const olap::OrbitNow o = w.orbit();
    s.orbit_micro_au = o.a_micro_au;
    s.far_micro_au = o.far_micro_au;
    s.sunlight_ppm = w.sunlight_ppm();
    s.colonists = w.colonists();
    s.curve.push_back({0, w.first_population()});
    for (const Snapshot& sn : w.snapshots())
        if (sn.time > s.curve.back().time) s.curve.push_back({sn.time, sn.population});
    if (w.time() > s.curve.back().time) s.curve.push_back({w.time(), s.alive});
    return s;
}

} // namespace ucbid::sim
