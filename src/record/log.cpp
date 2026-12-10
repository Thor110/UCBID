#include "record/log.hpp"

#include "core/text.hpp"

namespace ucbid::record {

namespace {
const char* verb_name(Verb v) {
    switch (v) {
    case Verb::Note: return "note";
    case Verb::Transfer: return "transfer";
    case Verb::Jump: return "jump";
    case Verb::Propose: return "propose";
    case Verb::Withdraw: return "withdraw";
    case Verb::Site: return "site";
    case Verb::Horizon: return "horizon";
    case Verb::Dismissal: return "dismissal";
    case Verb::Research: return "research";
    case Verb::Orders: return "orders";
    case Verb::Planet: return "planet";
    case Verb::Place: return "place";
    case Verb::Aim: return "aim";
    case Verb::End: return "end";
    }
    return "?";
}

bool fail(std::string* error, usize line, const std::string& why) {
    if (error) *error = "line " + std::to_string(line) + ": " + why;
    return false;
}
} // namespace

std::string DecisionLog::to_text() const {
    std::string s;
    s += "ucbid-log " + std::to_string(kFormat) + "\n";
    s += "seed " + hex_u64(seed.value) + "\n";
    s += "anchor " + anchor + "\n";
    s += "regions " + std::to_string(regions) + "\n";
    for (const Entry& e : entries) {
        s += "@" + std::to_string(e.time) + " " + verb_name(e.verb);
        switch (e.verb) {
        case Verb::Note: s += " " + e.text; break;
        case Verb::Transfer:
            s += " " + std::to_string(e.a) + " " + std::to_string(e.b) + " " + std::to_string(e.c);
            break;
        case Verb::Jump: s += " " + std::to_string(e.a) + " " + std::to_string(e.b); break;
        case Verb::Propose: s += " " + std::to_string(e.a) + " " + e.text; break;
        case Verb::Withdraw: s += " " + std::to_string(e.a); break;
        case Verb::Site: s += " " + e.text; break;
        case Verb::Horizon: s += " " + std::to_string(e.a); break;
        case Verb::Dismissal: s += e.a ? " ends" : " succeeds"; break;
        case Verb::Research: s += " " + e.text; break;
        case Verb::Orders: s += " " + e.text; break;
        case Verb::Planet:
        case Verb::Place: s += " " + e.text; break;
        case Verb::Aim: s += " " + e.text; break;
        case Verb::End: break;
        }
        s += "\n";
    }
    return s;
}

bool DecisionLog::parse(const std::string& text, DecisionLog& out, std::string* error) {
    out = DecisionLog{};
    const auto lines = split_lines(text);
    bool have_header = false;
    GameSeconds last = 0;
    for (usize n = 0; n < lines.size(); ++n) {
        const usize ln = n + 1;
        const std::string_view line = trim(lines[n]);
        if (line.empty() || line[0] == '#') continue;
        const auto words = split_words(line);
        if (!have_header) {
            if (words.size() != 2 || words[0] != "ucbid-log") return fail(error, ln, "not a UCBID decision log");
            const auto v = parse_i64(words[1]);
            if (!v || *v != kFormat) return fail(error, ln, "log format " + std::string(words[1]) + " is not known");
            have_header = true;
            continue;
        }
        if (words[0] == "seed" && words.size() == 2) {
            const auto v = parse_hex_u64(words[1]);
            if (!v) return fail(error, ln, "bad seed");
            out.seed = Seed{*v};
        } else if (words[0] == "anchor" && words.size() == 2) {
            out.anchor = std::string(words[1]);
        } else if (words[0] == "regions" && words.size() == 2) {
            const auto v = parse_i64(words[1]);
            if (!v || *v < 1 || *v > 1000000) return fail(error, ln, "bad region count");
            out.regions = static_cast<i32>(*v);
        } else if (words[0].size() > 1 && words[0][0] == '@' && words.size() >= 2) {
            Entry e;
            const auto t = parse_i64(words[0].substr(1));
            if (!t || *t < last) return fail(error, ln, "bad or out-of-order time");
            e.time = last = *t;
            const std::string_view verb = words[1];
            auto num = [&](usize i, i64& v) {
                if (i >= words.size()) return false;
                const auto p = parse_i64(words[i]);
                if (!p) return false;
                v = *p;
                return true;
            };
            if (verb == "note") {
                e.verb = Verb::Note;
                const usize at = line.find("note");
                e.text = std::string(trim(line.substr(at + 4)));
            } else if (verb == "transfer") {
                e.verb = Verb::Transfer;
                if (words.size() != 5 || !num(2, e.a) || !num(3, e.b) || !num(4, e.c))
                    return fail(error, ln, "transfer needs: from to people");
            } else if (verb == "jump") {
                e.verb = Verb::Jump;
                if (words.size() != 4 || !num(2, e.a) || !num(3, e.b) || e.b < 0 || e.b > e.a)
                    return fail(error, ln, "jump needs: requested ran");
            } else if (verb == "propose") {
                e.verb = Verb::Propose;
                if (words.size() < 4 || !num(2, e.a) || e.a < 1) return fail(error, ln, "propose needs: id and the draft");
                const usize at = line.find(words[3]);
                e.text = std::string(trim(line.substr(at)));
            } else if (verb == "withdraw") {
                e.verb = Verb::Withdraw;
                if (words.size() != 3 || !num(2, e.a) || e.a < 1) return fail(error, ln, "withdraw needs: id");
            } else if (verb == "site") {
                e.verb = Verb::Site;
                if (words.size() != 3) return fail(error, ln, "site needs: the site's id");
                e.text = std::string(words[2]);
            } else if (verb == "horizon") {
                e.verb = Verb::Horizon;
                if (words.size() != 3 || !num(2, e.a) || e.a < 1) return fail(error, ln, "horizon needs: its years");
            } else if (verb == "dismissal") {
                e.verb = Verb::Dismissal;
                if (words.size() != 3 || (words[2] != "ends" && words[2] != "succeeds"))
                    return fail(error, ln, "dismissal needs: ends or succeeds");
                e.a = words[2] == "ends" ? 1 : 0;
            } else if (verb == "research") {
                e.verb = Verb::Research;
                if (words.size() != 3) return fail(error, ln, "research needs: the topic's id");
                e.text = std::string(words[2]);
            } else if (verb == "orders") {
                e.verb = Verb::Orders;
                if (words.size() != 3 || (words[2] != "shortest" && words[2] != "even"))
                    return fail(error, ln, "orders needs: shortest or even");
                e.text = std::string(words[2]);
            } else if (verb == "planet" || verb == "place") {
                e.verb = verb == "planet" ? Verb::Planet : Verb::Place;
                if (words.size() < 3) return fail(error, ln, std::string(verb) + " needs its figures");
                const usize at = line.find(words[2]);
                e.text = std::string(trim(line.substr(at)));
            } else if (verb == "aim") {
                e.verb = Verb::Aim;
                if (words.size() != 3 || (words[2] != "widen" && words[2] != "depart"))
                    return fail(error, ln, "aim needs: widen or depart");
                e.text = std::string(words[2]);
            } else if (verb == "end") {
                e.verb = Verb::End;
            } else {
                return fail(error, ln, "unknown entry '" + std::string(verb) + "'");
            }
            out.entries.push_back(std::move(e));
        } else {
            return fail(error, ln, "not understood: " + std::string(line));
        }
    }
    if (!have_header) return fail(error, 1, "empty file");
    return true;
}

} // namespace ucbid::record
