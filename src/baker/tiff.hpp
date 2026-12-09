// baker: GeoTIFF rasters, as ETOPO 2022 ships: one band of 32-bit floats (or 16-bit integers), in tiles
// or strips, uncompressed or Deflate, with or without a predictor; the georeferencing from the GeoTIFF
// tags (pixel scale, tie point, raster type) and GDAL's no-data tag. Classic TIFF, little-endian.
#pragma once

#include "core/types.hpp"

#include <string>
#include <vector>

namespace ucbid::baker {

class GeoTiff {
public:
    explicit GeoTiff(std::vector<u8> bytes);
    const std::string& error() const { return error_; }

    u32 width() const { return width_; }
    u32 height() const { return height_; }
    u32 block_width() const { return block_w_; }
    u32 block_height() const { return block_h_; }
    u32 blocks_across() const { return across_; }
    u32 blocks_down() const { return down_; }

    // The geography of pixel (column, row)'s centre: longitude and latitude in degrees.
    double lng_of(double column) const { return origin_x_ + (column + centre_) * scale_x_; }
    double lat_of(double row) const { return origin_y_ - (row + centre_) * scale_y_; }
    bool has_nodata() const { return has_nodata_; }
    double nodata() const { return nodata_; }

    // One block (tile or strip), decoded: block_width × block_height values, row by row. Blocks at the
    // right and bottom edges are padded past the image, as TIFF stores them. Empty, with *why set, on
    // failure. Safe to call from several threads at once.
    std::vector<float> block(u32 index, std::string* why) const;

private:
    std::vector<u8> bytes_;
    std::string error_;
    u32 width_ = 0, height_ = 0, block_w_ = 0, block_h_ = 0, across_ = 0, down_ = 0;
    u32 bits_ = 0, format_ = 1, compression_ = 1, predictor_ = 1;
    std::vector<u64> offsets_, counts_;
    double origin_x_ = 0, origin_y_ = 0, scale_x_ = 1, scale_y_ = 1, centre_ = 0.5;
    bool has_nodata_ = false;
    double nodata_ = 0;
};

} // namespace ucbid::baker
