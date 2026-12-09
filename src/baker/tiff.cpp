// baker: GeoTIFF (TIFF 6.0, Adobe's Technical Note 3 for the floating-point predictor, and the GeoTIFF
// 1.1 standard for the georeferencing).
#include "baker/tiff.hpp"

#include "baker/inflate.hpp"

#include <bit>
#include <cstdlib>

namespace ucbid::baker {

namespace {

u32 le16(const std::vector<u8>& b, usize at) { return b[at] | (u32{b[at + 1]} << 8); }
u32 le32(const std::vector<u8>& b, usize at) { return le16(b, at) | (le16(b, at + 2) << 16); }
double le_double(const std::vector<u8>& b, usize at) {
    u64 v = 0;
    for (int k = 7; k >= 0; --k) v = (v << 8) | b[at + static_cast<usize>(k)];
    return std::bit_cast<double>(v);
}

} // namespace

GeoTiff::GeoTiff(std::vector<u8> bytes) : bytes_(std::move(bytes)) {
    const auto& b = bytes_;
    if (b.size() < 8 || b[0] != 'I' || b[1] != 'I' || le16(b, 2) != 42) {
        error_ = "not a little-endian classic TIFF";
        return;
    }
    const usize ifd = le32(b, 4);
    if (ifd + 2 > b.size()) {
        error_ = "the image directory is outside the file";
        return;
    }
    const u32 n = le16(b, ifd);
    u32 rows_per_strip = 0, samples = 1;
    std::vector<double> scale, tie;
    std::vector<u32> geokeys;
    std::string nodata_text;
    auto size_of = [](u32 type) -> usize {
        switch (type) {
        case 1: case 2: case 6: case 7: return 1;
        case 3: case 8: return 2;
        case 4: case 9: case 11: return 4;
        case 5: case 10: case 12: return 8;
        default: return 0;
        }
    };
    for (u32 i = 0; i < n; ++i) {
        const usize e = ifd + 2 + 12 * usize{i};
        if (e + 12 > b.size()) {
            error_ = "the image directory runs past the end";
            return;
        }
        const u32 tag = le16(b, e), type = le16(b, e + 2), count = le32(b, e + 4);
        const usize unit = size_of(type);
        if (unit == 0) continue;
        const usize at = unit * count <= 4 ? e + 8 : le32(b, e + 8);
        if (at + unit * count > b.size()) {
            error_ = "a tag's values are outside the file";
            return;
        }
        auto value = [&](u32 k) -> u64 { return type == 3 ? le16(b, at + 2 * usize{k}) : le32(b, at + 4 * usize{k}); };
        switch (tag) {
        case 256: width_ = static_cast<u32>(value(0)); break;
        case 257: height_ = static_cast<u32>(value(0)); break;
        case 258: bits_ = static_cast<u32>(value(0)); break;
        case 259: compression_ = static_cast<u32>(value(0)); break;
        case 277: samples = static_cast<u32>(value(0)); break;
        case 278: rows_per_strip = static_cast<u32>(value(0)); break;
        case 317: predictor_ = static_cast<u32>(value(0)); break;
        case 322: block_w_ = static_cast<u32>(value(0)); break;
        case 323: block_h_ = static_cast<u32>(value(0)); break;
        case 339: format_ = static_cast<u32>(value(0)); break;
        case 273: case 324:
            offsets_.clear();
            for (u32 k = 0; k < count; ++k) offsets_.push_back(value(k));
            break;
        case 279: case 325:
            counts_.clear();
            for (u32 k = 0; k < count; ++k) counts_.push_back(value(k));
            break;
        case 33550:
            for (u32 k = 0; k < count; ++k) scale.push_back(le_double(b, at + 8 * usize{k}));
            break;
        case 33922:
            for (u32 k = 0; k < count; ++k) tie.push_back(le_double(b, at + 8 * usize{k}));
            break;
        case 34735:
            for (u32 k = 0; k < count; ++k) geokeys.push_back(le16(b, at + 2 * usize{k}));
            break;
        case 42113:
            nodata_text.assign(reinterpret_cast<const char*>(&b[at]), count);
            break;
        default: break;
        }
    }
    if (block_w_ == 0) { // strips: blocks the width of the image
        block_w_ = width_;
        block_h_ = rows_per_strip ? rows_per_strip : height_;
    }
    if (width_ == 0 || height_ == 0 || block_h_ == 0) {
        error_ = "the image has no size";
        return;
    }
    across_ = (width_ + block_w_ - 1) / block_w_;
    down_ = (height_ + block_h_ - 1) / block_h_;
    if (samples != 1) error_ = "only one band is supported";
    else if (!((format_ == 3 && bits_ == 32) || (format_ == 2 && bits_ == 16)))
        error_ = "only 32-bit floats and 16-bit integers are supported";
    else if (compression_ != 1 && compression_ != 8 && compression_ != 32946)
        error_ = "compression " + std::to_string(compression_) + " is not supported";
    else if (predictor_ < 1 || predictor_ > 3 || (predictor_ == 3 && format_ != 3) || (predictor_ == 2 && format_ != 2))
        error_ = "predictor " + std::to_string(predictor_) + " is not supported for this data";
    else if (offsets_.size() != usize{across_} * down_ || counts_.size() != offsets_.size())
        error_ = "the block offsets do not match the image's blocks";
    else if (scale.size() < 2 || tie.size() < 6)
        error_ = "no georeferencing (pixel scale and tie point)";
    if (!error_.empty()) return;
    scale_x_ = scale[0];
    scale_y_ = scale[1];
    // The tie point ties raster point (i, j) to model point (x, y).
    origin_x_ = tie[3] - tie[0] * scale_x_;
    origin_y_ = tie[4] + tie[1] * scale_y_;
    // GTRasterTypeGeoKey (1025): 1 means a pixel is an area (its corner at the tie point), 2 a point.
    for (usize k = 4; k + 3 < geokeys.size(); k += 4)
        if (geokeys[k] == 1025 && geokeys[k + 1] == 0) centre_ = geokeys[k + 3] == 2 ? 0.0 : 0.5;
    if (!nodata_text.empty()) {
        has_nodata_ = true;
        nodata_ = std::strtod(nodata_text.c_str(), nullptr);
    }
}

std::vector<float> GeoTiff::block(u32 index, std::string* why) const {
    auto fail = [&](const std::string& reason) {
        if (why) *why = "block " + std::to_string(index) + ": " + reason;
        return std::vector<float>{};
    };
    if (!error_.empty()) return fail(error_);
    if (index >= offsets_.size()) return fail("no such block");
    const usize at = static_cast<usize>(offsets_[index]), len = static_cast<usize>(counts_[index]);
    if (at + len > bytes_.size()) return fail("its data is outside the file");
    const usize bytes_per = bits_ / 8;
    const usize w = block_w_, h = block_h_, want = w * h * bytes_per;
    std::vector<u8> raw;
    if (compression_ == 1) {
        raw.assign(bytes_.begin() + static_cast<std::ptrdiff_t>(at), bytes_.begin() + static_cast<std::ptrdiff_t>(at + len));
    } else {
        Inflated r = zlib_inflate(std::span<const u8>(bytes_.data() + at, len), want);
        if (!r.ok()) return fail(r.error);
        raw = std::move(r.bytes);
    }
    if (raw.size() < want) {
        // The last strip of an image may be short.
        if (offsets_.size() == down_ && across_ == 1 && raw.size() % (w * bytes_per) == 0) raw.resize(want, 0);
        else return fail("decoded too few bytes");
    }
    std::vector<float> out(w * h);
    for (usize row = 0; row < h; ++row) {
        u8* p = raw.data() + row * w * bytes_per;
        if (predictor_ == 3) {
            // Floating point: the row's bytes were split into planes (most significant first), then
            // differenced byte by byte.
            for (usize i = 1; i < w * bytes_per; ++i) p[i] = static_cast<u8>(p[i] + p[i - 1]);
            for (usize c = 0; c < w; ++c) {
                const u32 v = (u32{p[c]} << 24) | (u32{p[w + c]} << 16) | (u32{p[2 * w + c]} << 8) | p[3 * w + c];
                out[row * w + c] = std::bit_cast<float>(v);
            }
            continue;
        }
        if (bits_ == 32) {
            for (usize c = 0; c < w; ++c) {
                const usize q = 4 * c;
                const u32 v = p[q] | (u32{p[q + 1]} << 8) | (u32{p[q + 2]} << 16) | (u32{p[q + 3]} << 24);
                out[row * w + c] = std::bit_cast<float>(v);
            }
        } else {
            i16 prev = 0;
            for (usize c = 0; c < w; ++c) {
                i16 v = static_cast<i16>(p[2 * c] | (p[2 * c + 1] << 8));
                if (predictor_ == 2) v = static_cast<i16>(v + prev);
                prev = v;
                out[row * w + c] = static_cast<float>(v);
            }
        }
    }
    return out;
}

} // namespace ucbid::baker
