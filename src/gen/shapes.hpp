// gen: shape grammars (DESIGN.md §13.4; roadmap step 12).
//
// A building grows from its footprint by rules: a rule takes a shape (a box, with a name) and puts in
// its place smaller shapes for other rules, or finished parts (a box with its finish: board-marked
// concrete, glass, rock...). The rules split a box along an axis into fixed and shared lengths, repeat
// a size along it as often as it fits, inset it, and choose between alternatives by the seed. A
// building's rules, its brief and its seed are its whole description: the same three always give the
// same building, part for part.
//
// Everything is whole centimetres, in the building's own frame: x along its front, y back from the
// front (into the rock, for most), z up. A derivation runs breadth first, each shape with its own seed
// (its parent's and its place among its siblings), so a rule's choices never depend on another's.
// `lod` 0 stops at the massing (the rules that know it make each mass one part): for far views.
#pragma once

#include "core/random.hpp"
#include "core/seed.hpp"
#include "core/types.hpp"

#include <array>
#include <functional>
#include <map>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace ucbid::gen {

enum class Finish : u8 {
    BoardConcrete,   // board-marked, cast in place: the structure
    SprayedConcrete, // the lining where the rock needs it
    Rock,            // the rock left showing where it is sound
    Glass,           // cold: the stations, the machines' halls
    LitGlass,        // warm: homes and workshops, lit from within
    Steel,
    LightLine,       // the light lines along vaults and parapets
    Planting,
    Water,
    Paving,
    Count
};
constexpr usize kFinishes = static_cast<usize>(Finish::Count);
const char* finish_name(Finish f); // "board-marked concrete"

struct Box3 {
    i32 x = 0, y = 0, z = 0; // its corner nearest the origin
    i32 w = 0, d = 0, h = 0; // along x, y and z
    bool operator==(const Box3&) const = default;
    bool empty() const { return w <= 0 || d <= 0 || h <= 0; }
    i64 volume_cm3() const { return i64{w} * d * h; }
};
// The smallest box round both (an empty one counts for nothing).
Box3 bounds(const Box3& a, const Box3& b);

struct Part {
    Box3 box;
    Finish finish = Finish::BoardConcrete;
    bool operator==(const Part&) const = default;
};

enum class Axis : u8 { X, Y, Z };

// A length in a split: a fixed one, or a share of what the fixed ones leave.
struct Span {
    i32 cm = 0;
    bool fixed = true;
};
constexpr Span fixed(i32 cm) { return {cm, true}; }
constexpr Span share(i32 weight = 1) { return {weight, false}; }

class Derivation;
using Rule = std::function<void(Derivation&, const Box3&)>;

// A building's rules, by the names of the shapes they take.
struct Grammar {
    std::string name;
    std::map<std::string, Rule, std::less<>> rules;
};

struct Building {
    std::vector<Part> parts;
    Box3 bounds;
    std::map<std::string, i64, std::less<>> counts; // what the rules counted: homes, bays, seats...
    i32 shapes = 0;                                // shapes derived, the axiom's among them
    i64 volume_cm3(Finish f) const;
    i64 count(std::string_view what) const;
};

class Derivation {
public:
    Derivation(Seed seed, int lod) : rng_(seed), seed_(seed), lod_(lod) {}

    int lod() const { return lod_; }
    // The shape's own random numbers: from its seed, whatever the order the rules run in.
    Rng& rng() { return rng_; }

    void part(const Box3& b, Finish f);                // a finished part
    void shape(const Box3& b, std::string_view name);  // a shape for its rule
    void count(std::string_view what, i64 n = 1);

    // `b` cut along an axis: the fixed spans as given (cut down, from the last, if they do not fit),
    // the shares of what is left in proportion, the odd centimetres to the last share.
    static std::vector<Box3> split(const Box3& b, Axis axis, std::span<const Span> spans);
    static std::vector<Box3> split(const Box3& b, Axis axis, std::initializer_list<Span> spans) {
        return split(b, axis, std::span<const Span>(spans.begin(), spans.size()));
    }
    // As many of about `size` as fit along an axis (one at least), all within a centimetre the same.
    static std::vector<Box3> repeat(const Box3& b, Axis axis, i32 size);
    // `b` less a margin on each side: (x0, x1) off its ends along x, and so on.
    static Box3 inset(const Box3& b, i32 x0, i32 x1, i32 y0, i32 y1, i32 z0, i32 z1);

private:
    friend Building derive(const Grammar&, std::string_view, const Box3&, Seed, int, i32);
    struct Pending {
        Box3 box;
        std::string name;
        Seed seed;
    };
    Rng rng_;
    Seed seed_;
    int lod_;
    u64 children_ = 0;
    std::vector<Pending> out_;
    Building* building_ = nullptr;
};

// Grows a building from an axiom: its shape's name and box. No more than `limit` shapes are derived, so
// a rule that feeds itself still ends.
Building derive(const Grammar& g, std::string_view axiom, const Box3& box, Seed seed, int lod = 1,
                i32 limit = 100'000);

} // namespace ucbid::gen
