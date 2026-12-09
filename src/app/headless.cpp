// ucbid-headless: the simulation with the graphics switched off (DESIGN.md §16.2).
//
// For the tests, for checking replays, and for the development runs that rate the difficulty (§6.1).
// The player never sees it.
//
//   ucbid-headless scenario [--threads N]   run the standard scenario; print its state hash
//   ucbid-headless replay <log> [--threads N] replay a saved decision log; print the world it gives
#include "core/text.hpp"
#include "record/scenario.hpp"

#include <cstdio>
#include <cstring>
#include <string>

using namespace ucbid;

namespace {

void print_world(const sim::World& w) {
    std::printf("time        %s (%s seconds)\n", format_game_time(w.time()).c_str(),
                group_thousands(w.time()).c_str());
    std::printf("steps       %s\n", group_thousands(static_cast<i64>(w.steps())).c_str());
    std::printf("people      %s\n", group_thousands(w.total_population()).c_str());
    std::printf("state hash  %s\n", hex_u64(w.state_hash()).c_str());
}

int usage() {
    std::fprintf(stderr, "usage:\n"
                         "  ucbid-headless scenario [--threads N]\n"
                         "  ucbid-headless replay <log> [--threads N]\n");
    return 2;
}

} // namespace

int main(int argc, char** argv) {
    if (argc < 2) return usage();
    unsigned threads = 1;
    std::string command = argv[1], path;
    for (int i = 2; i < argc; ++i) {
        if (std::strcmp(argv[i], "--threads") == 0 && i + 1 < argc) {
            const auto v = parse_i64(argv[++i]);
            if (!v || *v < 0 || *v > 256) return usage();
            threads = static_cast<unsigned>(*v);
        } else if (path.empty()) {
            path = argv[i];
        } else {
            return usage();
        }
    }
    JobSystem jobs(threads);

    if (command == "scenario") {
        const record::Session s = record::standard_scenario(&jobs);
        print_world(s.world());
        return 0;
    }
    if (command == "replay" && !path.empty()) {
        std::string text, error;
        if (!read_text_file(path, text)) {
            std::fprintf(stderr, "cannot read %s\n", path.c_str());
            return 1;
        }
        record::DecisionLog log;
        if (!record::DecisionLog::parse(text, log, &error)) {
            std::fprintf(stderr, "%s: %s\n", path.c_str(), error.c_str());
            return 1;
        }
        const auto s = record::Session::replay(log, &error, &jobs);
        if (!s) {
            std::fprintf(stderr, "%s does not replay: %s\n", path.c_str(), error.c_str());
            return 1;
        }
        print_world(s->world());
        return 0;
    }
    return usage();
}
