// ui: architecture, the first shape grammars (DESIGN.md §13.4, §14; roadmap step 12), on K.
//
// A building of each kind grown from its brief and its seed, drawn in axonometric: the terrace block
// the pit's berms are lined with, a cavern hall, a maglev station. Another seed gives another of the
// same kind, the same each time it is asked for; the rock round it changes its rules (a hall's bays,
// its lining). The drawing is the parts as boxes, the furthest first, their tops, fronts and sides
// shaded as if lit from above and to the left.
#include "ui/panel.hpp"
#include "ui/screens.hpp"

#include "core/text.hpp"

#include <algorithm>
#include <cmath>

namespace ucbid::ui {

namespace pal = palette;

namespace {

constexpr std::array<i32, 3> kRockMpa{200, 100, 40};
constexpr const char* kRockNames[] = {"strong", "fair", "weak"};

Colour finish_colour(gen::Finish f) {
    switch (f) {
    case gen::Finish::BoardConcrete: return {168, 166, 158};
    case gen::Finish::SprayedConcrete: return {132, 128, 120};
    case gen::Finish::Rock: return {104, 92, 84};
    case gen::Finish::Glass: return {78, 150, 168};
    case gen::Finish::LitGlass: return {236, 176, 92};
    case gen::Finish::Steel: return {150, 168, 180};
    case gen::Finish::LightLine: return {226, 250, 250};
    case gen::Finish::Planting: return {82, 150, 76};
    case gen::Finish::Water: return {58, 112, 160};
    case gen::Finish::Paving: return {190, 182, 168};
    case gen::Finish::Count: break;
    }
    return pal::kDim;
}

Colour shade(Colour c, float k) {
    auto f = [k](u8 v) { return static_cast<u8>(std::clamp(static_cast<float>(v) * k, 0.0f, 255.0f)); };
    return {f(c.r), f(c.g), f(c.b), c.a};
}

// The building in axonometric within the rectangle: seen from in front, to the left and above.
void draw_axonometric(const gen::Building& b, Rect r, DrawList& out) {
    if (b.parts.empty()) return;
    // towards the eye; the screen's right and up
    const double ex = -0.55, ey = -1.0, ez = 0.75;
    double rx = -ey, ry = ex; // up × e, flattened
    const double rl = std::sqrt(rx * rx + ry * ry);
    rx /= rl, ry /= rl;
    const double el = std::sqrt(ex * ex + ey * ey + ez * ez);
    const double nx = ex / el, ny = ey / el, nz = ez / el;
    // up = e × right
    const double ux = ny * 0 - nz * ry, uy = nz * rx - nx * 0, uz = nx * ry - ny * rx;
    auto sx = [&](double x, double y) { return x * rx + y * ry; };
    auto sy = [&](double x, double y, double z) { return -(x * ux + y * uy + z * uz); };
    // fit the bounds' corners
    const gen::Box3& bb = b.bounds;
    double x0 = 1e30, x1 = -1e30, y0 = 1e30, y1 = -1e30;
    for (int c = 0; c < 8; ++c) {
        const double x = bb.x + (c & 1 ? bb.w : 0), y = bb.y + (c & 2 ? bb.d : 0), z = bb.z + (c & 4 ? bb.h : 0);
        x0 = std::min(x0, sx(x, y)), x1 = std::max(x1, sx(x, y));
        y0 = std::min(y0, sy(x, y, z)), y1 = std::max(y1, sy(x, y, z));
    }
    const double margin = 10;
    const double k = std::min((r.w - 2 * margin) / std::max(x1 - x0, 1.0), (r.h - 2 * margin) / std::max(y1 - y0, 1.0));
    const double ox = r.x + r.w / 2 - k * (x0 + x1) / 2, oy = r.y + r.h / 2 - k * (y0 + y1) / 2;
    auto px = [&](double x, double y, double z) {
        return std::pair<float, float>{static_cast<float>(ox + k * sx(x, y)), static_cast<float>(oy + k * sy(x, y, z))};
    };
    // the furthest first. Two boxes that cover each other on the screen are apart along some axis, as
    // parts never overlap: the one below, behind or to the right goes first. What that leaves open (and
    // a cycle, should there be one) goes by the distance of the boxes' middles along the eye's direction.
    const usize n = b.parts.size();
    struct Extent {
        double x0, x1, y0, y1;
    };
    std::vector<Extent> ext(n);
    for (usize i = 0; i < n; ++i) {
        const gen::Box3& q = b.parts[i].box;
        Extent e{1e30, -1e30, 1e30, -1e30};
        for (int c = 0; c < 8; ++c) {
            const double x = q.x + (c & 1 ? q.w : 0), y = q.y + (c & 2 ? q.d : 0), z = q.z + (c & 4 ? q.h : 0);
            e.x0 = std::min(e.x0, sx(x, y)), e.x1 = std::max(e.x1, sx(x, y));
            e.y0 = std::min(e.y0, sy(x, y, z)), e.y1 = std::max(e.y1, sy(x, y, z));
        }
        ext[i] = e;
    }
    auto depth = [&](const gen::Box3& q) {
        return (q.x + q.w / 2.0) * nx + (q.y + q.d / 2.0) * ny + (q.z + q.h / 2.0) * nz;
    };
    // first[i][...]: the boxes that must be drawn before i
    std::vector<std::vector<u32>> after(n);
    std::vector<u32> waiting(n, 0);
    for (usize i = 0; i < n; ++i)
        for (usize j = i + 1; j < n; ++j) {
            const Extent &a = ext[i], &c = ext[j];
            if (a.x1 <= c.x0 || c.x1 <= a.x0 || a.y1 <= c.y0 || c.y1 <= a.y0) continue;
            const gen::Box3 &p = b.parts[i].box, &q = b.parts[j].box;
            int first = -1; // 0: i before j, 1: j before i
            if (p.z + p.h <= q.z) first = 0;
            else if (q.z + q.h <= p.z) first = 1;
            else if (p.y >= q.y + q.d) first = 0;
            else if (q.y >= p.y + p.d) first = 1;
            else if (p.x >= q.x + q.w) first = 0;
            else if (q.x >= p.x + p.w) first = 1;
            if (first < 0) continue;
            const usize from = first == 0 ? i : j, to = first == 0 ? j : i;
            after[from].push_back(static_cast<u32>(to));
            ++waiting[to];
        }
    std::vector<const gen::Part*> order;
    order.reserve(n);
    std::vector<bool> done(n, false);
    std::vector<usize> by_depth(n);
    for (usize i = 0; i < n; ++i) by_depth[i] = i;
    std::stable_sort(by_depth.begin(), by_depth.end(),
                     [&](usize a, usize c) { return depth(b.parts[a].box) < depth(b.parts[c].box); });
    while (order.size() < n) {
        // the furthest box with nothing left to wait for; failing that (a cycle), the furthest of all
        usize pick = n;
        for (usize i : by_depth)
            if (!done[i] && waiting[i] == 0) {
                pick = i;
                break;
            }
        if (pick == n)
            for (usize i : by_depth)
                if (!done[i]) {
                    pick = i;
                    break;
                }
        done[pick] = true;
        order.push_back(&b.parts[pick]);
        for (u32 t : after[pick])
            if (waiting[t] > 0) --waiting[t];
    }
    std::vector<Vtx> tris;
    tris.reserve(order.size() * 18);
    auto quad = [&](std::pair<float, float> a, std::pair<float, float> c, std::pair<float, float> d,
                    std::pair<float, float> e, Colour col) {
        tris.insert(tris.end(), {{a.first, a.second, col}, {c.first, c.second, col}, {d.first, d.second, col},
                                 {a.first, a.second, col}, {d.first, d.second, col}, {e.first, e.second, col}});
    };
    for (const gen::Part* p : order) {
        const gen::Box3& q = p->box;
        const double X0 = q.x, X1 = q.x + q.w, Y0 = q.y, Y1 = q.y + q.d, Z0 = q.z, Z1 = q.z + q.h;
        Colour c = finish_colour(p->finish);
        if (p->finish == gen::Finish::Glass) c.a = 120; // cold glass: what is behind it shows
        const bool glows = p->finish == gen::Finish::LightLine || p->finish == gen::Finish::LitGlass;
        // the faces turned to the eye: the top, the front (y least), the left side (x least)
        quad(px(X0, Y0, Z1), px(X1, Y0, Z1), px(X1, Y1, Z1), px(X0, Y1, Z1), c);
        quad(px(X0, Y0, Z0), px(X1, Y0, Z0), px(X1, Y0, Z1), px(X0, Y0, Z1), glows ? c : shade(c, 0.78f));
        quad(px(X0, Y0, Z0), px(X0, Y1, Z0), px(X0, Y1, Z1), px(X0, Y0, Z1), glows ? shade(c, 0.9f) : shade(c, 0.6f));
    }
    out.triangles(std::move(tris));
}

std::string m3_text(i64 cm3) { return group_thousands((cm3 + 500'000) / 1'000'000) + " m³"; }
std::string m_text(i32 cm) {
    return std::to_string(cm / 100) + (cm % 100 ? "." + std::to_string(cm % 100 / 10) : "") + " m";
}

} // namespace

const gen::Building& Interface::building_shown() {
    const u64 key = static_cast<u64>(arch_kind_) | static_cast<u64>(arch_rock_) << 4 | static_cast<u64>(arch_lod_) << 8 |
                    arch_number_ << 12;
    if (!arch_building_ || arch_building_->first != key) {
        gen::Brief brief = gen::default_brief(arch_kind_);
        brief.rock_mpa = kRockMpa[static_cast<usize>(std::clamp(arch_rock_, 0, 2))];
        const Seed base = session_ ? session_->world().seed() : Seed{1};
        const Seed seed = base.child("architecture").child(static_cast<u64>(arch_kind_)).child(arch_number_);
        arch_building_.emplace(key, gen::design_building(brief, seed, arch_lod_));
    }
    return arch_building_->second;
}

float Interface::draw_architecture(const UiInput& in, float x, float w, float h, DrawList& out) {
    if (!arch_open_) return 0;
    const float s = text_scale();
    const float g = DrawList::kGlyph * s;
    const gen::Building& b = building_shown();
    const gen::Brief brief = gen::default_brief(arch_kind_);

    Panel p;
    p.wrap_at(60);
    p.title("Architecture: the shape grammars", "K closes");
    p.para("Each building is grown by rules from its brief (its purpose, its footprint, its height, the rock "
           "round it) and its seed: those and the rules are its whole description.",
           pal::kDim);
    std::vector<std::string> kinds;
    for (usize k = 0; k < gen::kBuildingKinds; ++k) kinds.push_back(gen::building_kind_name(static_cast<gen::BuildingKind>(k)));
    p.choices("Kind", kinds, static_cast<int>(arch_kind_), [this](int k) {
        arch_kind_ = static_cast<gen::BuildingKind>(k);
        arch_number_ = 0;
    });
    p.choices("Rock", {kRockNames[0], kRockNames[1], kRockNames[2]}, arch_rock_, [this](int k) { arch_rock_ = k; });
    p.choices("Drawn", {"in detail", "as massing"}, arch_lod_ == 1 ? 0 : 1, [this](int k) { arch_lod_ = k == 0 ? 1 : 0; });
    p.buttons({{"Another", true, [this] { ++arch_number_; }},
               {"The one before", arch_number_ > 0, [this] { --arch_number_; }}});
    p.canvas(56, 24, [&b](Rect r, DrawList& o) { draw_axonometric(b, r, o); });

    p.heading(std::string(gen::building_kind_name(arch_kind_)) + " " + std::to_string(arch_number_ + 1),
              m_text(brief.frontage_cm) + " by " + m_text(brief.depth_cm) + ", " + m_text(brief.height_cm) + " high");
    switch (arch_kind_) {
    case gen::BuildingKind::Terrace:
        p.text(group_thousands(b.count("homes")) + " homes for about " + group_thousands(b.count("people")) + " people, in " +
               std::to_string(b.count("storeys")) + " storeys stepped back from the face");
        p.text(group_thousands(b.count("workshops")) + " workshops in the plinth; " + std::to_string(b.count("lift cores")) +
               " lift cores against the rock");
        break;
    case gen::BuildingKind::Hall:
        p.text(std::to_string(b.count("bays")) + " bays of " + m_text(gen::hall_bay_cm(kRockMpa[static_cast<usize>(arch_rock_)])) +
               ", as far as the rock lets the vault span; " + std::to_string(b.count("columns")) + " columns");
        if (arch_lod_ == 1)
            p.text(group_thousands(b.count("floor m²")) + " m² of floor, " + group_thousands(b.count("park m²")) +
                   " m² of it park; " + std::to_string(b.count("daylight wells")) + " daylight well");
        break;
    default:
        p.text(std::to_string(b.count("guideways")) + " guideways between two platforms of " +
               std::to_string(b.count("platform m") / std::max<i64>(1, b.count("guideways"))) + " m");
        if (arch_lod_ == 1) p.text(std::to_string(b.count("screen doors")) + " glass screen doors, under a glass roof on steel ribs");
        break;
    }
    p.gap();
    p.heading("Its finishes", std::to_string(b.parts.size()) + " parts from " + std::to_string(b.shapes) + " shapes");
    for (usize f = 0; f < gen::kFinishes; ++f) {
        const i64 v = b.volume_cm3(static_cast<gen::Finish>(f));
        if (v > 0) p.text(std::string(gen::finish_name(static_cast<gen::Finish>(f))) + ": " + m3_text(v), finish_colour(static_cast<gen::Finish>(f)), 1);
    }

    p.place(&panel_states_["architecture"], panel_room(w, h));
    const Rect r = p.draw(in, out, x, g * 4.4f, g * 30, w * 0.45f, s, pal::kAmber);
    panels_.push_back(r);
    return r.x + r.w;
}

} // namespace ucbid::ui
