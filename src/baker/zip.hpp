// baker: reading files out of a zip archive (stored or Deflate entries), the form Natural Earth ships in.
// The baker reads the archives as downloaded, so the SHA-256 it records is the download's own.
#pragma once

#include "core/types.hpp"

#include <optional>
#include <span>
#include <string>
#include <vector>

namespace ucbid::baker {

std::optional<std::vector<u8>> read_file(const std::string& path);

class Zip {
public:
    struct Entry {
        std::string name;
        u16 method = 0; // 0 stored, 8 Deflate
        u32 crc = 0;
        u64 packed = 0, size = 0;
        u64 header_at = 0; // the local header's offset
    };

    // Reads the central directory; error() says what went wrong if it could not.
    explicit Zip(std::vector<u8> bytes);
    const std::string& error() const { return error_; }
    const std::vector<Entry>& entries() const { return entries_; }

    // The entry whose name ends with the suffix given (".shp", ".dbf", "VERSION.txt"), decoded and its
    // CRC checked; nothing if there is no such entry, or it is not exactly one, or it fails to decode.
    std::optional<std::vector<u8>> extract(const std::string& suffix, std::string* why = nullptr) const;

private:
    std::vector<u8> bytes_;
    std::vector<Entry> entries_;
    std::string error_;
};

} // namespace ucbid::baker
