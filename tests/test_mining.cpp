// Mines and the works' upkeep (the night's N7 and N10).
#include "test.hpp"

#include "sim/mining.hpp"
#include "sim/world.hpp"

#include <algorithm>
#include <vector>

using namespace ucbid;
using namespace ucbid::sim;
using civic::Material;
using civic::Work;

TEST("mining", "deposits: drawn from the seed, the same each time, about the grade-tonnage medians") {
    CHECK(deposits_for(Seed{3}, 2) == deposits_for(Seed{3}, 2));
    std::vector<i64> iron_ore, copper_grade;
    i32 bauxite_north = 0, bauxite_tropics = 0;
    for (u64 seed = 1; seed <= 300; ++seed) {
        for (const Deposit& d : deposits_for(Seed{seed}, 0)) { // Kymenlaakso, 61° N
            CHECK(d.ore_t > 0 && d.grade_ppm > 0 && d.grade_ppm <= 700'000);
            CHECK(d.distance_km >= 2 && d.distance_km <= 60 && d.depth_m >= 0 && d.depth_m <= 1500);
            if (d.metal == Material::Steel) iron_ore.push_back(d.ore_t);
            if (d.metal == Material::Copper) copper_grade.push_back(d.grade_ppm);
            bauxite_north += d.metal == Material::Aluminium;
        }
        for (const Deposit& d : deposits_for(Seed{seed}, 6)) bauxite_tropics += d.metal == Material::Aluminium; // Kalimantan
        // best first within each metal
        const std::vector<Deposit> ds = deposits_for(Seed{seed}, 6);
        for (usize i = 1; i < ds.size(); ++i)
            if (ds[i].metal == ds[i - 1].metal) CHECK(contained_t(ds[i]) <= contained_t(ds[i - 1]));
    }
    CHECK_EQ(bauxite_north, 0); // laterites only in the tropics
    CHECK(bauxite_tropics > 100);
    auto median = [](std::vector<i64> v) { std::sort(v.begin(), v.end()); return v[v.size() / 2]; };
    CHECK(iron_ore.size() > 200 && copper_grade.size() > 200);
    const i64 ore = median(iron_ore), grade = median(copper_grade);
    CHECK(ore > 230'000'000 / 2 && ore < 230'000'000 * 2);
    CHECK(grade > 4'400 / 2 && grade < 4'400 * 2);
}

TEST("mining", "a mine: its metal and its power, and the common rock a poor ore") {
    CHECK_EQ(mine_metal_tpy(500'000), i64{4'400'000}); // 10 Mt of 50% iron ore, 88% recovered
    CHECK_EQ(mine_metal_tpy(crustal_ppm(Material::Copper)), i64{528});
    // 30 kWh a tonne of ore: 300 GWh a year, 34 MW, before the metal is made
    CHECK_EQ(mine_power_w(0, Material::Copper), mul_div(300'000'000, 3'600'000, kYear));
    CHECK(mine_power_w(240'000, Material::Aluminium) > mine_power_w(500'000, Material::Steel)); // the smelter's power
    CHECK(mine_power_w(500'000, Material::Steel) < 3'000'000'000); // a few GW at most
    for (Material m : kMinedMetals) CHECK(crustal_ppm(m) > 0 && processing_kwh_per_t(m) > 0);
}

TEST("mining", "upkeep: a work's life, what a renewal must find anew, and recovery cuts it") {
    CHECK_EQ(service_life_years(Work::Pit), 0);
    CHECK_EQ(service_life_years(Work::Survey), 0);
    CHECK(service_life_years(Work::Geothermal) > 0 && service_life_years(Work::Fission) > service_life_years(Work::Geothermal));
    CHECK(upkeep_new_permille(false, false) > upkeep_new_permille(true, false));
    CHECK(upkeep_new_permille(true, false) > upkeep_new_permille(true, true));
    CHECK_EQ(upkeep_tpy(Work::Pit, Material::Steel, 500), i64{0});
    const i64 bill = civic::work_info(Work::Geothermal).bill[civic::index(Material::Steel)];
    CHECK_EQ(upkeep_tpy(Work::Geothermal, Material::Steel, 500), bill * 60 / 100 * 500 / 1000 / 30);
    CHECK(upkeep_tpy(Work::Geothermal, Material::Steel, 10) < upkeep_tpy(Work::Geothermal, Material::Steel, 500));
}

TEST("mining", "in the world: a mine needs a survey, fills the yard, and upkeep waits for a work's first life") {
    World w = World::create(Seed{7}, 8);
    std::vector<Event> ev;
    CHECK(!w.deposits_known());
    CHECK(!w.can_propose(Work::Mine));
    CHECK_EQ(w.condition_permille(), i64{1000});
    CHECK(w.propose_work(Work::Survey) != 0);
    for (int y = 0; y < 30 && w.works_count(Work::Survey) == 0; ++y) w.step(kYear, ev);
    CHECK(w.deposits_known());
    CHECK(w.can_propose(Work::Mine));
    CHECK(w.propose_work(Work::Mine) != 0);
    for (int y = 0; y < 30 && w.works_count(Work::Mine) == 0; ++y) w.step(kYear, ev);
    CHECK_EQ(w.works_count(Work::Mine), 1);
    CHECK_EQ(w.mines().size(), usize{1});
    CHECK(w.mines()[0].metal == kMinedMetals[0]);
    const i64 steel = w.site().yard[civic::index(Material::Steel)];
    const i64 aggregate = w.site().yard[civic::index(Material::Aggregate)];
    w.step(kYear, ev);
    CHECK(w.site().yard[civic::index(Material::Steel)] > steel);
    CHECK(w.site().yard[civic::index(Material::Aggregate)] > aggregate);
    CHECK(w.mines_w() > 0);
    // nothing has yet outlived its first life: no upkeep, nothing owed
    for (usize m = 0; m < civic::kMaterialCount; ++m) CHECK_EQ(w.upkeep_debt()[m], i64{0});
    CHECK_EQ(w.condition_permille(), i64{1000});
}
