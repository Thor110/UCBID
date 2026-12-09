// Architecture (roadmap step 12): the shape grammar and the first buildings grown by it.
#include "test.hpp"

#include "gen/architecture.hpp"
#include "gen/shapes.hpp"

using namespace ucbid;
using namespace ucbid::gen;

namespace {

bool inside(const Box3& in, const Box3& b) {
    return b.x >= in.x && b.y >= in.y && b.z >= in.z && b.x + b.w <= in.x + in.w && b.y + b.d <= in.y + in.d &&
           b.z + b.h <= in.z + in.h;
}
bool overlap(const Box3& a, const Box3& b) {
    return a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.d && b.y < a.y + a.d && a.z < b.z + b.h && b.z < a.z + a.h;
}
i64 volume(const Building& b) {
    i64 v = 0;
    for (const Part& p : b.parts) v += p.box.volume_cm3();
    return v;
}

} // namespace

TEST("architecture", "a split gives the fixed lengths and shares the rest, to the centimetre") {
    const Box3 b{100, 0, 0, 1000, 50, 50};
    const auto s = Derivation::split(b, Axis::X, {fixed(100), share(1), fixed(50), share(2)});
    CHECK_EQ(s.size(), usize{4});
    CHECK_EQ(s[0].x, 100);
    CHECK_EQ(s[0].w, 100);
    CHECK_EQ(s[1].w, 283); // 850 / 3
    CHECK_EQ(s[2].w, 50);
    CHECK_EQ(s[3].w, 567); // the odd centimetre to the last share
    CHECK_EQ(s[3].x + s[3].w, 1100);
    // fixed lengths that do not fit are cut from the last
    const auto t = Derivation::split(b, Axis::Z, {fixed(40), fixed(40)});
    CHECK_EQ(t[0].h, 40);
    CHECK_EQ(t[1].h, 10);
    const auto r = Derivation::repeat(b, Axis::X, 300);
    CHECK_EQ(r.size(), usize{3});
    CHECK_EQ(r[0].w + r[1].w + r[2].w, 1000);
    CHECK(r[2].w - r[0].w <= 1);
    CHECK_EQ(Derivation::repeat(b, Axis::X, 5000).size(), usize{1});
}

TEST("architecture", "a rule that feeds itself still ends") {
    Grammar g{"loop", {}};
    g.rules["a"] = [](Derivation& d, const Box3& b) {
        d.part({b.x, 0, 0, 1, 1, 1}, Finish::Rock);
        d.shape({b.x + 1, 0, 0, 1, 1, 1}, "a");
    };
    const Building out = derive(g, "a", {0, 0, 0, 1, 1, 1}, Seed{7}, 1, 500);
    CHECK_EQ(out.shapes, 500);
    CHECK_EQ(out.parts.size(), usize{500});
}

TEST("architecture", "the same brief and seed give the same building, part for part") {
    for (usize k = 0; k < kBuildingKinds; ++k) {
        const Brief brief = default_brief(static_cast<BuildingKind>(k));
        const Building a = design_building(brief, Seed{42});
        const Building b = design_building(brief, Seed{42});
        CHECK(a.parts == b.parts);
        CHECK(a.counts == b.counts);
        CHECK(a.parts.size() > 50);
        // and other seeds differ, within the same bounds
        bool differs = false;
        for (u64 s = 43; s < 49; ++s) {
            const Building c = design_building(brief, Seed{s});
            differs = differs || !(a.parts == c.parts);
            CHECK(a.bounds == c.bounds);
        }
        CHECK(differs);
    }
}

TEST("architecture", "every part stands within its brief, and none overlaps another") {
    for (usize k = 0; k < kBuildingKinds; ++k) {
        const Brief brief = default_brief(static_cast<BuildingKind>(k));
        const Box3 whole{0, 0, 0, brief.frontage_cm, brief.depth_cm, brief.height_cm};
        for (int lod = 0; lod <= 1; ++lod) {
            const Building b = design_building(brief, Seed{9}, lod);
            int outside = 0, overlaps = 0, empty = 0;
            for (usize i = 0; i < b.parts.size(); ++i) {
                if (!inside(whole, b.parts[i].box)) ++outside;
                if (b.parts[i].box.empty()) ++empty;
                for (usize j = i + 1; j < b.parts.size(); ++j)
                    if (overlap(b.parts[i].box, b.parts[j].box)) ++overlaps;
            }
            CHECK_EQ(outside, 0);
            CHECK_EQ(overlaps, 0);
            CHECK_EQ(empty, 0);
            CHECK(inside(whole, b.bounds));
        }
    }
}

TEST("architecture", "a terrace block's homes follow its frontage and its height") {
    Brief brief = default_brief(BuildingKind::Terrace);
    const Building a = design_building(brief, Seed{1});
    // five storeys of 60 m: about nine homes to the storey
    CHECK_EQ(a.count("storeys"), i64{5});
    CHECK_EQ(a.count("homes"), i64{5 * 9});
    CHECK_EQ(a.count("lift cores"), i64{2});
    CHECK_EQ(a.count("people"), a.count("homes") * kPeoplePerTenHomes / 10);
    brief.frontage_cm *= 2;
    const Building b = design_building(brief, Seed{1});
    CHECK_EQ(b.count("homes"), 2 * a.count("homes"));
    brief.height_cm += 2 * kStoreyCm;
    const Building c = design_building(brief, Seed{1});
    CHECK_EQ(c.count("storeys"), i64{7});
    CHECK(c.count("homes") > b.count("homes"));
    // each storey stands back from the one below it: the top is shallower than the first
    i32 lowest_front = 1 << 30, highest_front = -1;
    for (const Part& p : a.parts)
        if (p.finish == Finish::LitGlass || p.finish == Finish::Glass) {
            if (p.box.z == kPlinthCm + 30) lowest_front = std::min(lowest_front, p.box.y);
            if (p.box.z == kPlinthCm + 4 * kStoreyCm + 30) highest_front = std::max(highest_front, p.box.y);
        }
    CHECK_EQ(highest_front - lowest_front, 4 * kTerraceStepCm);
    // warm glass where people live
    CHECK(a.volume_cm3(Finish::LitGlass) > a.volume_cm3(Finish::Glass));
    CHECK(a.volume_cm3(Finish::Planting) > 0);
    CHECK(a.volume_cm3(Finish::LightLine) > 0);
}

TEST("architecture", "a hall's bays are as long as its rock allows, and weak rock is lined") {
    Brief brief = default_brief(BuildingKind::Hall);
    const Building strong = design_building(brief, Seed{5});
    CHECK_EQ(strong.count("bays"), i64{8}); // 96 m in bays of 12
    CHECK_EQ(strong.count("columns"), i64{16});
    CHECK_EQ(strong.count("daylight wells"), i64{1});
    CHECK(strong.volume_cm3(Finish::Rock) > 0);
    CHECK_EQ(strong.volume_cm3(Finish::SprayedConcrete), i64{0});
    brief.rock_mpa = 40;
    const Building weak = design_building(brief, Seed{5});
    CHECK_EQ(weak.count("bays"), i64{12}); // bays of 8
    CHECK(weak.count("columns") > strong.count("columns"));
    CHECK_EQ(weak.volume_cm3(Finish::Rock), i64{0});
    CHECK(weak.volume_cm3(Finish::SprayedConcrete) > 0);
    CHECK_EQ(hall_bay_cm(200), 1200);
    CHECK_EQ(hall_bay_cm(100), 1000);
    CHECK_EQ(hall_bay_cm(10), 800);
    CHECK(strong.count("park m²") > 0);
    CHECK(strong.count("floor m²") > strong.count("park m²"));
}

TEST("architecture", "a station has two platforms behind screen doors, under glass") {
    const Building s = design_building(default_brief(BuildingKind::Station), Seed{3});
    CHECK_EQ(s.count("guideways"), i64{2});
    CHECK_EQ(s.count("platform m"), i64{2 * 180});
    CHECK_EQ(s.count("screen doors"), i64{2 * 36});
    CHECK(s.volume_cm3(Finish::Glass) > 0);
    CHECK(s.volume_cm3(Finish::Steel) > 0);
    CHECK_EQ(s.volume_cm3(Finish::LitGlass), i64{0}); // cold glass: no one lives here
}

TEST("architecture", "the massing is a few parts, and counts the same") {
    for (usize k = 0; k < kBuildingKinds; ++k) {
        const Brief brief = default_brief(static_cast<BuildingKind>(k));
        const Building full = design_building(brief, Seed{11}, 1);
        const Building mass = design_building(brief, Seed{11}, 0);
        CHECK(mass.parts.size() * 10 < full.parts.size());
        CHECK(mass.parts.size() <= 24);
        CHECK(volume(mass) > 0);
        for (const char* what : {"homes", "lift cores", "bays", "workshops"}) CHECK_EQ(mass.count(what), full.count(what));
    }
}
