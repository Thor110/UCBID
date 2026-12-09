#include "core/hash.hpp"

namespace ucbid {

u64 hash_text(std::string_view text) {
    Hasher h;
    h.add(text);
    return h.digest();
}

Hasher& Hasher::add(u64 v) {
    a_ = mix64(a_ ^ v);
    b_ = mix64(b_ + (v ^ 0xA4093822299F31D0ull)) ^ (a_ >> 17);
    ++count_;
    return *this;
}

Hasher& Hasher::add(std::string_view text) {
    add(static_cast<u64>(text.size()));
    u64 word = 0;
    int n = 0;
    for (unsigned char c : text) {
        word |= static_cast<u64>(c) << (8 * n);
        if (++n == 8) {
            add(word);
            word = 0;
            n = 0;
        }
    }
    if (n != 0) add(word);
    return *this;
}

u64 Hasher::digest() const { return mix64(a_ ^ mix64(b_ ^ count_)); }

} // namespace ucbid
