#include "record/replay.hpp"

#include "core/text.hpp"

namespace ucbid::record {

Session::Session(Seed seed, i32 regions, JobSystem* jobs)
    : world_(sim::World::create(seed, regions)), jobs_(jobs) {
    log_.seed = seed;
    log_.regions = regions;
}

void Session::tick(i64 ticks) {
    for (i64 i = 0; i < ticks; ++i) world_.step(sim::kCloseTick, events_, jobs_);
}

void Session::note(const std::string& text) {
    Entry e;
    e.time = world_.time();
    e.verb = Verb::Note;
    e.text = text;
    log_.entries.push_back(std::move(e));
}

bool Session::transfer(i32 from, i32 to, i64 people) {
    if (!world_.transfer(from, to, people)) return false;
    Entry e;
    e.time = world_.time();
    e.verb = Verb::Transfer;
    e.a = from;
    e.b = to;
    e.c = people;
    log_.entries.push_back(e);
    return true;
}

bool Session::choose_site(u8 site) {
    if (!world_.choose_site(site)) return false;
    Entry e;
    e.time = world_.time();
    e.verb = Verb::Site;
    e.text = world_.site_table().sites[site].id;
    log_.entries.push_back(std::move(e));
    return true;
}

bool Session::set_planet(const gen::PlanetParams& params, const std::string& name, Seed surface,
                         const civic::SiteTable& sites) {
    if (sites.sites.empty() || sites.sites.size() != sites.stations.size() || !world_.set_planet(params, name)) return false;
    Entry e;
    e.time = world_.time();
    e.verb = Verb::Planet;
    e.text = gen::planet_to_text(params, name, surface);
    log_.entries.push_back(e);
    for (usize k = 0; k < sites.sites.size(); ++k) {
        if (!world_.add_place(sites.sites[k], sites.stations[k])) return false;
        Entry pe;
        pe.time = world_.time();
        pe.verb = Verb::Place;
        pe.text = civic::place_to_text(sites.sites[k], sites.stations[k]);
        log_.entries.push_back(std::move(pe));
    }
    return true;
}

bool Session::set_horizon_years(i64 years) {
    if (years < 1 || years > sim::kLongestHorizon / kYear || !world_.set_horizon(years * kYear)) return false;
    Entry e;
    e.time = world_.time();
    e.verb = Verb::Horizon;
    e.a = years;
    log_.entries.push_back(std::move(e));
    return true;
}

bool Session::set_orders(sim::Orders o) {
    if (!world_.set_orders(o)) return false;
    Entry e;
    e.time = world_.time();
    e.verb = Verb::Orders;
    e.text = sim::orders_id(o);
    log_.entries.push_back(std::move(e));
    return true;
}

bool Session::set_dismissal_ends(bool ends) {
    if (!world_.set_dismissal_ends(ends)) return false;
    Entry e;
    e.time = world_.time();
    e.verb = Verb::Dismissal;
    e.a = ends ? 1 : 0;
    log_.entries.push_back(std::move(e));
    return true;
}

bool Session::set_aim(olap::Aim aim) {
    if (!world_.set_aim(aim)) return false;
    Entry e;
    e.time = world_.time();
    e.verb = Verb::Aim;
    e.text = olap::aim_id(aim);
    log_.entries.push_back(std::move(e));
    return true;
}

bool Session::research(u8 topic) {
    if (!world_.choose_research(topic)) return false;
    Entry e;
    e.time = world_.time();
    e.verb = Verb::Research;
    e.text = std::string(civic::topics()[topic].id);
    log_.entries.push_back(std::move(e));
    return true;
}

u32 Session::propose(const civic::PitDraft& draft, const civic::PitFacts& facts) {
    const u32 id = world_.propose(draft, facts);
    if (!id) return 0;
    Entry e;
    e.time = world_.time();
    e.verb = Verb::Propose;
    e.a = id;
    e.text = civic::pit_to_text(draft, facts);
    log_.entries.push_back(std::move(e));
    return id;
}

u32 Session::propose_work(civic::Work kind) {
    const u32 id = world_.propose_work(kind);
    if (!id) return 0;
    Entry e;
    e.time = world_.time();
    e.verb = Verb::Propose;
    e.a = id;
    e.text = "kind=" + std::string(civic::work_info(kind).id);
    log_.entries.push_back(std::move(e));
    return id;
}

u32 Session::propose_line(const civic::LineFacts& facts) {
    const u32 id = world_.propose_line(facts);
    if (!id) return 0;
    Entry e;
    e.time = world_.time();
    e.verb = Verb::Propose;
    e.a = id;
    e.text = "kind=ring_line " + civic::line_to_text(facts);
    log_.entries.push_back(std::move(e));
    return id;
}

u32 Session::propose_relief(i32 region) {
    const u32 id = world_.propose_relief(region);
    if (!id) return 0;
    Entry e;
    e.time = world_.time();
    e.verb = Verb::Propose;
    e.a = id;
    e.text = "kind=relief_city region=" + std::to_string(region);
    log_.entries.push_back(std::move(e));
    return id;
}

u32 Session::propose_emergency(civic::Work kind, i32 region) {
    const u32 id = world_.propose_emergency(kind, region);
    if (!id) return 0;
    Entry e;
    e.time = world_.time();
    e.verb = Verb::Propose;
    e.a = id;
    e.text = "kind=" + std::string(civic::work_info(kind).id) +
             (kind == civic::Work::ReliefCity ? " region=" + std::to_string(region) : std::string()) + " emergency";
    log_.entries.push_back(std::move(e));
    return id;
}

bool Session::withdraw(u32 id) {
    if (!world_.withdraw(id)) return false;
    Entry e;
    e.time = world_.time();
    e.verb = Verb::Withdraw;
    e.a = id;
    log_.entries.push_back(e);
    return true;
}

GameSeconds Session::until_next_stage() const {
    const GameSeconds t = world_.next_stage_time();
    return t > world_.time() ? t - world_.time() : 0;
}

void Session::start_jump(GameSeconds amount) {
    if (jump_) return;
    jump_.emplace(amount);
    jump_started_ = world_.time();
}

bool Session::continue_jump(usize max_steps, sim::JumpStopsOn stops, sim::Event* stop_event) {
    if (!jump_) return true;
    const auto outcome = jump_->run(world_, max_steps, stops, events_, stop_event, jobs_);
    if (outcome == sim::Jump::Outcome::Running) return false;
    end_jump();
    return true;
}

void Session::cancel_jump() {
    if (jump_) end_jump();
}

void Session::end_jump() {
    Entry e;
    e.time = jump_started_;
    e.verb = Verb::Jump;
    e.a = jump_->requested();
    e.b = jump_->done();
    log_.entries.push_back(e);
    jump_.reset();
}

DecisionLog Session::save() const {
    DecisionLog l = log_;
    Entry e;
    e.time = world_.time();
    e.verb = Verb::End;
    l.entries.push_back(e);
    return l;
}

std::vector<sim::Event> Session::take_events() {
    std::vector<sim::Event> out;
    out.swap(events_);
    return out;
}

std::optional<Session> Session::replay(const DecisionLog& log, std::string* error, JobSystem* jobs) {
    Session s(log.seed, log.regions, jobs);
    s.log_.anchor = log.anchor;
    auto fail = [&](const std::string& why) -> std::optional<Session> {
        if (error) *error = why;
        return std::nullopt;
    };
    for (const Entry& e : log.entries) {
        // close ticks up to the entry's time
        while (s.world_.time() + sim::kCloseTick <= e.time) s.world_.step(sim::kCloseTick, s.events_, jobs);
        if (s.world_.time() != e.time)
            return fail("the log's entry at " + std::to_string(e.time) + " falls between ticks");
        switch (e.verb) {
        case Verb::Note: s.note(e.text); break;
        case Verb::Transfer:
            if (!s.transfer(static_cast<i32>(e.a), static_cast<i32>(e.b), e.c))
                return fail("a transfer at " + std::to_string(e.time) + " is not possible in this world");
            break;
        case Verb::Propose: {
            if (e.text.rfind("kind=ring_line ", 0) == 0) {
                civic::LineFacts f;
                if (!civic::line_from_text(std::string_view(e.text).substr(15), f))
                    return fail("a proposal at " + std::to_string(e.time) + " cannot be read");
                if (s.propose_line(f) != static_cast<u32>(e.a))
                    return fail("a proposal at " + std::to_string(e.time) + " is not possible in this world");
                break;
            }
            if (e.text.size() > 10 && e.text.compare(e.text.size() - 10, 10, " emergency") == 0) {
                const std::string_view body = std::string_view(e.text).substr(0, e.text.size() - 10);
                civic::Work kind = civic::Work::Count;
                i32 region = -1;
                if (body.rfind("kind=relief_city region=", 0) == 0) {
                    const auto r = parse_i64(body.substr(24));
                    if (!r || *r < 0 || *r > 1'000'000) return fail("a proposal at " + std::to_string(e.time) + " cannot be read");
                    kind = civic::Work::ReliefCity;
                    region = static_cast<i32>(*r);
                } else if (body.rfind("kind=", 0) == 0) {
                    kind = civic::work_by_id(body.substr(5));
                }
                if (kind == civic::Work::Count || kind == civic::Work::Pit || s.propose_emergency(kind, region) != static_cast<u32>(e.a))
                    return fail("an emergency work at " + std::to_string(e.time) + " is not possible in this world");
                break;
            }
            if (e.text.rfind("kind=relief_city region=", 0) == 0) {
                const auto r = parse_i64(std::string_view(e.text).substr(24));
                if (!r || *r < 0 || *r > 1'000'000 || s.propose_relief(static_cast<i32>(*r)) != static_cast<u32>(e.a))
                    return fail("a proposal at " + std::to_string(e.time) + " is not possible in this world");
                break;
            }
            if (e.text.rfind("kind=", 0) == 0) {
                const civic::Work kind = civic::work_by_id(std::string_view(e.text).substr(5));
                if (kind == civic::Work::Count || kind == civic::Work::Pit)
                    return fail("a proposal at " + std::to_string(e.time) + " cannot be read");
                if (s.propose_work(kind) != static_cast<u32>(e.a))
                    return fail("a proposal at " + std::to_string(e.time) + " is not possible in this world");
                break;
            }
            civic::PitDraft d;
            civic::PitFacts f;
            if (!civic::pit_from_text(e.text, d, f))
                return fail("a proposal at " + std::to_string(e.time) + " cannot be read");
            if (s.propose(d, f) != static_cast<u32>(e.a))
                return fail("a proposal at " + std::to_string(e.time) + " is not possible in this world");
            break;
        }
        case Verb::Site: {
            const u8 site = civic::site_by_id(s.world().site_table(), e.text);
            if (site >= s.world().site_table().sites.size() || !s.choose_site(site))
                return fail("the site chosen at " + std::to_string(e.time) + " is not possible in this world");
            break;
        }
        case Verb::Planet: {
            gen::PlanetParams params;
            std::string name;
            Seed surface;
            if (!gen::planet_from_text(e.text, params, name, surface) || !s.world_.set_planet(params, name))
                return fail("the planet set at " + std::to_string(e.time) + " cannot be read");
            s.log_.entries.push_back(e);
            break;
        }
        case Verb::Place: {
            civic::SiteInfo site;
            u8 station = 0;
            if (!civic::place_from_text(e.text, site, station) || !s.world_.add_place(site, station))
                return fail("a site of the planet, at " + std::to_string(e.time) + ", cannot be read");
            s.log_.entries.push_back(e);
            break;
        }
        case Verb::Horizon:
            if (!s.set_horizon_years(e.a))
                return fail("the horizon set at " + std::to_string(e.time) + " is not possible in this world");
            break;
        case Verb::Dismissal:
            if (!s.set_dismissal_ends(e.a != 0))
                return fail("the choice of what dismissal means, at " + std::to_string(e.time) + ", is not possible in this world");
            break;
        case Verb::Orders:
            if (!s.set_orders(e.text == "even" ? sim::Orders::Even : sim::Orders::Shortest))
                return fail("the standing orders set at " + std::to_string(e.time) + " are not possible in this world");
            break;
        case Verb::Aim: {
            olap::Aim aim = olap::Aim::Widen;
            if (!olap::aim_from_id(e.text, aim) || !s.set_aim(aim))
                return fail("the programme's aim, at " + std::to_string(e.time) + ", is not possible in this world");
            break;
        }
        case Verb::Research: {
            const u8 topic = civic::topic_by_id(e.text);
            if (topic == civic::kNone || !s.research(topic))
                return fail("the research chosen at " + std::to_string(e.time) + " is not possible in this world");
            break;
        }
        case Verb::Withdraw:
            if (!s.withdraw(static_cast<u32>(e.a)))
                return fail("a withdrawal at " + std::to_string(e.time) + " is not possible in this world");
            break;
        case Verb::Jump: {
            sim::Jump j(e.a);
            if (!j.run_to(s.world_, e.b, s.events_, jobs))
                return fail("a jump at " + std::to_string(e.time) + " does not match its steps");
            s.log_.entries.push_back(e);
            break;
        }
        case Verb::End: break;
        }
    }
    s.events_.clear();
    return s;
}

} // namespace ucbid::record
