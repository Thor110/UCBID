// sim: the great work's crews, their skills and their training (DESIGN.md §11.10, §11.11; the night's N12).
//
// Everyone towards what they are best at. The works need people with particular skills, to build them
// and then to run them; the people come with the skills the old world gave them, and training closes
// the gap.
//
//   - Seven skills: excavation (miners, tunnellers, drillers), construction (the trades), power (plant
//     operators, electricians), farming, care (health and social care), engagement (the community
//     engagement units) and research.
//   - Who comes: of the world's working-age people, each skill's share of the 2020s' employment (the
//     ILO's figures: mining and quarrying 0.6%, construction 7.5%, utilities 0.5%, agriculture 26%,
//     health and social work 6%, community and social workers 0.3%, researchers 0.4%), and of those,
//     one in twenty volunteers for the great work.
//   - What the works need. To build: a worker-year for every 150 t of the bill (heavy civil works), and
//     one for every 250,000 t of rock bored, split by the kind of work; to run: a plant's staff (a
//     gigawatt of fission 700, of geothermal 200), a mine's 2,000, a terrace level's farmers, a relief
//     city's carers and its engagement units. The dig's crew and the camp's count too.
//   - A work that begins short of a skill takes longer: its build time stretched by its need over what
//     is spare, at most four times. The AI promises the stretched time.
//   - Training centres train 2,000 people a year each; a working life is 35 years. Standing orders say
//     where the trained go: by default to the skill most short; or evenly across all seven.
#pragma once

#include "civic/works.hpp"

#include <array>

namespace ucbid::sim {

enum class Skill : u8 { Excavation, Construction, Power, Farming, Care, Engagement, Research, Count };
constexpr usize kSkills = static_cast<usize>(Skill::Count);
using Skills = std::array<i64, kSkills>;
const char* skill_name(Skill s); // "excavation"

enum class Orders : u8 { Shortest, Even, Count };
const char* orders_name(Orders o); // "the skill most short"
const char* orders_id(Orders o);   // "shortest"

constexpr i64 kVolunteerPct = 5;
constexpr i64 kBuildTonnesPerWorkerYear = 150;
constexpr i64 kTrainedPerCentreYear = 2'000;
constexpr i64 kWorkingLifeYears = 35;
constexpr i64 kMostStretch = 4;

// A skill's share of the world's workers, in ten-thousandths.
i64 skill_share_bp(Skill s);
// The volunteers of each skill among so many workers.
Skills volunteers(i64 workers);
// What a work takes to build, people a year, by skill; and to run once in service.
Skills build_crew(civic::Work w, const civic::WorkAtSite& at);
Skills run_crew(civic::Work w);
// A build time stretched for want of crews: by the greatest need over what is spare, at most four times.
GameSeconds stretched(GameSeconds build, const Skills& need, const Skills& spare);
// The trained after `dt` seconds at `rate` a year, from `trained`: dT/dt = rate − T/35 years.
i64 trained_after(i64 trained, i64 rate, GameSeconds dt);

} // namespace ucbid::sim
