// baker: Deflate (RFC 1951) and zlib (RFC 1950) decoding, for the sources the baker reads: the zip files
// Natural Earth ships in, and the Deflate-compressed tiles of ETOPO's GeoTIFF.
//
// Written here rather than fetched, so that the baker needs nothing beyond the C++ standard library and
// H3. Decoding only: the anchor the baker writes uses its own simple coding (planet/earth.hpp).
#pragma once

#include "core/types.hpp"

#include <span>
#include <string>
#include <vector>

namespace ucbid::baker {

struct Inflated {
    std::vector<u8> bytes;
    std::string error; // empty when the stream decoded completely
    bool ok() const { return error.empty(); }
};

// A raw Deflate stream. expected_size, when known, is reserved up front and checked at the end.
Inflated inflate(std::span<const u8> in, usize expected_size = 0);

// A zlib stream: a two-byte header, Deflate data, and an Adler-32 checksum, which is checked.
Inflated zlib_inflate(std::span<const u8> in, usize expected_size = 0);

u32 adler32(std::span<const u8> data);
u32 crc32(std::span<const u8> data);

} // namespace ucbid::baker
