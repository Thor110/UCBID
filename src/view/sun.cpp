#include "view/sun.hpp"

namespace ucbid::view {

SunPlace subsolar_point(GameSeconds t) {
    // the day of the year from 1 January, and the second of the day (game time starts 2126-01-01 00:00 UTC)
    const i64 in_year = ((t % kYear) + kYear) % kYear;
    const double day = static_cast<double>(in_year) / 86400.0;
    const i64 in_day = ((t % 86400) + 86400) % 86400;
    // the declination: lowest at the December solstice, about 10 days before the year turns
    const double decl = -kAxialTilt * std::cos(2 * kPi * (day + 10) / (static_cast<double>(kYear) / 86400.0));
    // noon at Greenwich at 12:00 UTC; the subsolar point moves west at 15° an hour
    const double lng = -kPi * (static_cast<double>(in_day) / 43200.0 - 1.0);
    return {decl, lng};
}

V3 sun_direction(GameSeconds t) {
    const SunPlace s = subsolar_point(t);
    return unit_from(s.lat, s.lng);
}

} // namespace ucbid::view
