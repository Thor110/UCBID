// ui: the stocks and flows (DESIGN.md §11.2 to §11.5; roadmap step 8), on B: the First Centre's power
// and its fuel, where its heat goes, what lies in the yard, the crew's waste and the compost printers,
// and the old cities' stock it draws on. Each line is the world's own figure at this moment
// (sim::World::flows and site); nothing here is kept.
#include "ui/panel.hpp"
#include "ui/screens.hpp"

#include "core/fixed.hpp"
#include "core/text.hpp"

#include <algorithm>
#include <cstdio>

namespace ucbid::ui {

namespace pal = palette;

std::string tonnes_text(i64 t);
std::string pace_text(i64 pace);

namespace {

std::string watts(i64 w) {
    char buf[32];
    if (w >= 1'000'000'000) std::snprintf(buf, sizeof buf, "%.2f GW", static_cast<double>(w) / 1e9);
    else if (w >= 1'000'000) std::snprintf(buf, sizeof buf, "%.0f MW", static_cast<double>(w) / 1e6);
    else std::snprintf(buf, sizeof buf, "%s W", group_thousands(w).c_str());
    return buf;
}

std::string degrees(i64 mk) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%.2f", static_cast<double>(mk) / 1000.0);
    return buf;
}

// Tonnes, closer than tonnes_text where they are small.
std::string t_text(i64 t) { return t >= 1'000'000 ? tonnes_text(t) : group_thousands(t) + " t"; }

std::string years(i64 stock, i64 per_year) {
    if (per_year <= 0) return "over a million years";
    const i64 y = stock / per_year;
    return y >= 1'000'000 ? "over a million years" : group_thousands(y) + " years";
}

} // namespace

float Interface::draw_flows(const UiInput& in, float x, float w, float h, DrawList& out) {
    (void)h;
    if (!flows_open_ || !session_) return 0;
    const float s = text_scale();
    const float g = DrawList::kGlyph * s;
    const sim::World& world = session_->world();
    const sim::Site& site = world.site();
    const sim::Flows f = world.flows();
    using civic::Material;
    const auto yard = [&](Material m) { return site.yard[civic::index(m)]; };

    Panel p;
    p.wrap_at(64);
    p.title("Stocks and flows: the First Centre", "B closes");

    // power
    p.heading("Power", watts(f.demand_w) + " of " + watts(f.supply_w), f.demand_w >= f.supply_w ? pal::kAlarm : pal::kTeal);
    const civic::SiteInfo& where = civic::site_info(world.site_index());
    p.para("The legacy grid: " + watts(where.grid_w) + " here, and 3 GW more for each tie (" + std::to_string(f.grid_ties) +
               " tied in)",
           pal::kDim);
    if (f.geothermal + f.fission + f.fusion > 0) {
        std::string own;
        auto add = [&](i32 n, const char* one, const char* many) {
            if (n > 0) own += (own.empty() ? "" : ", ") + std::to_string(n) + " " + (n == 1 ? one : many);
        };
        add(f.geothermal, "geothermal plant", "geothermal plants");
        add(f.fission, "fission plant", "fission plants");
        add(f.fusion, "fusion plant", "fusion plants");
        p.para("The First Centre's own: " + own + ", " + watts(f.own_w) + (f.fission > 0 && f.fission_w == 0 ? " (its reactors without fuel)" : "") +
                   ": the plants with no fuel first, then its reactors, then the old grid",
               pal::kTeal);
        if (f.fission > 0)
            p.para(world.researched(civic::Effect::FastReactors) ? "Its reactors breed their fuel: 3.3 t of uranium a GW-year, not 200"
                                                                 : "Its reactors burn 200 t of uranium a GW-year, as the old fleet's do",
                   pal::kDim, 1);
    } else if (!site.fuel_spent)
        p.para("The First Centre has no power of its own yet: when the legacy uranium is spent, the old grid goes dark", pal::kDim);
    if (f.residents > 0) {
        p.para("The people: " + watts(f.life_w) + " for their homes, water, air and food, before the dig");
        // food (the night's N4): the sun's benches first, the deep farms' power for the rest
        const i64 by_sun = std::min(f.sun_fed, f.residents);
        p.para("Their food: " + group_thousands(by_sun) + " fed from the sunlit benches (" + group_thousands(f.sun_fed) +
                   " could be, at this latitude); " + group_thousands(f.residents - by_sun) + " from the deep farms, " +
                   (world.electrosynthetic_food() ? "electrosynthetic food at 0.7 kW a person: " : "crops under LEDs and microbial protein at 6.6 kW a person: ") +
                   watts(f.food_w),
               pal::kDim, 1);
    }
    // mines and upkeep (the night's N7 and N10)
    if (!world.mines().empty()) {
        std::string what;
        for (const sim::Mine& m : world.mines()) {
            if (!what.empty()) what += ", ";
            what += std::string(civic::material_info(m.metal).name) + (m.deposit < 0 ? " (from the common rock)" : "");
        }
        p.para("The mines: " + std::to_string(world.mines().size()) + " (" + what + "), " + watts(f.mines_w) +
                   (f.mines_share < 1000 ? ", held to " + std::to_string(f.mines_share / 10) + "% by the power" : std::string()),
               pal::kDim);
    } else if (world.deposits_known()) {
        p.para("The survey knows " + std::to_string(world.deposits().size()) + " ore deposits within 60 km: none is worked yet", pal::kDim);
    }
    {
        const civic::Tonnes due = world.upkeep_tpy();
        i64 yearly = 0, owed = 0;
        for (usize m = 0; m < civic::kMaterialCount; ++m) yearly += due[m], owed += world.upkeep_debt()[m];
        if (yearly > 0)
            p.para("Upkeep: " + t_text(yearly) + " a year to renew the works" +
                       (owed > 0 ? "; " + t_text(owed) + " owed, and the works at " + std::to_string(f.condition / 10) + "%" : std::string()),
                   owed > 0 ? pal::kAmber : pal::kDim);
    }
    p.para("The works camp: " + watts(f.camp_w) + "; the dig: " + watts(f.dig_w) +
           (f.pace > 0 ? " at " + pace_text(f.pace) : std::string()) + "; crew " + group_thousands(f.crew));
    if (f.pace_asked > 0 && f.pace < f.pace_asked)
        p.para(f.pace > 0 ? "The dig is held below its approved " + pace_text(f.pace_asked) + ": tie in more of the grid"
                          : "The dig has stopped: the grid has nothing to give it",
               pal::kAlarm);
    const i64 uranium = world.legacy_total(Material::Uranium);
    if (site.fuel_spent) {
        p.para(f.own_w > 0 ? "The legacy uranium is spent: the old grid is dark, and the deep rock carries the First Centre."
                           : "The legacy uranium is spent: the old grid is dark.",
               f.own_w > 0 ? pal::kAmber : pal::kAlarm);
    } else {
        p.para("Fuel: " + (f.fuel_tpy > 0 ? t_text(f.fuel_tpy) : std::string("under 1 t")) + " of uranium a year, of " +
               t_text(uranium) + " left: " + years(uranium, f.fuel_tpy));
    }
    p.para("Delivered so far: " + group_thousands(site.energy_mwh / 1000) + " GWh, burning " + t_text(site.fuel_t) +
               (site.sea_uranium_t > 0 ? ", " + t_text(site.sea_uranium_t) + " of it from the sea" : std::string()),
           pal::kDim);

    // heat
    p.gap();
    p.heading("Heat", watts(f.heat_w) + " made", f.to_rock_w > 0 ? pal::kAmber : pal::kTeal);
    p.para("To the air: " + watts(f.to_air_w) + " of " + watts(f.air_w) + " (the camp's cooling" +
           (site.pit_radius_m > 0 ? std::string(f.roofs > 0 ? " and the pit's open part)" : " and the open pit)") : ")") +
           ", at " + std::to_string(where.cooling_w_m2) + " W a square metre here");
    p.para("To the sea: " + watts(f.to_sea_w) + " of " + watts(f.sea_w) + " (" + std::to_string(f.sea_loops) + (f.sea_loops == 1 ? " loop)" : " loops)"));
    const i64 mk = civic::rock_warming_mk(site.rock_heat_gj);
    p.para("Into the rock: " + watts(f.to_rock_w) + "; spreading beyond: " + watts(f.rock_leak_w), f.to_rock_w > 0 ? pal::kAmber : pal::kText);
    p.para("The rock round the works has warmed " + degrees(mk) + " degrees", mk >= 10'000 ? pal::kAlarm : pal::kDim, 1);
    {
        // the deep ocean's warming, in billionths of a degree: one site barely touches it
        // (GJ / (PJ a degree * a million GJ a PJ) degrees, times a billion)
        const i64 nano = mul_div(site.ocean_heat_gj, 1000, civic::kOceanPJPerK);
        p.para("The deep ocean has taken " + group_thousands(site.ocean_heat_gj / 1'000'000) + " PJ: " +
                   group_thousands(nano) + " billionths of a degree warmer",
               pal::kDim, 1);
    }

    // the yard
    p.gap();
    p.heading("The yard", "the pit's rock, the works' leftovers");
    bool any = false;
    for (usize m = 0; m < civic::kMaterialCount; ++m) {
        const i64 t = site.yard[m];
        if (t <= 0) continue;
        any = true;
        p.para(std::string(civic::material_info(static_cast<Material>(m)).name) + "  " + t_text(t), pal::kText, 1);
    }
    if (!any) p.para("Empty.", pal::kDim, 1);
    if (f.placings > 0 || site.placed_t > 0)
        p.para("Placed on the worked ground: " + t_text(site.placed_t) + "; up to " + t_text(f.placing_tpy) + " a year", pal::kDim);

    // the people (step 9)
    p.gap();
    {
        const sim::Keeps& k = f.keeps;
        const i64 can = k.least();
        p.heading("The people", group_thousands(f.residents) + " of " + group_thousands(can) + " it can keep",
                  f.residents > 0 && f.residents >= can && can < k.homes ? pal::kAmber : pal::kTeal);
        p.para("Homes " + group_thousands(k.homes) + " (" + std::to_string(f.terraces) + " terrace level" +
               (f.terraces == 1 ? "" : "s") + ", " + std::to_string(f.roofs) + " roof stage" + (f.roofs == 1 ? "" : "s") +
               "); water " + group_thousands(k.water) + "; air " + group_thousands(k.air) + "; food " +
               group_thousands(k.food) + "; power " + group_thousands(k.power));
        if (can == 0 && f.residents == 0)
            p.para("No one can live here yet: it is short of " + std::string(k.short_of()) + ".", pal::kDim);
        else if (f.residents < can)
            p.para("Moving in: a party of " + group_thousands(civic::kArrivalParty) + " a month while there is room", pal::kDim);
        else
            p.para("Full: it is short of " + std::string(k.short_of()) + " for more", pal::kDim);
        if (f.residents > 0 || site.farmed_t > 0)
            p.para("The farms: " + t_text(f.farms_tpy) + " of compost a year; " + t_text(site.farmed_t) + " so far" +
                       (site.hungry_t > 0 ? "; " + t_text(site.hungry_t) + " wanted and not found" : std::string()),
                   site.hungry_t > 0 ? pal::kAmber : pal::kDim);
        if (site.moved_out > 0) p.para(group_thousands(site.moved_out) + " have left, for want of what keeps them", pal::kAmber);
        if (site.sustained_at >= 0)
            p.para("Self-sustaining since " + format_game_time(site.sustained_at), pal::kTeal);
    }

    // the crew's waste
    p.gap();
    p.heading(f.residents > 0 ? "The waste" : "The camp's waste", f.recycling > 0 ? "recycled" : "no recycling centre", f.recycling > 0 ? pal::kTeal : pal::kAmber);
    p.para("The jars: " + t_text(f.jars_tpy) + " of organics a year; " + t_text(yard(Material::Organics)) + " waiting");
    p.para(f.printers > 0 ? std::to_string(f.printers) + " compost printer" + (f.printers > 1 ? "s" : "") + " taking up to " +
                                t_text(f.printing_tpy) + " a year: " + t_text(site.compost_t) + " of compost so far"
                          : "No compost printer: the jars wait",
           f.printers > 0 ? pal::kText : pal::kDim);
    p.para(f.recycling > 0 ? "Metals, glass and polymers back into stock: " + t_text(site.recovered_t) + " so far"
                           : "Metals, glass and polymers all go to be placed",
           pal::kDim);

    // the old cities' stock
    p.gap();
    p.heading("The old cities' stock", "drawn so far");
    {
        std::string line;
        for (Material m : {Material::Steel, Material::Aggregate, Material::Cement, Material::Copper, Material::Aluminium,
                           Material::Polymers, Material::Uranium}) {
            const i64 drawn = world.legacy_drawn()[civic::index(m)];
            line += (line.empty() ? "" : "; ") + std::string(civic::material_info(m).name) + " " + t_text(world.legacy_total(m)) +
                    " (" + t_text(drawn) + ")";
        }
        p.para(line, pal::kText, 1);
    }
    if (site.shortfall_t > 0) p.para("Found nowhere: " + t_text(site.shortfall_t), pal::kAlarm, 1);

    p.place(&panel_states_["flows"], panel_room(w, h));
    const Rect r = p.draw(in, out, x, g * 4.4f, g * 30, w * 0.4f, s, pal::kTeal);
    panels_.push_back(r);
    return r.x + r.w;
}

} // namespace ucbid::ui
