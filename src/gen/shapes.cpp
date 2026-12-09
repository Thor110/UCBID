#include "gen/shapes.hpp"

#include <algorithm>
#include <deque>

namespace ucbid::gen {

const char* finish_name(Finish f) {
    switch (f) {
    case Finish::BoardConcrete: return "board-marked concrete";
    case Finish::SprayedConcrete: return "sprayed concrete";
    case Finish::Rock: return "the rock itself";
    case Finish::Glass: return "glass";
    case Finish::LitGlass: return "lit glass";
    case Finish::Steel: return "steel";
    case Finish::LightLine: return "light lines";
    case Finish::Planting: return "planting";
    case Finish::Water: return "water";
    case Finish::Paving: return "paving";
    case Finish::Count: break;
    }
    return "?";
}

Box3 bounds(const Box3& a, const Box3& b) {
    if (a.empty()) return b;
    if (b.empty()) return a;
    const i32 x0 = std::min(a.x, b.x), y0 = std::min(a.y, b.y), z0 = std::min(a.z, b.z);
    const i32 x1 = std::max(a.x + a.w, b.x + b.w), y1 = std::max(a.y + a.d, b.y + b.d), z1 = std::max(a.z + a.h, b.z + b.h);
    return {x0, y0, z0, x1 - x0, y1 - y0, z1 - z0};
}

i64 Building::volume_cm3(Finish f) const {
    i64 v = 0;
    for (const Part& p : parts)
        if (p.finish == f) v += p.box.volume_cm3();
    return v;
}

i64 Building::count(std::string_view what) const {
    const auto it = counts.find(what);
    return it == counts.end() ? 0 : it->second;
}

void Derivation::part(const Box3& b, Finish f) {
    if (b.empty() || !building_) return;
    building_->parts.push_back({b, f});
    building_->bounds = gen::bounds(building_->bounds, b);
}

void Derivation::shape(const Box3& b, std::string_view name) {
    if (b.empty()) return;
    out_.push_back({b, std::string(name), seed_.child(++children_)});
}

void Derivation::count(std::string_view what, i64 n) {
    if (building_) building_->counts[std::string(what)] += n;
}

namespace {

i32& along(Box3& b, Axis a) { return a == Axis::X ? b.x : a == Axis::Y ? b.y : b.z; }
i32& length(Box3& b, Axis a) { return a == Axis::X ? b.w : a == Axis::Y ? b.d : b.h; }

} // namespace

std::vector<Box3> Derivation::split(const Box3& b, Axis axis, std::span<const Span> spans) {
    Box3 whole = b;
    const i32 total = length(whole, axis);
    // the fixed ones, cut from the last if they do not fit
    std::vector<i32> size(spans.size(), 0);
    i32 fixed_sum = 0, weights = 0;
    for (usize i = 0; i < spans.size(); ++i) {
        if (spans[i].fixed) size[i] = std::max(spans[i].cm, 0), fixed_sum += size[i];
        else weights += std::max(spans[i].cm, 0);
    }
    for (usize i = spans.size(); i-- > 0 && fixed_sum > total;) {
        if (!spans[i].fixed) continue;
        const i32 cut = std::min(size[i], fixed_sum - total);
        size[i] -= cut;
        fixed_sum -= cut;
    }
    // the shares
    const i32 left = total - fixed_sum;
    i32 given = 0;
    usize last_share = spans.size();
    for (usize i = 0; i < spans.size(); ++i)
        if (!spans[i].fixed && weights > 0) {
            size[i] = static_cast<i32>(i64{left} * std::max(spans[i].cm, 0) / weights);
            given += size[i];
            last_share = i;
        }
    if (last_share < spans.size()) size[last_share] += left - given;
    std::vector<Box3> out;
    i32 at = along(whole, axis);
    for (usize i = 0; i < spans.size(); ++i) {
        Box3 piece = b;
        along(piece, axis) = at;
        length(piece, axis) = size[i];
        at += size[i];
        out.push_back(piece);
    }
    return out;
}

std::vector<Box3> Derivation::repeat(const Box3& b, Axis axis, i32 size) {
    Box3 whole = b;
    const i32 total = length(whole, axis);
    const i32 n = std::max(1, size > 0 ? (total + size / 2) / size : 1);
    std::vector<Box3> out;
    i32 at = along(whole, axis);
    for (i32 i = 0; i < n; ++i) {
        const i32 next = along(whole, axis) + static_cast<i32>(i64{total} * (i + 1) / n);
        Box3 piece = b;
        along(piece, axis) = at;
        length(piece, axis) = next - at;
        at = next;
        out.push_back(piece);
    }
    return out;
}

Box3 Derivation::inset(const Box3& b, i32 x0, i32 x1, i32 y0, i32 y1, i32 z0, i32 z1) {
    return {b.x + x0, b.y + y0, b.z + z0, b.w - x0 - x1, b.d - y0 - y1, b.h - z0 - z1};
}

Building derive(const Grammar& g, std::string_view axiom, const Box3& box, Seed seed, int lod, i32 limit) {
    Building out;
    std::deque<Derivation::Pending> queue;
    queue.push_back({box, std::string(axiom), seed});
    while (!queue.empty() && out.shapes < limit) {
        Derivation::Pending s = std::move(queue.front());
        queue.pop_front();
        ++out.shapes;
        const auto rule = g.rules.find(s.name);
        if (rule == g.rules.end()) continue; // a name with no rule: nothing
        Derivation d(s.seed, lod);
        d.building_ = &out;
        rule->second(d, s.box);
        for (Derivation::Pending& p : d.out_) queue.push_back(std::move(p));
    }
    return out;
}

} // namespace ucbid::gen
