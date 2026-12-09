#include "planet/address.hpp"

#include "core/text.hpp"

namespace ucbid::planet {

Level Address::level() const {
    int n = 0;
    while (n < kLevels - 1 && index[static_cast<usize>(n)] >= 0) ++n;
    return static_cast<Level>(n);
}

Address Address::child(i32 i) const {
    Address a = *this;
    const int n = static_cast<int>(level());
    if (n < kLevels - 1) a.index[static_cast<usize>(n)] = i;
    return a;
}

Address Address::parent() const {
    Address a = *this;
    const int n = static_cast<int>(level());
    if (n > 0) a.index[static_cast<usize>(n - 1)] = -1;
    return a;
}

Seed Address::seed(Seed planet) const {
    Seed s = planet;
    for (int i = 0; i < static_cast<int>(level()); ++i)
        s = s.child(static_cast<u64>(index[static_cast<usize>(i)]));
    return s;
}

std::string Address::to_string() const {
    std::string s;
    for (int i = 0; i < static_cast<int>(level()); ++i) {
        if (i) s += '/';
        s += std::to_string(index[static_cast<usize>(i)]);
    }
    return s.empty() ? "planet" : s;
}

bool Address::parse(const std::string& text, Address& out) {
    out = Address{};
    if (text == "planet") return true;
    const auto parts = split(text, '/');
    if (parts.empty() || parts.size() > kLevels - 1) return false;
    for (usize i = 0; i < parts.size(); ++i) {
        const auto v = parse_i64(parts[i]);
        if (!v || *v < 0 || *v > INT32_MAX) return false;
        out.index[i] = static_cast<i32>(*v);
    }
    return true;
}

} // namespace ucbid::planet
