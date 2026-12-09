#include "gen/architecture.hpp"

#include <algorithm>

namespace ucbid::gen {

namespace {

i64 isqrt(i64 v) {
    if (v <= 0) return 0;
    i64 r = 0, bit = i64{1} << 62;
    while (bit > v) bit >>= 2;
    while (bit) {
        if (v >= r + bit) v -= r + bit, r = (r >> 1) + bit;
        else r >>= 1;
        bit >>= 2;
    }
    return r;
}

using D = Derivation;

// ---- the terrace block --------------------------------------------------------------------------

Grammar terrace(const Brief& b) {
    Grammar g{"terrace block", {}};
    const i32 storeys = std::max(1, (b.height_cm - kPlinthCm - kRoofCm) / kStoreyCm);
    const i32 back = 500; // the service strip against the rock: cores and stairs
    const i32 front_d = b.depth_cm - back;

    const auto setback = [=](i32 i) { return std::clamp((i + 1) * kTerraceStepCm, 0, std::max(0, front_d - 400)); };

    g.rules["block"] = [=](D& d, const Box3& box) {
        const auto zs = D::split(box, Axis::Z, {fixed(kPlinthCm), fixed(storeys * kStoreyCm)});
        const auto ys = D::split(box, Axis::Y, {share(), fixed(back)});
        d.shape(D::split(zs[0], Axis::Y, {share(), fixed(back)})[0], "plinth");
        // the homes: each storey stepped back from the one below
        const Box3 upper = D::split(zs[1], Axis::Y, {share(), fixed(back)})[0];
        for (i32 i = 0; i < storeys; ++i) {
            Box3 s = upper;
            s.z = upper.z + i * kStoreyCm;
            s.h = kStoreyCm;
            const i32 sb = setback(i);
            s.y += sb, s.d -= sb;
            d.shape(s, "storey");
            // the garden in front of it, on the roof of the one below (the plinth's: a promenade)
            Box3 t = upper;
            t.z = s.z;
            t.h = 60;
            t.y = upper.y + (i == 0 ? 0 : setback(i - 1));
            t.d = s.y - t.y;
            d.shape(t, i == 0 ? "promenade" : "terrace");
        }
        Box3 roof = upper;
        roof.z = upper.z + storeys * kStoreyCm;
        roof.h = kRoofCm;
        roof.y += setback(storeys - 1), roof.d -= setback(storeys - 1);
        d.shape(roof, "roof");
        Box3 rear = ys[1];
        rear.h = kPlinthCm + storeys * kStoreyCm;
        d.shape(rear, "rear");
        d.count("storeys", storeys);
    };

    g.rules["plinth"] = [=](D& d, const Box3& box) {
        if (d.lod() == 0) {
            d.part(box, Finish::BoardConcrete);
            d.count("workshops", static_cast<i64>(D::repeat(box, Axis::X, 900).size()));
            return;
        }
        for (const Box3& w : D::repeat(box, Axis::X, 900)) d.shape(w, "workshop");
    };
    g.rules["workshop"] = [](D& d, const Box3& box) {
        d.count("workshops");
        const auto z = D::split(box, Axis::Z, {fixed(40), share()});
        d.part(z[0], Finish::BoardConcrete);
        const auto x = D::split(z[1], Axis::X, {fixed(60), share()});
        d.part(x[0], Finish::BoardConcrete); // the pier, board-marked, full depth
        const auto y = D::split(x[1], Axis::Y, {fixed(20), share()});
        // a workshop's front: a deep frame, the glass lit when someone is at work
        d.part(y[0], d.rng().below(10) < 8 ? Finish::LitGlass : Finish::Glass);
    };

    g.rules["storey"] = [=](D& d, const Box3& box) {
        if (d.lod() == 0) {
            d.part(box, Finish::BoardConcrete);
            d.count("homes", static_cast<i64>(D::repeat(box, Axis::X, kHomeBayCm).size()));
            return;
        }
        for (const Box3& h : D::repeat(box, Axis::X, kHomeBayCm)) d.shape(h, "home");
    };
    g.rules["home"] = [](D& d, const Box3& box) {
        d.count("homes");
        const auto z = D::split(box, Axis::Z, {fixed(30), share()});
        d.part(z[0], Finish::BoardConcrete); // the slab
        const auto x = D::split(z[1], Axis::X, {fixed(40), share()});
        d.part(x[0], Finish::BoardConcrete); // the fin between homes
        const auto y = D::split(x[1], Axis::Y, {fixed(15), share()});
        d.part(y[0], d.rng().below(10) < 7 ? Finish::LitGlass : Finish::Glass);
        // a home in five has a winter garden behind its glass
        if (d.rng().below(5) == 0) d.part(D::inset(y[1], 20, 20, 10, y[1].d - 150, 0, z[1].h - 80), Finish::Planting);
    };

    const auto garden = [](D& d, const Box3& box, bool lights) {
        if (d.lod() == 0) return;
        const auto y = D::split(box, Axis::Y, {fixed(30), share()});
        // the parapet, a light line along its top
        const auto p = D::split(y[0], Axis::Z, {share(), fixed(10)});
        d.part(p[0], Finish::BoardConcrete);
        if (lights) d.part(p[1], Finish::LightLine);
        else d.part(p[1], Finish::BoardConcrete);
        for (const Box3& bed : D::repeat(y[1], Axis::X, kHomeBayCm)) {
            const auto bz = D::split(bed, Axis::Z, {fixed(20), share()});
            d.part(bz[0], Finish::Paving);
            d.part(D::inset(bz[1], 60, 60, 20, std::max(0, bz[1].d - 100), 0, 0), Finish::Planting);
        }
    };
    g.rules["promenade"] = [](D& d, const Box3& box) {
        if (d.lod() == 0) return;
        const auto y = D::split(box, Axis::Y, {fixed(30), share()});
        const auto p = D::split(y[0], Axis::Z, {share(), fixed(10)});
        d.part(p[0], Finish::BoardConcrete);
        d.part(p[1], Finish::LightLine);
        d.part(D::split(y[1], Axis::Z, {fixed(20), share()})[0], Finish::Paving);
    };
    g.rules["terrace"] = [garden](D& d, const Box3& box) { garden(d, box, true); };
    g.rules["roof"] = [=](D& d, const Box3& box) {
        if (d.lod() == 0) return;
        const auto z = D::split(box, Axis::Z, {fixed(30), share()});
        d.part(z[0], Finish::BoardConcrete);
        const auto y = D::split(z[1], Axis::Y, {fixed(30), share(), fixed(30)});
        d.part(D::split(y[0], Axis::Z, {share(), fixed(10)})[0], Finish::BoardConcrete);
        d.part(D::split(y[0], Axis::Z, {share(), fixed(10)})[1], Finish::LightLine);
        d.part(y[2], Finish::BoardConcrete);
        // the roof garden: beds, or a pool, by the seed
        for (const Box3& bed : D::repeat(y[1], Axis::X, 1300)) {
            const auto bz = D::split(bed, Axis::Z, {fixed(20), share()});
            d.part(bz[0], Finish::Paving);
            d.part(D::inset(bz[1], 80, 80, 40, 40, 0, 0), d.rng().below(4) == 0 ? Finish::Water : Finish::Planting);
        }
    };
    g.rules["rear"] = [=](D& d, const Box3& box) {
        if (d.lod() == 0) {
            d.part(box, Finish::SprayedConcrete);
            d.count("lift cores", static_cast<i64>(D::repeat(box, Axis::X, kWingCm).size()));
            return;
        }
        for (const Box3& w : D::repeat(box, Axis::X, kWingCm)) {
            const auto x = D::split(w, Axis::X, {fixed(450), share()});
            d.part(x[0], Finish::BoardConcrete); // the lift core
            d.count("lift cores");
            // the stairs and services: lined against the rock, roofed over
            const auto y = D::split(x[1], Axis::Y, {share(), fixed(30)});
            d.part(y[1], Finish::SprayedConcrete);
            d.part(D::split(y[0], Axis::Z, {share(), fixed(30)})[1], Finish::BoardConcrete);
        }
    };
    return g;
}

// ---- the hall -----------------------------------------------------------------------------------

Grammar hall(const Brief& b) {
    Grammar g{"hall", {}};
    const bool sound = b.rock_mpa >= 80;
    const Finish lining = sound ? Finish::Rock : Finish::SprayedConcrete;
    const i32 bay = hall_bay_cm(b.rock_mpa);
    const i32 spring = std::max(400, b.height_cm * 2 / 5); // the vault springs from here
    const i32 wall = 60;
    const i32 floor = 50;

    // the vault's underside above x, across a span of w: an ellipse from the springing to the crown
    const auto vault_z = [=](i32 x, i32 w, i32 top) {
        const i64 half = w / 2, dx = x - half;
        const i64 rise = top - spring;
        return spring + static_cast<i32>(rise * isqrt(half * half - std::min(dx * dx, half * half)) / std::max<i64>(half, 1));
    };
    // the k-th of `n` steps of a vault over a span of w, `thick` deep under the top: where it stands
    const auto step_z = [=](i32 k, i32 n, i32 w, i32 top) {
        return std::min(vault_z(w * k / n, w, top), vault_z(w * (k + 1) / n, w, top));
    };
    // `n` steps of a vault over the box: boxes `thick` deep standing on the curve
    const auto arch = [=](D& d, const Box3& box, i32 n, i32 thick, Finish f) {
        for (i32 k = 0; k < n; ++k) {
            const i32 x0 = box.w * k / n, x1 = box.w * (k + 1) / n;
            d.part({box.x + x0, box.y, step_z(k, n, box.w, box.z + box.h - thick), x1 - x0, box.d, thick}, f);
        }
    };
    // the underside of a vault's steps over x0..x1 of its span: the lowest of them
    const auto under = [=](i32 x0, i32 x1, i32 n, i32 w, i32 top) {
        i32 z = top;
        for (i32 k = 0; k < n; ++k)
            if (w * (k + 1) / n > x0 && w * k / n < x1) z = std::min(z, step_z(k, n, w, top));
        return z;
    };

    g.rules["hall"] = [=](D& d, const Box3& box) {
        const auto x = D::split(box, Axis::X, {fixed(wall), share(), fixed(wall)});
        Box3 lw = x[0], rw = x[2];
        lw.h = rw.h = spring;
        d.part(lw, lining);
        d.part(rw, lining);
        const Box3 inner = x[1];
        if (d.lod() == 0) {
            d.part(D::split(inner, Axis::Z, {fixed(floor), share()})[0], Finish::Paving);
            arch(d, box, 8, 60, lining);
            d.count("bays", static_cast<i64>(D::repeat(box, Axis::Y, bay).size()));
            return;
        }
        d.shape(D::split(inner, Axis::Z, {fixed(floor), share()})[0], "floor");
        const auto bays = D::repeat(box, Axis::Y, bay);
        for (usize i = 0; i < bays.size(); ++i) {
            d.shape(bays[i], i == bays.size() / 2 && bays.size() >= 3 ? "well bay" : "bay");
        }
        // the light line along the crown, the length of the hall
        // (hung just under the ribs' lowest step at the crown)
        const i32 top = box.z + box.h - 90;
        Box3 crown{box.x + box.w / 2 - 15, box.y, under(box.w / 2 - 15, box.w / 2 + 15, 16, box.w, top) - 12, 30, box.d, 12};
        d.part(crown, Finish::LightLine);
    };
    g.rules["floor"] = [=](D& d, const Box3& box) {
        const auto x = D::split(box, Axis::X, {share(1), share(2), share(1)});
        d.part(x[0], Finish::Paving);
        d.part(x[2], Finish::Paving);
        // the park down the middle, bay by bay: lawns and beds, or a pool, by the seed
        for (const Box3& p : D::repeat(x[1], Axis::Y, bay)) {
            const auto y = D::split(p, Axis::Y, {fixed(150), share(), fixed(150)});
            d.part(y[0], Finish::Paving);
            d.part(y[2], Finish::Paving);
            d.part(y[1], d.rng().below(3) == 0 ? Finish::Water : Finish::Planting);
            d.count("park m²", i64{y[1].w} * y[1].d / 10'000);
        }
        d.count("floor m²", i64{box.w} * box.d / 10'000);
    };
    const auto bay_rule = [=](D& d, const Box3& box, bool well) {
        d.count("bays");
        // the rib at the bay's start: board-marked, its columns under it a third of the way in
        const i32 col = 140;
        const auto y = D::split(box, Axis::Y, {fixed(col), share()});
        arch(d, y[0], 16, 90, Finish::BoardConcrete);
        for (const i32 at : {box.w / 3, box.w * 2 / 3}) {
            const Box3 c{box.x + at - col / 2, box.y, box.z + floor, col, col,
                         under(at - col / 2, at + col / 2, 16, box.w, box.z + box.h - 90) - box.z - floor};
            d.part(c, Finish::BoardConcrete);
            d.count("columns");
        }
        // the shell between the ribs: the rock, or the lining where it needs one; a daylight well at the
        // crown of the middle bay
        Box3 shell = y[1];
        if (!well) {
            arch(d, shell, 16, 50, lining);
            return;
        }
        const auto cut = D::split(shell, Axis::X, {share(3), share(2), share(3)});
        for (i32 k = 0; k < 16; ++k) {
            const i32 x0 = shell.w * k / 16, x1 = shell.w * (k + 1) / 16;
            const bool in_well = shell.x + x1 > cut[1].x && shell.x + x0 < cut[1].x + cut[1].w;
            const i32 z = step_z(k, 16, shell.w, shell.z + shell.h - 50);
            d.part({shell.x + x0, shell.y, z, x1 - x0, shell.d, 50}, in_well ? Finish::Glass : lining);
        }
        d.count("daylight wells");
    };
    g.rules["bay"] = [bay_rule](D& d, const Box3& box) { bay_rule(d, box, false); };
    g.rules["well bay"] = [bay_rule](D& d, const Box3& box) { bay_rule(d, box, true); };
    return g;
}

// ---- the station --------------------------------------------------------------------------------

Grammar station(const Brief& b) {
    Grammar g{"station", {}};
    (void)b;
    g.rules["station"] = [](D& d, const Box3& box) {
        const auto z = D::split(box, Axis::Z, {share(), fixed(60)});
        Box3 roof = z[1];
        const auto x = D::split(z[0], Axis::X, {fixed(60), share(), fixed(20), fixed(520), fixed(120), fixed(520),
                                                fixed(20), share(), fixed(60)});
        d.part(x[0], Finish::BoardConcrete);
        d.part(x[8], Finish::BoardConcrete);
        d.shape(x[1], "platform");
        d.shape(x[7], "platform");
        d.shape(x[2], "screen");
        d.shape(x[6], "screen");
        d.shape(x[3], "guideway");
        d.shape(x[5], "guideway");
        // the spine between the guideways, carrying the roof's ribs
        d.part(D::split(x[4], Axis::Z, {fixed(160), share()})[0], Finish::BoardConcrete);
        if (d.lod() == 0) {
            d.part(roof, Finish::Glass);
            return;
        }
        d.shape(roof, "roof");
    };
    g.rules["platform"] = [](D& d, const Box3& box) {
        const auto z = D::split(box, Axis::Z, {fixed(110), share()});
        d.part(z[0], Finish::Paving);
        d.count("platform m", box.d / 100);
        if (d.lod() == 0) return;
        for (const Box3& p : D::repeat(z[1], Axis::Y, 1500)) {
            const auto py = D::split(p, Axis::Y, {fixed(40), share()});
            // the portals: steel frames carrying the roof, every fifteen metres
            Box3 col = py[0];
            col.x = box.x + box.w / 2 - 20, col.w = 40;
            d.part(col, Finish::Steel);
        }
        // light lines along both its edges, by the screen doors and by the wall
        for (const i32 at : {box.x, box.x + box.w - 30}) {
            Box3 edge = z[1];
            edge.x = at, edge.w = 30, edge.h = 6;
            d.part(edge, Finish::LightLine);
        }
    };
    g.rules["screen"] = [](D& d, const Box3& box) {
        const auto z = D::split(box, Axis::Z, {fixed(110), fixed(260), share()});
        d.part(z[0], Finish::Steel);
        if (d.lod() == 0) {
            d.part(z[1], Finish::Glass);
            return;
        }
        for (const Box3& door : D::repeat(z[1], Axis::Y, 500)) {
            const auto y = D::split(door, Axis::Y, {fixed(20), share()});
            d.part(y[0], Finish::Steel);
            d.part(y[1], Finish::Glass);
            d.count("screen doors");
        }
    };
    g.rules["guideway"] = [](D& d, const Box3& box) {
        const auto z = D::split(box, Axis::Z, {fixed(40), fixed(80), share()});
        d.part(z[0], Finish::BoardConcrete);
        const auto x = D::split(z[1], Axis::X, {share(), fixed(160), share()});
        d.part(x[1], Finish::Steel); // the guideway's beam
        d.count("guideways");
    };
    g.rules["roof"] = [](D& d, const Box3& box) {
        // the roof's rhythm, by the seed: ribs every 4.5, 6 or 7.5 m
        const i32 rhythm = 450 + 150 * static_cast<i32>(d.rng().below(3));
        for (const Box3& r : D::repeat(box, Axis::Y, rhythm)) {
            const auto y = D::split(r, Axis::Y, {fixed(30), share()});
            d.part(y[0], Finish::Steel);
            d.part(D::split(y[1], Axis::Z, {share(), fixed(10)})[1], Finish::Glass); // the panes, on the ribs' tops
        }
    };
    return g;
}

} // namespace

const char* building_kind_name(BuildingKind k) {
    switch (k) {
    case BuildingKind::Terrace: return "terrace block";
    case BuildingKind::Hall: return "hall";
    case BuildingKind::Station: return "station";
    case BuildingKind::Count: break;
    }
    return "?";
}

Brief default_brief(BuildingKind k) {
    switch (k) {
    case BuildingKind::Hall: return {k, 3200, 9600, 2400, 150};
    case BuildingKind::Station: return {k, 3000, 18000, 900, 150};
    default: return {BuildingKind::Terrace, 6000, 2400, kPlinthCm + 5 * kStoreyCm + kRoofCm, 150};
    }
}

i32 hall_bay_cm(i32 rock_mpa) {
    if (rock_mpa >= 150) return 1200;
    if (rock_mpa >= 80) return 1000;
    return 800;
}

Grammar grammar_for(const Brief& brief) {
    switch (brief.kind) {
    case BuildingKind::Hall: return hall(brief);
    case BuildingKind::Station: return station(brief);
    default: return terrace(brief);
    }
}

Building design_building(const Brief& brief, Seed seed, int lod) {
    const Grammar g = grammar_for(brief);
    const char* axiom = brief.kind == BuildingKind::Hall ? "hall" : brief.kind == BuildingKind::Station ? "station" : "block";
    const Box3 box{0, 0, 0, brief.frontage_cm, brief.depth_cm, brief.height_cm};
    Building out = derive(g, axiom, box, seed, lod);
    if (brief.kind == BuildingKind::Terrace)
        out.counts["people"] = out.count("homes") * kPeoplePerTenHomes / 10;
    return out;
}

} // namespace ucbid::gen
