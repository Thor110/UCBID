#include "civic/trust.hpp"

#include "core/random.hpp"

#include <algorithm>
#include <cstdlib>

namespace ucbid::civic {

const char* mandate_name(Mandate m) {
    switch (m) {
    case Mandate::Narrow: return "narrow";
    case Mandate::Standard: return "standard";
    case Mandate::Wide: return "wide";
    }
    return "?";
}

i32 Trust::mean() const {
    i64 sum = 0;
    for (i32 t : committee) sum += t;
    return static_cast<i32>(sum / static_cast<i64>(committee.size()));
}

void Trust::add(u8 c, i32 by) {
    if (c >= committee.size()) return;
    committee[c] = std::clamp(committee[c] + by, 0, kTrustMost);
}

Trust starting_trust() {
    Trust t;
    t.committee.fill(kTrustStart);
    t.meeting = kTrustStart;
    return t;
}

Trust no_trust() {
    Trust t;
    t.committee.fill(0);
    t.meeting = 0;
    return t;
}

i32 delivered_trust(GameSeconds started, GameSeconds promised, GameSeconds finished) {
    if (finished <= promised) return kTrustDelivered;
    const GameSeconds span = std::max<GameSeconds>(promised - started, 1);
    // a point less for every tenth (or part of one) of the promised time it overran
    const i64 tenths = ((finished - promised) * 10 + span - 1) / span;
    return static_cast<i32>(std::max<i64>(kTrustDelivered - tenths, -kTrustLateMost));
}

bool small_work(const Proposal& p) {
    if (p.kind == Work::Pit || p.kind == Work::RingLine || p.kind == Work::Roof || p.kind == Work::Tunnel) return false;
    return bill_tonnes(p.at.bill) < kSmallWorkTonnes;
}

GameSeconds deliberation_time(const Proposal& p, const Trust& trust, Mandate mandate) {
    if (mandate == Mandate::Wide && small_work(p)) return 0;
    i64 sum = 0, n = 0;
    for (u8 c : committees_for(p.kind)) {
        sum += trust.committee[c];
        ++n;
    }
    const i64 mean = n > 0 ? sum / n : kTrustStart;
    GameSeconds d = kDeliberation * (150 - mean) / 100;
    if (mandate == Mandate::Narrow) d *= 2;
    return d;
}

Meeting hold_meeting(const MeetingFigures& f, Trust& trust, Mandate& mandate, Seed seed) {
    Meeting m;
    m.time = f.time;
    m.number = f.number;
    m.record = trust.mean();
    m.wellbeing = f.wellbeing;
    m.change = f.first ? 0 : f.wellbeing - f.last_wellbeing;
    m.trust_before = trust.meeting;
    m.trust = std::clamp((trust.meeting + m.record) / 2 + 2 * m.change, 0, kTrustMost);
    trust.meeting = m.trust;

    Rng r(seed.child("meeting").child(static_cast<u64>(f.number)));
    m.turnout_pct = static_cast<i32>(std::clamp<i64>(30 + std::abs(m.trust - 50) * 6 / 10 + r.between(-5, 5), 5, 95));
    const i32 learning = f.measures[8]; // Measure::Learning
    m.understood_pct = std::clamp(40 + trust.committee[kCulture] / 5 + learning / 4, 10, 95);
    m.support_pct = static_cast<i32>(std::clamp<i64>(m.trust + r.between(-5, 5), 0, 100));
    m.shareholders = f.shareholders;
    m.voters = f.adults * m.turnout_pct / 100;
    m.valid = m.voters * m.understood_pct / 100;
    m.in_favour = m.valid * m.support_pct / 100;

    m.before = mandate;
    if (m.support_pct >= 65) {
        if (mandate != Mandate::Wide) mandate = static_cast<Mandate>(static_cast<u8>(mandate) + 1);
    } else if (m.support_pct < 20) {
        m.dismissed = mandate == Mandate::Narrow;
        mandate = Mandate::Narrow;
    } else if (m.support_pct < 40) {
        if (mandate != Mandate::Narrow) mandate = static_cast<Mandate>(static_cast<u8>(mandate) - 1);
    }
    m.after = mandate;

    // the next term's priorities: the measures the planet does worst on weigh most
    std::array<usize, kMeasureCount> order{};
    for (usize k = 0; k < kMeasureCount; ++k) order[k] = k;
    std::stable_sort(order.begin(), order.end(), [&](usize a, usize b) { return f.measures[a] < f.measures[b]; });
    m.weights.fill(1);
    m.weights[order[0]] = m.weights[order[1]] = 3;
    m.weights[order[2]] = m.weights[order[3]] = 2;
    return m;
}

} // namespace ucbid::civic
