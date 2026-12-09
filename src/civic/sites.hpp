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
    std::string_view id;    // "kymenlaakso"
    std::string_view place; // "Kymenlaakso, Finland"
    std::string_view cell;  // the block (H3, resolution 9) at the pit's centre
    i32 lat_udeg, lng_udeg; // micro-degrees, for the record
    std::string_view difficulty; // "Easy", or empty
    i32 coast_km;
    Water water;
    i32 cooling_w_m2;       // the air's take, a square metre of the open pit
    i64 grid_w;             // the legacy grid on the doorstep
    bool seismic;           // an active margin or faults
    bool forest;            // rainforest: the Ecology committee objects
    std::string_view rock;  // the ground, in a line
};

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
