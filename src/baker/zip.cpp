// baker: zip archives (PKWARE's APPNOTE, the parts every archiver writes: no zip64, no encryption).
#include "baker/zip.hpp"

#include "baker/inflate.hpp"

#include <fstream>
#include <iterator>

namespace ucbid::baker {

namespace {

u32 le16(const std::vector<u8>& b, usize at) { return b[at] | (u32{b[at + 1]} << 8); }
u32 le32(const std::vector<u8>& b, usize at) { return le16(b, at) | (le16(b, at + 2) << 16); }

bool ends_with(const std::string& s, const std::string& tail) {
    return s.size() >= tail.size() && s.compare(s.size() - tail.size(), tail.size(), tail) == 0;
}

} // namespace

std::optional<std::vector<u8>> read_file(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    if (!f) return std::nullopt;
    std::vector<u8> bytes((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    return bytes;
}

Zip::Zip(std::vector<u8> bytes) : bytes_(std::move(bytes)) {
    // The end-of-central-directory record: within the last 64 KiB + 22 bytes (a comment may follow it).
    const usize n = bytes_.size();
    if (n < 22) {
        error_ = "too short to be a zip archive";
        return;
    }
    usize eocd = n;
    const usize lowest = n > 65557 ? n - 65557 : 0;
    for (usize at = n - 22 + 1; at-- > lowest;)
        if (le32(bytes_, at) == 0x06054b50u) {
            eocd = at;
            break;
        }
    if (eocd == n) {
        error_ = "no end-of-central-directory record: not a zip archive";
        return;
    }
    const u32 count = le16(bytes_, eocd + 10);
    usize at = le32(bytes_, eocd + 16);
    for (u32 i = 0; i < count; ++i) {
        if (at + 46 > n || le32(bytes_, at) != 0x02014b50u) {
            error_ = "the central directory is damaged";
            return;
        }
        Entry e;
        e.method = static_cast<u16>(le16(bytes_, at + 10));
        e.crc = le32(bytes_, at + 16);
        e.packed = le32(bytes_, at + 20);
        e.size = le32(bytes_, at + 24);
        const u32 name_len = le16(bytes_, at + 28), extra_len = le16(bytes_, at + 30), comment_len = le16(bytes_, at + 32);
        e.header_at = le32(bytes_, at + 42);
        if (at + 46 + name_len > n) {
            error_ = "the central directory is damaged";
            return;
        }
        e.name.assign(reinterpret_cast<const char*>(&bytes_[at + 46]), name_len);
        entries_.push_back(std::move(e));
        at += 46 + name_len + extra_len + comment_len;
    }
}

std::optional<std::vector<u8>> Zip::extract(const std::string& suffix, std::string* why) const {
    auto fail = [&](const std::string& reason) -> std::optional<std::vector<u8>> {
        if (why) *why = reason;
        return std::nullopt;
    };
    const Entry* found = nullptr;
    for (const Entry& e : entries_)
        if (ends_with(e.name, suffix)) {
            if (found) return fail("more than one entry ends with " + suffix);
            found = &e;
        }
    if (!found) return fail("no entry ends with " + suffix);
    const Entry& e = *found;
    const usize h = static_cast<usize>(e.header_at);
    if (h + 30 > bytes_.size() || le32(bytes_, h) != 0x04034b50u) return fail(e.name + ": its local header is damaged");
    const usize data = h + 30 + le16(bytes_, h + 26) + le16(bytes_, h + 28);
    if (data + e.packed > bytes_.size()) return fail(e.name + ": runs past the end of the archive");
    const std::span<const u8> packed(bytes_.data() + data, static_cast<usize>(e.packed));
    std::vector<u8> out;
    if (e.method == 0) {
        out.assign(packed.begin(), packed.end());
    } else if (e.method == 8) {
        Inflated r = inflate(packed, static_cast<usize>(e.size));
        if (!r.ok()) return fail(e.name + ": " + r.error);
        out = std::move(r.bytes);
    } else {
        return fail(e.name + ": compression method " + std::to_string(e.method) + " is not supported");
    }
    if (out.size() != e.size || crc32(out) != e.crc) return fail(e.name + ": its CRC-32 does not match");
    return out;
}

} // namespace ucbid::baker
