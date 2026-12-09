// baker: Deflate decoding. The structure follows RFC 1951 section by section; the Huffman decoding
// uses a ten-bit lookup table for the common short codes and the canonical walk (as in zlib's
// reference decoder, puff) for the rest.
#include "baker/inflate.hpp"

#include <algorithm>
#include <array>

namespace ucbid::baker {

namespace {

constexpr int kMaxBits = 15;
constexpr int kFastBits = 10;

struct Huffman {
    std::array<u16, kMaxBits + 1> count{};
    std::array<u16, 288> symbol{};
    std::array<u16, 1 << kFastBits> fast{}; // (symbol << 4) | length, or 0 for "longer than kFastBits"
};

// Builds a canonical code from code lengths. Returns false if the lengths over-subscribe the code;
// an incomplete code is allowed (RFC 1951 permits one, for a single distance code).
bool build(Huffman& h, const u8* lengths, int n) {
    h.count.fill(0);
    h.fast.fill(0);
    for (int s = 0; s < n; ++s) ++h.count[lengths[s]];
    if (h.count[0] == n) return true; // no codes: fine until one is used
    int left = 1;
    for (int len = 1; len <= kMaxBits; ++len) {
        left <<= 1;
        left -= h.count[len];
        if (left < 0) return false;
    }
    std::array<u16, kMaxBits + 2> offs{};
    for (int len = 1; len < kMaxBits; ++len) offs[len + 1] = static_cast<u16>(offs[len] + h.count[len]);
    for (int s = 0; s < n; ++s)
        if (lengths[s] != 0) h.symbol[offs[lengths[s]]++] = static_cast<u16>(s);

    // The lookup table: each code of up to kFastBits bits, bit-reversed (Deflate sends codes from the
    // most significant bit, but the bit reader hands them over from the least), filled in at every
    // index whose low bits match it.
    int code = 0, index = 0;
    for (int len = 1; len <= kFastBits; ++len) {
        for (int k = 0; k < h.count[len]; ++k, ++code, ++index) {
            int rev = 0;
            for (int b = 0; b < len; ++b) rev |= ((code >> b) & 1) << (len - 1 - b);
            const u16 entry = static_cast<u16>((h.symbol[index] << 4) | len);
            for (int fill = rev; fill < (1 << kFastBits); fill += 1 << len) h.fast[fill] = entry;
        }
        code <<= 1;
    }
    return true;
}

class Decoder {
public:
    Decoder(std::span<const u8> in, std::vector<u8>& out) : in_(in), out_(out) {}

    std::string run() {
        build_fixed();
        bool last = false;
        while (!last) {
            last = bits(1) != 0;
            const u32 type = bits(2);
            std::string e;
            if (type == 0) e = stored();
            else if (type == 1) e = codes(fixed_lit_, fixed_dist_);
            else if (type == 2) e = dynamic();
            else e = "a block of the reserved type 3";
            if (!e.empty()) return e;
            if (past_end()) return "the stream ends early";
        }
        return {};
    }

    // Whole bytes taken from the input so far (the buffer's unread whole bytes handed back).
    usize consumed() const { return pos_ - static_cast<usize>(nbits_ / 8 - overrun_); }

private:
    std::span<const u8> in_;
    std::vector<u8>& out_;
    usize pos_ = 0;
    u64 buf_ = 0;
    int nbits_ = 0;
    int overrun_ = 0; // zero bytes supplied past the end, so a code can be looked at near the end

    bool past_end() const {
        return (pos_ + static_cast<usize>(overrun_)) * 8 - static_cast<usize>(nbits_) > in_.size() * 8;
    }
    Huffman fixed_lit_, fixed_dist_;

    void need(int n) {
        while (nbits_ < n) {
            u64 byte = 0;
            if (pos_ < in_.size()) byte = in_[pos_++];
            else ++overrun_;
            buf_ |= byte << nbits_;
            nbits_ += 8;
        }
    }

    u32 bits(int n) {
        if (n == 0) return 0;
        need(n);
        const u32 v = static_cast<u32>(buf_ & ((u64{1} << n) - 1));
        buf_ >>= n;
        nbits_ -= n;
        return v;
    }

    int decode(const Huffman& h) {
        need(kMaxBits);
        const u16 entry = h.fast[buf_ & ((1u << kFastBits) - 1)];
        if (entry != 0) {
            const int len = entry & 15;
            buf_ >>= len;
            nbits_ -= len;
            return entry >> 4;
        }
        int code = 0, first = 0, index = 0;
        for (int len = 1; len <= kMaxBits; ++len) {
            code |= static_cast<int>(bits(1));
            const int count = h.count[len];
            if (code - count < first) return h.symbol[index + (code - first)];
            index += count;
            first += count;
            first <<= 1;
            code <<= 1;
        }
        return -1;
    }

    std::string stored() {
        // Discard the rest of the current byte, then hand back whole bytes still in the buffer.
        bits(nbits_ % 8);
        if (past_end()) return "the stream ends early";
        pos_ -= static_cast<usize>(nbits_ / 8 - overrun_);
        buf_ = 0;
        nbits_ = 0;
        overrun_ = 0;
        if (pos_ + 4 > in_.size()) return "a stored block's length is cut off";
        const u32 len = in_[pos_] | (in_[pos_ + 1] << 8);
        const u32 nlen = in_[pos_ + 2] | (in_[pos_ + 3] << 8);
        pos_ += 4;
        if (len != (~nlen & 0xFFFFu)) return "a stored block's length fails its check";
        if (pos_ + len > in_.size()) return "a stored block runs past the end";
        out_.insert(out_.end(), in_.begin() + static_cast<std::ptrdiff_t>(pos_),
                    in_.begin() + static_cast<std::ptrdiff_t>(pos_ + len));
        pos_ += len;
        return {};
    }

    std::string codes(const Huffman& lit, const Huffman& dist) {
        static constexpr u16 kLenBase[29] = {3,  4,  5,  6,  7,  8,  9,  10, 11,  13,  15,  17,  19,  23, 27,
                                             31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258};
        static constexpr u8 kLenExtra[29] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2,
                                             2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
        static constexpr u16 kDistBase[30] = {1,   2,   3,   4,   5,    7,    9,    13,   17,   25,
                                              33,  49,  65,  97,  129,  193,  257,  385,  513,  769,
                                              1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577};
        static constexpr u8 kDistExtra[30] = {0, 0, 0, 0, 1, 1, 2, 2,  3,  3,  4,  4,  5,  5,  6,
                                              6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13};
        for (;;) {
            const int sym = decode(lit);
            if (sym < 0) return "an invalid literal or length code";
            if (past_end()) return "the stream ends early";
            if (sym < 256) {
                out_.push_back(static_cast<u8>(sym));
            } else if (sym == 256) {
                return {};
            } else {
                const int li = sym - 257;
                if (li >= 29) return "an invalid length symbol";
                const usize len = kLenBase[li] + bits(kLenExtra[li]);
                const int ds = decode(dist);
                if (ds < 0 || ds >= 30) return "an invalid distance code";
                const usize d = kDistBase[ds] + bits(kDistExtra[ds]);
                if (d > out_.size()) return "a distance reaches back before the start";
                usize from = out_.size() - d;
                for (usize k = 0; k < len; ++k) out_.push_back(out_[from++]);
            }
        }
    }

    std::string dynamic() {
        const int nlen = static_cast<int>(bits(5)) + 257;
        const int ndist = static_cast<int>(bits(5)) + 1;
        const int ncode = static_cast<int>(bits(4)) + 4;
        if (nlen > 286 || ndist > 30) return "too many codes in a dynamic block";
        static constexpr u8 kOrder[19] = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};
        u8 lengths[320] = {};
        for (int i = 0; i < ncode; ++i) lengths[kOrder[i]] = static_cast<u8>(bits(3));
        Huffman lencode;
        if (!build(lencode, lengths, 19)) return "an over-subscribed code-length code";
        int i = 0;
        while (i < nlen + ndist) {
            const int sym = decode(lencode);
            if (sym < 0) return "an invalid code-length code";
            if (sym < 16) {
                lengths[i++] = static_cast<u8>(sym);
                continue;
            }
            u8 value = 0;
            int repeat = 0;
            if (sym == 16) {
                if (i == 0) return "a repeat with nothing before it";
                value = lengths[i - 1];
                repeat = 3 + static_cast<int>(bits(2));
            } else if (sym == 17) {
                repeat = 3 + static_cast<int>(bits(3));
            } else {
                repeat = 11 + static_cast<int>(bits(7));
            }
            if (i + repeat > nlen + ndist) return "code lengths run past their count";
            while (repeat-- > 0) lengths[i++] = value;
        }
        if (lengths[256] == 0) return "no end-of-block code";
        Huffman lit, dist;
        if (!build(lit, lengths, nlen)) return "an over-subscribed literal/length code";
        if (!build(dist, lengths + nlen, ndist)) return "an over-subscribed distance code";
        return codes(lit, dist);
    }

    void build_fixed() {
        u8 l[288];
        int s = 0;
        for (; s < 144; ++s) l[s] = 8;
        for (; s < 256; ++s) l[s] = 9;
        for (; s < 280; ++s) l[s] = 7;
        for (; s < 288; ++s) l[s] = 8;
        build(fixed_lit_, l, 288);
        for (s = 0; s < 30; ++s) l[s] = 5;
        build(fixed_dist_, l, 30);
    }

};

} // namespace

Inflated inflate(std::span<const u8> in, usize expected_size) {
    Inflated r;
    if (expected_size) r.bytes.reserve(expected_size);
    Decoder d(in, r.bytes);
    r.error = d.run();
    if (r.ok() && expected_size && r.bytes.size() != expected_size)
        r.error = "decoded " + std::to_string(r.bytes.size()) + " bytes, expected " + std::to_string(expected_size);
    return r;
}

Inflated zlib_inflate(std::span<const u8> in, usize expected_size) {
    Inflated r;
    if (in.size() < 6) {
        r.error = "too short for a zlib stream";
        return r;
    }
    const u8 cmf = in[0], flg = in[1];
    if ((cmf & 15) != 8 || ((cmf << 8) | flg) % 31 != 0 || (flg & 0x20) != 0) {
        r.error = "not a zlib stream of the kind expected (Deflate, no preset dictionary)";
        return r;
    }
    if (expected_size) r.bytes.reserve(expected_size);
    Decoder d(in.subspan(2), r.bytes);
    r.error = d.run();
    if (!r.ok()) return r;
    const usize at = 2 + d.consumed();
    if (at + 4 > in.size()) {
        r.error = "the zlib checksum is missing";
        return r;
    }
    const u32 want = (u32{in[at]} << 24) | (u32{in[at + 1]} << 16) | (u32{in[at + 2]} << 8) | in[at + 3];
    if (adler32(r.bytes) != want) r.error = "the zlib checksum does not match";
    else if (expected_size && r.bytes.size() != expected_size)
        r.error = "decoded " + std::to_string(r.bytes.size()) + " bytes, expected " + std::to_string(expected_size);
    return r;
}

u32 adler32(std::span<const u8> data) {
    u32 a = 1, b = 0;
    usize i = 0;
    while (i < data.size()) {
        const usize end = std::min(data.size(), i + 5552); // the most bytes before b can overflow
        for (; i < end; ++i) {
            a += data[i];
            b += a;
        }
        a %= 65521;
        b %= 65521;
    }
    return (b << 16) | a;
}

u32 crc32(std::span<const u8> data) {
    static const auto table = [] {
        std::array<u32, 256> t{};
        for (u32 n = 0; n < 256; ++n) {
            u32 c = n;
            for (int k = 0; k < 8; ++k) c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
            t[n] = c;
        }
        return t;
    }();
    u32 c = 0xFFFFFFFFu;
    for (u8 byte : data) c = table[(c ^ byte) & 0xFF] ^ (c >> 8);
    return c ^ 0xFFFFFFFFu;
}

} // namespace ucbid::baker
