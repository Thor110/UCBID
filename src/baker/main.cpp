// ucbid-baker: the offline tool that turns public datasets into the Earth anchor (DESIGN.md §10.1).
//
// Its first data come in roadmap step 4. It will refuse any source whose licence is not "cleared" in
// docs/DATA-LICENCES.md, and record each source's SHA-256 and version in the anchor.
#include <cstdio>

int main() {
    std::puts("ucbid-baker: not yet. The baker's first data (elevation, sea-floor depth and the borders)\n"
              "arrive in roadmap step 4; see docs/DESIGN.md section 10.1 and docs/DATA-LICENCES.md.");
    return 0;
}
