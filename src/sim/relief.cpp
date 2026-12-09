#include "sim/relief.hpp"

#include <algorithm>

namespace ucbid::sim {

i64 units_after(i64 years) { return std::clamp<i64>(years * kUnitsPerCityYear, 0, kMostUnitsPerCity); }

i64 willing_permille(const RegionProfile& p, i64 sea_permille, i64 recent_loss_ppm, i32 trust, bool honest) {
    const i64 struggle = 1000 - std::clamp<i64>(p.development, 0, 1000);
    const i64 danger = std::min<i64>(p.low_pct * 10 / 2 + sea_permille + std::min<i64>(recent_loss_ppm / 100, 500), 1000);
    i64 w = 30 + struggle * 40 / 100 + danger * 30 / 100;
    w = w * (50 + std::clamp(trust, 0, 100)) / 100;
    if (honest) w = w * 5 / 4;
    return std::clamp<i64>(w, 10, 900);
}

i64 movers(i64 units, i64 willing, i64 population, i64 room, GameSeconds dt, i64& rem) {
    if (units <= 0 || population <= 0 || room <= 0 || dt <= 0) return 0;
    const i64 rate = std::min(units * kReachPerUnitYear * willing / 1000, population / 10); // a year
    U128 n = mul_u64(static_cast<u64>(rate), static_cast<u64>(dt));
    n.lo += static_cast<u64>(rem);
    if (n.lo < static_cast<u64>(rem)) ++n.hi;
    if (n.hi >= static_cast<u64>(kYear)) { // far more than the room: all of it
        rem = 0;
        return std::min(room, population);
    }
    u64 r = 0;
    const i64 q = static_cast<i64>(div_u128(n, static_cast<u64>(kYear), &r));
    rem = static_cast<i64>(r);
    if (q >= std::min(room, population)) rem = 0;
    return std::min({q, room, population});
}

} // namespace ucbid::sim
