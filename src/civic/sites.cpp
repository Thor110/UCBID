// civic: where the First Centre can start (see sites.hpp).
#include "civic/sites.hpp"

#include "civic/proposal.hpp"
#include "core/random.hpp"
#include "core/text.hpp"

#include <array>

namespace ucbid::civic {

namespace {

using W = Water;

// The OLAP grid's thirteen land stations (§6.1), the quad station at Kymenlaakso first.
const std::array<SiteInfo, 13> kSiteList{{
    {"kymenlaakso", "Kymenlaakso, Finland", "8911262eda7ffff", 60'876'000, 26'416'000, "Easy", 30, W::Plenty, 25,
     2'000'000'000, false, false, "the Fennoscandian Shield: granite and gneiss, among the most stable rock on Earth"},
    {"jalisco", "Jalisco, Mexico", "8949a954a43ffff", 20'203'000, -104'922'000, "", 55, W::Some, 15, 1'500'000'000, true,
     false, "an active margin: volcanic rock, earthquakes"},
    {"sakha", "Sakha (Yakutia), Russia", "89155375d13ffff", 59'339'000, 126'707'000, "", 710, W::Some, 35, 500'000'000,
     false, false, "the Siberian craton, under permafrost"},
    {"hodh", "Hodh ech Chargui, Mauritania", "89557551307ffff", 22'037'000, -6'355'000, "Very hard", 870, W::None, 8,
     100'000'000, false, false, "the West African craton, under the Sahara"},
    {"sharqiyah", "Ash Sharqiyah South, Oman", "89438ac8367ffff", 21'932'000, 58'904'000, "", 65, W::None, 8,
     1'000'000'000, false, false, "the Arabian platform: limestone over the old shield"},
    {"nunavik", "Nunavik, Quebec, Canada", "890e2a47303ffff", 59'531'000, -74'285'000, "", 170, W::Plenty, 35,
     300'000'000, false, false, "the Canadian Shield: stable and remote"},
    {"kalimantan", "Kalimantan Timur, Indonesia", "89688ec7217ffff", -98'000, 116'241'000, "", 120, W::Plenty, 12,
     300'000'000, false, true, "deep weathered ground under the rainforest"},
    {"free_state", "Free State, South Africa", "89bce8d9353ffff", -29'124'000, 26'187'000, "Normal", 420, W::Scarce, 20,
     2'000'000'000, false, false, "the Kaapvaal craton, home of the deepest mines"},
    {"amazonas", "Amazonas, Brazil", "898aea58bb3ffff", 98'000, -63'759'000, "", 900, W::Plenty, 12, 200'000'000, false,
     true, "the Amazon basin's sediments over the old shield"},
    {"south_australia", "South Australia, Australia", "89b9ab6619bffff", -30'381'000, 135'251'000, "", 240, W::Scarce, 15,
     500'000'000, false, false, "the Gawler craton: dry, stable, rich in ores"},
    {"xizang", "Xizang (eastern Tibet), China", "893c4e2e14bffff", 30'196'000, 97'269'000, "", 980, W::Some, 30,
     800'000'000, true, false, "high mountains, folded and faulted"},
    {"alaska", "Alaska, United States", "890c2ab8e83ffff", 64'388'000, -153'962'000, "", 330, W::Plenty, 35, 200'000'000,
     true, false, "permafrost over active faults"},
    {"haut_mbomou", "Haut-Mbomou, Central African Republic", "896a0349893ffff", 6'140'000, 26'252'000, "Hard", 1800,
     W::Plenty, 12, 100'000'000, false, false, "the Congo craton: old, stable rock"},
}};

std::string gw_text(i64 w) {
    if (w >= 1'000'000'000) return std::to_string(w / 1'000'000'000) + "." + std::to_string(w % 1'000'000'000 / 100'000'000) + " GW";
    return std::to_string(w / 1'000'000) + " MW";
}

} // namespace

const char* water_name(Water w) {
    switch (w) {
    case Water::Plenty: return "plentiful";
    case Water::Some: return "some";
    case Water::Scarce: return "scarce";
    case Water::None: return "none";
    }
    return "?";
}

std::span<const SiteInfo> sites() { return kSiteList; }

const SiteTable& earth_sites() {
    static const SiteTable t = [] {
        SiteTable e;
        for (u8 i = 0; i < kSiteList.size(); ++i) {
            e.sites.push_back(kSiteList[i]);
            e.stations.push_back(site_station(i));
        }
        return e;
    }();
    return t;
}

u8 site_by_id(const SiteTable& t, std::string_view id) {
    for (u8 i = 0; i < t.sites.size(); ++i)
        if (t.sites[i].id == id) return i;
    return static_cast<u8>(t.sites.size());
}

u8 station_site(const SiteTable& t, u8 station) {
    for (u8 i = 0; i < t.stations.size(); ++i)
        if (t.stations[i] == station) return i;
    return static_cast<u8>(t.sites.size());
}

std::string station_name(const SiteTable& t, u8 station) {
    const u8 site = station_site(t, station);
    if (site < t.sites.size()) return t.sites[site].place;
    const olap::StationKind kind = olap::stations()[station % olap::stations().size()].kind;
    return std::string("the ") + olap::station_kind_name(kind) + "-station at sea, " +
           olap::place_text(grid_layout().station_at(station % olap::stations().size()), 1);
}

u8 random_site(const SiteTable& t, Seed world) {
    Rng r(world.child("site"));
    return static_cast<u8>(r.between(0, static_cast<i64>(t.sites.size()) - 1));
}

std::vector<u8> sites_by_difficulty(const SiteTable& t) {
    std::vector<u8> out;
    for (std::string_view d : {"Easy", "Normal", "Hard", "Very hard"})
        for (u8 i = 0; i < t.sites.size(); ++i)
            if (t.sites[i].difficulty == d) out.push_back(i);
    return out;
}

namespace {
std::string spaced(std::string_view v) { // one word of the log: "%" and spaces written as %25 and %20
    std::string out;
    for (char ch : v) out += ch == ' ' ? std::string("%20") : ch == '%' ? std::string("%25") : std::string(1, ch);
    return out;
}
std::string unspaced(std::string_view v) {
    std::string out;
    for (usize i = 0; i < v.size(); ++i) {
        if (v[i] == '%' && v.substr(i, 3) == "%20") out += ' ', i += 2;
        else if (v[i] == '%' && v.substr(i, 3) == "%25") out += '%', i += 2;
        else out += v[i];
    }
    return out;
}
} // namespace

std::string place_to_text(const SiteInfo& s, u8 station) {
    static constexpr const char* kWaterWord[] = {"plenty", "some", "scarce", "none"};
    return "station=" + std::to_string(station) + " id=" + spaced(s.id) + " cell=" + spaced(s.cell) +
           " lat=" + std::to_string(s.lat_udeg) + " lng=" + std::to_string(s.lng_udeg) + " coast=" + std::to_string(s.coast_km) +
           " water=" + kWaterWord[static_cast<u8>(s.water)] + " cooling=" + std::to_string(s.cooling_w_m2) +
           " grid=" + std::to_string(s.grid_w) + " seismic=" + (s.seismic ? "1" : "0") + " forest=" + (s.forest ? "1" : "0") +
           " difficulty=" + (s.difficulty.empty() ? std::string("-") : spaced(s.difficulty)) + " place=" + spaced(s.place) +
           " rock=" + spaced(s.rock);
}

bool place_from_text(std::string_view text, SiteInfo& s, u8& station) {
    s = SiteInfo{};
    int seen = 0;
    for (const std::string_view word : split_words(text)) {
        const usize eq = word.find('=');
        if (eq == std::string_view::npos) return false;
        const std::string_view key = word.substr(0, eq), value = word.substr(eq + 1);
        const std::optional<i64> parsed = parse_i64(value);
        const bool number = parsed.has_value();
        const i64 n = parsed.value_or(0);
        if (key == "station" && number && n >= 0 && n < olap::GridFacts::kStations) station = static_cast<u8>(n), seen |= 1;
        else if (key == "id") s.id = unspaced(value), seen |= 2;
        else if (key == "cell") s.cell = unspaced(value);
        else if (key == "lat" && number) s.lat_udeg = static_cast<i32>(n);
        else if (key == "lng" && number) s.lng_udeg = static_cast<i32>(n);
        else if (key == "coast" && number && n >= 0) s.coast_km = static_cast<i32>(n);
        else if (key == "water") {
            if (value == "plenty") s.water = Water::Plenty;
            else if (value == "some") s.water = Water::Some;
            else if (value == "scarce") s.water = Water::Scarce;
            else if (value == "none") s.water = Water::None;
            else return false;
        } else if (key == "cooling" && number && n > 0) s.cooling_w_m2 = static_cast<i32>(n);
        else if (key == "grid" && number && n >= 0) s.grid_w = n;
        else if (key == "seismic") s.seismic = value == "1";
        else if (key == "forest") s.forest = value == "1";
        else if (key == "difficulty") s.difficulty = value == "-" ? std::string() : unspaced(value);
        else if (key == "place") s.place = unspaced(value), seen |= 4;
        else if (key == "rock") s.rock = unspaced(value);
        else return false;
    }
    return seen == 7;
}

const SiteInfo& site_info(u8 site) { return kSiteList[site < kSiteList.size() ? site : kDefaultSite]; }

u8 site_by_id(std::string_view id) {
    for (u8 i = 0; i < kSiteList.size(); ++i)
        if (kSiteList[i].id == id) return i;
    return static_cast<u8>(kSiteList.size());
}

u8 random_site(Seed world) {
    Rng r(world.child("site"));
    return static_cast<u8>(r.between(0, static_cast<i64>(kSiteList.size()) - 1));
}

std::vector<u8> sites_by_difficulty() {
    std::vector<u8> out;
    for (std::string_view d : {"Easy", "Normal", "Hard", "Very hard"})
        for (u8 i = 0; i < kSiteList.size(); ++i)
            if (kSiteList[i].difficulty == d) out.push_back(i);
    return out;
}

const olap::Layout& grid_layout() {
    static const olap::Layout layout(olap::kDefaultOrientation);
    return layout;
}

u8 site_station(u8 site) {
    static const std::vector<u8> at = [] {
        std::vector<u8> v;
        for (const SiteInfo& s : kSiteList) v.push_back(static_cast<u8>(grid_layout().nearest_station(s.lat_udeg, s.lng_udeg)));
        return v;
    }();
    return at[site < at.size() ? site : kDefaultSite];
}

u8 station_site(u8 station) {
    for (u8 i = 0; i < kSiteList.size(); ++i)
        if (site_station(i) == station) return i;
    return static_cast<u8>(kSiteList.size());
}

std::string station_name(u8 station) {
    const u8 site = station_site(station);
    if (site < kSiteList.size()) return std::string(kSiteList[site].place);
    const olap::StationKind kind = olap::stations()[station % olap::stations().size()].kind;
    return std::string("the ") + olap::station_kind_name(kind) + "-station at sea, " +
           olap::place_text(grid_layout().station_at(station % olap::stations().size()), 1);
}

i64 camp_cooling_w(const SiteInfo& s) { return kCampCoolingW * s.cooling_w_m2 / 25; }

i64 pit_cooling_w(const SiteInfo& s, i32 radius_m) {
    if (radius_m <= 0) return 0;
    const i64 r = radius_m;
    return r * r * 355 / 113 * s.cooling_w_m2; // pi as 355/113
}

i64 water_w_per_person(const SiteInfo& s) {
    static constexpr i64 kW[4] = {20, 50, 150, 400};
    return kW[static_cast<u8>(s.water)];
}

std::vector<SiteArgument> site_case(const SiteInfo& s) {
    std::vector<SiteArgument> out;
    auto say = [&](u8 team, bool for_it, std::string text) { out.push_back({team, for_it, std::move(text)}); };
    const std::string coast = group_thousands(s.coast_km) + " km";
    // the heat (Deep Sink): how far the sea is
    if (s.coast_km <= 100) say(kDeepSink, true, "The sea is " + coast + " away: the heat has somewhere to go.");
    else if (s.coast_km >= 400) say(kDeepSink, false, coast + " from the sea: every heat loop is a tunnel that long.");
    else say(kDeepSink, false, coast + " from the sea: a long heat loop, but one.");
    // the water (Aquifer Guard, Closed Loop)
    switch (s.water) {
    case Water::Plenty: say(kAquiferGuard, true, "Water everywhere: guard it, and it will last."); break;
    case Water::Some: say(kClosedLoop, true, "Some water: enough, if every litre goes round again."); break;
    case Water::Scarce: say(kAquiferGuard, false, "Little water: the wells go deep and the pipes go far."); break;
    case Water::None: say(kClosedLoop, false, "No water: every litre made from the sea and piped " + coast + "."); break;
    }
    // the power (Old Fleet)
    if (s.grid_w >= 1'500'000'000) say(kOldFleet, true, gw_text(s.grid_w) + " of the old grid on the doorstep.");
    else if (s.grid_w <= 300'000'000) say(kOldFleet, false, "Hardly any grid: " + gw_text(s.grid_w) + ", far from the old plants.");
    else say(kOldFleet, true, gw_text(s.grid_w) + " of the old grid, and room to tie in more.");
    // the ground (Deep Bore, Shallow First)
    if (s.seismic) say(kShallowFirst, false, "Earthquakes: the walls must stand them.");
    else say(kDeepBore, true, "Stable ground, " + std::string(s.rock) + ".");
    // the air (Closed Loop)
    if (s.cooling_w_m2 <= 10) say(kClosedLoop, false, "Desert heat: the air takes little of the pit's heat.");
    else if (s.cooling_w_m2 >= 30) say(kClosedLoop, true, "Cold air: the open pit sheds its heat easily.");
    // the surface (Rewild)
    if (s.forest) say(kRewild, false, "Rainforest: the pit and its spoil would clear it.");
    else say(kWorkFirst, true, "Nothing here the great work would harm that it cannot mend.");
    return out;
}

} // namespace ucbid::civic
