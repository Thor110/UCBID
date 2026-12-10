// civic: where the First Centre can start (DESIGN.md §6.1, §6.2; roadmap step 9).
//
// The First Centre is always at one of the OLAP grid's thirteen land stations. The committees decide
// which, in the opening debate: their teams argue for and against each candidate from its data, and the
// player picks there, the choice being the difficulty (Easy, the default, Kymenlaakso; Normal, the Free
// State; Hard, Haut-Mbomou; Very hard, Hodh ech Chargui; or any other station, or one at random).
//
// Each site is harder or easier for real reasons in its figures, which the simulation reads:
//
//   - the coast: a heat loop to the sea is a tunnel that long (§6.2.6), at 4.86 million tonnes of rock
//     and a year of boring for every 10 km, its bill in proportion (30 km at Kymenlaakso);
//   - the water: plentiful, some, scarce or none; the waterworks take 20, 50, 150 or 400 W a person
//     (wells and treatment; deeper wells and longer pipes; desalination at the coast and the pipeline),
//     and their bill one, two, three or four times over;
//   - the climate: how much heat the air will take, as W a square metre of the open pit (35 in the
//     cold, 25 temperate, 12 to 20 in the heat, 8 in the desert), the camp's cooling in proportion
//     (100 MW at 25);
//   - the legacy grid on the doorstep, before any tie: 2 GW at Kymenlaakso, 100 MW in the Sahara.
//
// Distances to the coast are DESIGN.md §6.1's (approximate); the rest are this table's, from the
// places' climate, water and grids as they are known in the 2020s.
#pragma once

#include "core/seed.hpp"
#include "olap/grid.hpp"

#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace ucbid::civic {

enum class Water : u8 { Plenty, Some, Scarce, None };
const char* water_name(Water w); // "plentiful"

struct SiteInfo {
    std::string id;         // "kymenlaakso"
    std::string place;      // "Kymenlaakso, Finland"
    std::string cell;       // the block (H3, resolution 9) at the pit's centre
    i32 lat_udeg = 0, lng_udeg = 0; // micro-degrees, for the record
    std::string difficulty; // "Easy", or empty
    i32 coast_km = 0;
    Water water = Water::Some;
    i32 cooling_w_m2 = 25;  // the air's take, a square metre of the open pit
    i64 grid_w = 0;         // the legacy grid on the doorstep
    bool seismic = false;   // an active margin or faults
    bool forest = false;    // rainforest: the Ecology committee objects
    std::string rock;       // the ground, in a line
    bool operator==(const SiteInfo&) const = default;
};

// A planet's sites: the Earth's thirteen, or those a generated planet's land stations give (random
// planets, roadmap 15), with the station each is at.
struct SiteTable {
    std::vector<SiteInfo> sites;
    std::vector<u8> stations;
    bool operator==(const SiteTable&) const = default;
};
const SiteTable& earth_sites();
u8 site_by_id(const SiteTable& t, std::string_view id); // t.sites.size() if there is none
u8 station_site(const SiteTable& t, u8 station);        // t.sites.size() for a station at sea
std::string station_name(const SiteTable& t, u8 station);
u8 random_site(const SiteTable& t, Seed world);
std::vector<u8> sites_by_difficulty(const SiteTable& t);
// A site as one line of the decision log, and back ("station=4 id=station4 ... place=Tor%20Lake,%20Hessa").
std::string place_to_text(const SiteInfo& s, u8 station);
bool place_from_text(std::string_view text, SiteInfo& s, u8& station);

constexpr u8 kDefaultSite = 0; // Kymenlaakso, Easy
std::span<const SiteInfo> sites();
const SiteInfo& site_info(u8 site);
// By id; sites().size() if there is none.
u8 site_by_id(std::string_view id);
// The site a "random" start picks, from the world's seed.
u8 random_site(Seed world);
// The four sites by difficulty, in order: Easy, Normal, Hard, Very hard.
std::vector<u8> sites_by_difficulty();

// The OLAP grid's stations (olap/grid.hpp, step 11), in the default orientation, which the sites' places
// are: the station a site is at; the site at a station (sites().size() for one with none: the 13 at
// sea); and a station's name, the site's place for a land station ("Kymenlaakso, Finland"), its kind
// and place for one at sea ("the dual-station at sea, 22.0° S, 173.6° E").
const olap::Layout& grid_layout();
u8 site_station(u8 site);
u8 station_site(u8 station);
std::string station_name(u8 station);

// The site's own figures.
i64 camp_cooling_w(const SiteInfo& s);
i64 pit_cooling_w(const SiteInfo& s, i32 radius_m);
i64 water_w_per_person(const SiteInfo& s);

// The opening debate: what the teams say for and against a site, each line with its team (an index
// into teams()) and whether it is for it.
struct SiteArgument {
    u8 team;
    bool for_it;
    std::string text;
};
std::vector<SiteArgument> site_case(const SiteInfo& s);

} // namespace ucbid::civic
