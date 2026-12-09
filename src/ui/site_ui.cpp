// ui: the opening debate (DESIGN.md §6.1, §6.2.1; roadmap step 9): where the First Centre starts. The
// committees' teams argue for and against each candidate from its figures (civic::site_case); the AI's
// analysis is before them, with the rock beneath each site from the geology where the Earth anchor has
// it; the player's pick is the committees' decision, and the difficulty. It shows at the start of a new
// game, until a site is chosen or anything is proposed.
#include "ui/panel.hpp"
#include "ui/screens.hpp"

#include "civic/sites.hpp"
#include "core/text.hpp"

#include <cstdio>
#include <cstdlib>

namespace ucbid::ui {

namespace pal = palette;

bool Interface::debating() const {
    return session_ && !session_->world().site_chosen() && session_->world().proposals().empty();
}

const std::string& Interface::site_rock(u8 site) {
    auto it = site_rock_.find(site);
    if (it != site_rock_.end()) return it->second;
    std::string line;
    if (geology_ && grid_) {
        if (const auto cell = grid_->parse(std::string(civic::site_info(site).cell))) {
            if (const auto index = geology_->earth().index_of(*cell)) {
                const gen::Column c = geology_->column(*index);
                const gen::Layer* rock = nullptr;
                const gen::Layer* soil = nullptr;
                for (const gen::Layer& l : c.layers) {
                    if (l.rock == gen::Rock::Soil && !soil) soil = &l;
                    else if (l.rock != gen::Rock::Ice && !rock) rock = &l;
                }
                if (rock)
                    line = "Beneath it: " + std::string(gen::rock_info(rock->rock).name) + " (" +
                           gen::provenance_name(rock->provenance) + ")" +
                           (soil ? " under " + group_thousands(soil->bottom) + " m of soil" : std::string()) +
                           "; buildable to " + group_thousands(c.buildable_m) + " m";
            }
        }
    }
    return site_rock_.emplace(site, line).first->second;
}

void Interface::choose_site(u8 site) {
    if (!session_) return;
    // the horizon chosen with it (step 13), logged first; the default needs no entry
    const GameSeconds horizon = sim::horizon_presets()[static_cast<usize>(horizon_pick_)];
    if (horizon != session_->world().horizon() && !session_->set_horizon_years(horizon / kYear)) return;
    // and what the General Meeting's dismissal of the AI means (step 14); the default needs no entry
    if (dismissal_ends_pick_ && !session_->world().dismissal_ends() && !session_->set_dismissal_ends(true)) return;
    if (!session_->choose_site(site)) return;
    const civic::SiteInfo& s = civic::site_info(site);
    status("The committees agree: the First Centre starts at " + std::string(s.place) +
           (s.difficulty.empty() ? std::string(".") : " (" + std::string(s.difficulty) + ")."));
    centre_tried_ = false; // its column and pit, there
    update_pit();
    tutorial_open_ = true;
    go_to_first_centre();
}

float Interface::draw_site_debate(const UiInput& in, float w, float h, DrawList& out) {
    (void)h;
    if (!debating()) return 0;
    const float s = text_scale();
    const float g = DrawList::kGlyph * s;
    const civic::SiteInfo& site = civic::site_info(site_shown_);
    Panel p;
    p.wrap_at(80);
    p.title("Where the First Centre starts", "the opening debate");
    p.para("The committees of the world decide where the great work begins: always at one of the OLAP grid's thirteen "
           "land stations. The AI puts its analysis of each before them; their teams argue it out. The choice is the "
           "difficulty: every site is harder or easier for real reasons in its figures.",
           pal::kDim);

    // the candidates
    p.gap();
    const std::vector<u8> by_difficulty = civic::sites_by_difficulty();
    {
        std::vector<Panel::Button> row;
        for (u8 i : by_difficulty) {
            const civic::SiteInfo& c = civic::site_info(i);
            row.push_back({std::string(c.difficulty), true, [this, i] { site_shown_ = i; }, i == site_shown_});
        }
        p.buttons(std::move(row));
    }
    p.text("Or any land station:", pal::kDim);
    {
        std::vector<Panel::Button> row;
        for (u8 i = 0; i < civic::sites().size(); ++i) {
            const std::string_view place = civic::site_info(i).place;
            row.push_back({std::string(place.substr(0, place.find(','))), true, [this, i] { site_shown_ = i; }, i == site_shown_});
            if (row.size() == 5 || usize{i} + 1 == civic::sites().size()) p.buttons(std::move(row)), row.clear();
        }
    }

    // the one under discussion
    p.gap();
    p.heading(std::string(site.place), site.difficulty.empty() ? std::string("a land station") : std::string(site.difficulty),
              pal::kAmber);
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.3f\xC2\xB0 %c, %.3f\xC2\xB0 %c", std::abs(site.lat_udeg) / 1e6, site.lat_udeg >= 0 ? 'N' : 'S',
                  std::abs(site.lng_udeg) / 1e6, site.lng_udeg >= 0 ? 'E' : 'W');
    p.para(std::string(buf) + ": " + std::string(site.rock), pal::kDim);
    if (const std::string& rock = site_rock(site_shown_); !rock.empty()) p.para(rock, pal::kDim);
    p.para("The sea " + group_thousands(site.coast_km) + " km away (a heat loop is a tunnel that long); water " +
           civic::water_name(site.water) + " (" + std::to_string(civic::water_w_per_person(site)) +
           " W a person for it); the air takes " + std::to_string(site.cooling_w_m2) +
           " W a square metre of the open pit; the old grid gives " +
           (site.grid_w >= 1'000'000'000 ? std::to_string(site.grid_w / 1'000'000'000) + " GW"
                                         : std::to_string(site.grid_w / 1'000'000) + " MW") +
           " on the doorstep.");
    for (const civic::SiteArgument& a : civic::site_case(site)) {
        const civic::TeamInfo& t = civic::teams()[a.team];
        p.para(std::string(a.for_it ? "For" : "Against") + ", " + std::string(t.name) + ": " + a.text,
               a.for_it ? pal::kTeal : pal::kAmber, 1);
    }
    // the horizon (step 13, §5)
    p.gap();
    p.heading("The horizon", "how long the planet stays habitable", pal::kDim);
    p.choices("Years", {"500 million", "1 billion", "1.5 billion", "2 billion"}, horizon_pick_,
              [this](int k) { horizon_pick_ = k; });
    p.para(horizon_pick_ == 0 ? "The default: the end of the world as a place to grow food in the open, when most land "
                                "plants fail at the surface (the first stage of the end)."
                              : "The stages of the end come in the game, on their own times: the plants fail at 500 "
                                "million years, the oxygen-rich air ends at 1.08 billion, the oceans go at 1.1 billion, "
                                "the biosphere at 1.2.",
           pal::kDim);
    // and dismissal (step 14, §5)
    p.gap();
    p.heading("If the General Meeting dismisses the AI", "", pal::kDim);
    p.choices("Then", {"a new AI takes over", "the game ends"}, dismissal_ends_pick_ ? 1 : 0,
              [this](int k) { dismissal_ends_pick_ = k == 1; });
    p.para(dismissal_ends_pick_ ? "A dismissal is a loss: the game ends with it."
                                : "The default: a new AI takes over the decision log, trusted by no one, under the "
                                  "narrowest mandate, and the game goes on.",
           pal::kDim);
    p.gap();
    p.buttons({{"Start here", true, [this] { choose_site(site_shown_); }, true},
               {"Let the committees choose (random)", true,
                [this] { choose_site(civic::random_site(session_->world().seed())); }, false}});

    p.place(&panel_states_["debate"], panel_room(w, h));
    const Rect r = p.draw(in, out, g, g * 4.4f, g * 30, w * 0.5f, s, pal::kAmber);
    panels_.push_back(r);
    return r.x + r.w;
}

} // namespace ucbid::ui
