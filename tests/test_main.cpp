// ucbid_tests [area]: runs every test, or those of one area.
#include "test.hpp"

#include <cstring>

namespace ucbid::test {

std::vector<Case>& registry() {
    static std::vector<Case> r;
    return r;
}

namespace {
int failures = 0;
}

void fail(const char* file, int line, const std::string& what) {
    ++failures;
    std::printf("    FAILED %s:%d: %s\n", file, line, what.c_str());
}

} // namespace ucbid::test

int main(int argc, char** argv) {
    using namespace ucbid::test;
    const char* area = argc > 1 ? argv[1] : nullptr;
    int run = 0, failed_cases = 0;
    for (const Case& c : registry()) {
        if (area && std::strcmp(area, c.area) != 0) continue;
        const int before = failures;
        std::printf("%-12s %s\n", c.area, c.name);
        c.fn();
        ++run;
        if (failures != before) ++failed_cases;
    }
    std::printf("\n%d tests, %d failed\n", run, failed_cases);
    if (run == 0) {
        std::printf("no tests in area '%s'\n", area ? area : "");
        return 1;
    }
    return failed_cases ? 1 : 0;
}
