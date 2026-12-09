#include "gen/cavern.hpp"

#include "core/fixed.hpp"

#include <algorithm>

namespace ucbid::gen {

const char* opening_name(Opening o) {
    switch (o) {
    case Opening::MineDrive: return "mine drive";
    case Opening::Store: return "store";
    case Opening::MainLine: return "main tunnel";
    case Opening::Hall: return "hall";
    default: return "?";
    }
}

i32 esr_tenths(Opening o) {
    switch (o) {
    case Opening::MineDrive: return 16;
    case Opening::Store: return 13;
    case Opening::MainLine: return 10;
    default: return 8;
    }
}

namespace {

// Q to a power, as a plain number times `scale`.
i64 q_pow(i64 q_milli, i64 num, i64 den, i64 scale) {
    const Fixed p = pow_fixed(Fixed::ratio(std::max<i64>(q_milli, 1), 1000), Fixed::ratio(num, den));
    return mul_div(p.raw(), scale, Fixed::kOne);
}

// log10 of a ratio, in hundredths
i64 log10_h(i64 num, i64 den) {
    static const Fixed kLn10 = Fixed::ratio(2'302'585'093, 1'000'000'000);
    const Fixed l = ln_fixed(Fixed::ratio(std::max<i64>(num, 1), std::max<i64>(den, 1))) / kLn10;
    return l.raw() >= 0 ? mul_div(l.raw(), 100, Fixed::kOne) : -mul_div(-l.raw(), 100, Fixed::kOne);
}

constexpr i64 kPiNum = 355, kPiDen = 113;

} // namespace

Support design_support(const RockMass& rock, Opening o, i32 span_dm, i32 height_dm) {
    Support s;
    s.span_dm = std::max(span_dm, 10);
    s.height_dm = std::max(height_dm, s.span_dm / 2);
    s.esr_tenths = esr_tenths(o);
    s.de_dm = s.span_dm * 10 / s.esr_tenths;
    const i64 q = rock.rock_mass ? rock.q_milli : 1; // soft ground: as the worst rock
    s.unsupported_dm = static_cast<i32>(q_pow(q, 2, 5, 2 * s.esr_tenths));
    s.most_dm = static_cast<i32>(std::clamp<i64>(q_pow(q, 7, 20, 25 * s.esr_tenths), 30, 800));
    s.feasible = s.span_dm <= s.most_dm;
    s.unsupported = rock.rock_mass && s.span_dm <= s.unsupported_dm && rock.behaviour != Behaviour::Creep &&
                    rock.behaviour != Behaviour::Squeezing && rock.behaviour != Behaviour::Rockburst;
    s.pressure_kpa = static_cast<i32>(mul_div(q_pow(q, -1, 3, 1000), 200, 1500));
    const i64 lq = log10_h(q, 1000); // log10 Q, hundredths
    s.bolt_roof_dm = 20 + 15 * s.span_dm / (10 * s.esr_tenths);
    s.bolt_wall_dm = 20 + 15 * s.height_dm / (10 * s.esr_tenths);
    if (!s.unsupported) {
        s.bolt_spacing_cm = static_cast<i32>(std::clamp<i64>(100 + 40 * (lq + 200) / 100, 100, 250));
        const i64 t = 90 - 40 * lq / 100 + 30 * log10_h(s.de_dm, 100) / 100;
        s.shotcrete_mm = static_cast<i32>(std::clamp<i64>(t, 0, 250));
        if (q >= 4'000 && s.shotcrete_mm < 30) s.shotcrete_mm = 0; // bolts alone hold good rock
        s.lining = q < 10 || !rock.rock_mass || rock.behaviour == Behaviour::Squeezing;
        if (rock.behaviour == Behaviour::Creep) s.shotcrete_mm = 0; // salt: bolted, and trimmed as it closes
    }
    if (s.unsupported) s.category = "no support needed";
    else if (s.lining) s.category = "a cast concrete lining over bolts and " + std::to_string(s.shotcrete_mm) + " mm of shotcrete";
    else if (rock.behaviour == Behaviour::Creep) s.category = "systematic bolting, the walls trimmed as they close";
    else if (s.shotcrete_mm == 0) s.category = q >= 10'000 ? "spot bolting" : "systematic bolting";
    else if (s.shotcrete_mm > 100) s.category = "systematic bolting, " + std::to_string(s.shotcrete_mm) + " mm of fibre-reinforced shotcrete and ribs of reinforced shotcrete";
    else s.category = "systematic bolting and " + std::to_string(s.shotcrete_mm) + " mm of fibre-reinforced shotcrete";

    // a metre of it: an arched roof (a half-circle) on vertical walls
    const i64 b = s.span_dm, wall = s.height_dm - s.span_dm / 2;
    const i64 area_dm2 = b * wall + kPiNum * b * b / (kPiDen * 8);
    s.dug_m3_milli = area_dm2 * 10;
    s.dug_kg = area_dm2 * rock_info(rock.rock).density / 100;
    const i64 roof_dm = kPiNum * b / (kPiDen * 2), walls_dm = 2 * wall;
    if (s.bolt_spacing_cm > 0) {
        // bolts a metre of length: along the perimeter at the spacing, rings at the spacing; 3.85 kg a metre
        const i64 sp = s.bolt_spacing_cm;
        const i64 roof_bolts_milli = roof_dm * 10 * 1000 * 100 / (sp * sp);
        const i64 wall_bolts_milli = walls_dm * 10 * 1000 * 100 / (sp * sp);
        s.steel_kg = (roof_bolts_milli * s.bolt_roof_dm + wall_bolts_milli * s.bolt_wall_dm) * 385 / (1000 * 10 * 100);
    }
    const i64 perimeter_dm = roof_dm + walls_dm;
    if (s.shotcrete_mm > 0) {
        const i64 v = perimeter_dm * s.shotcrete_mm; // dm × mm over a metre: ten-thousandths of a cubic metre
        s.cement_kg += v * 400 / 10'000;
        s.steel_kg += v * 40 / 10'000; // its fibres
        if (s.shotcrete_mm > 100) s.steel_kg += 20 * perimeter_dm / 10; // the ribs' bars
    }
    if (s.lining) {
        const i64 v = perimeter_dm * 400; // 40 cm
        s.cement_kg += v * 350 / 10'000;
        s.steel_kg += v * 100 / 10'000;
    }
    return s;
}

} // namespace ucbid::gen
