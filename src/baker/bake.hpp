// baker: the Earth anchor from its sources (DESIGN.md §10.1, roadmap steps 4 and 5).
#pragma once

#include "planet/earth.hpp"
#include "planet/grid.hpp"

#include <functional>
#include <string>

namespace ucbid::baker {

// The source files, as downloaded (see docs/BUILDING.md, "Baking the Earth").
struct BakeInputs {
    std::string etopo;      // ETOPO_2022_v1_60s_N90W180_surface.tif
    std::string admin0;     // ne_10m_admin_0_countries.zip
    std::string admin1;     // ne_10m_admin_1_states_provinces.zip
    std::string land;       // ne_10m_land.zip
    std::string glim;       // hartmann-moosdorf_2012.zip (GLiM v1.0, the 0.5-degree grid)
    std::string plates;     // PB2002_plates.json (fraxen/tectonicplates, GeoJSON)
    std::string steps;      // PB2002_steps.json
    std::string licences;   // docs/DATA-LICENCES.md: every source must be "cleared" there
    int resolution = 5;
    unsigned threads = 0;   // 0: as many as the machine has
};

struct BakeResult {
    planet::Earth earth;
    std::string error; // empty on success
};

// Bakes the anchor. Progress, a line at a time, goes to log. The result depends only on the source
// files: the threads split the work, never the answer.
BakeResult bake(const BakeInputs& in, const planet::Grid& grid, const std::function<void(const std::string&)>& log);

// Whether docs/DATA-LICENCES.md (its text given) records the dataset as cleared: the table row that
// starts with the dataset's name must say **cleared**.
bool licence_cleared(const std::string& licences_text, const std::string& dataset);

} // namespace ucbid::baker
