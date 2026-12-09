// baker: ESRI shapefiles (the .shp geometry and the .dbf attribute table), and an index for asking which
// polygon a point falls in. Natural Earth's borders come this way.
#pragma once

#include "core/types.hpp"

#include <span>
#include <string>
#include <vector>

namespace ucbid::baker {

// A point in degrees, as shapefiles give it: x is longitude, y latitude.
struct Pt {
    double x = 0, y = 0;
};

// One record's polygon: every ring of every part, outer rings and holes alike. Whether a point is
// inside is decided by the even-odd rule over all of them, which needs no ring orientation.
struct Shape {
    std::vector<std::vector<Pt>> rings;
    double min_x = 0, min_y = 0, max_x = 0, max_y = 0;
};

struct Shapes {
    std::vector<Shape> shapes;
    std::string error;
};
Shapes read_shp(std::span<const u8> bytes);

// A dBASE table, as shapefiles carry their attributes. Text is returned as stored (Natural Earth's is
// UTF-8, as its .cpg says), with the padding of spaces and NULs trimmed.
class Table {
public:
    explicit Table(std::span<const u8> bytes);
    const std::string& error() const { return error_; }
    usize rows() const { return rows_; }
    bool has(const std::string& field) const { return column(field) >= 0; }
    std::string get(usize row, const std::string& field) const;

private:
    struct Field {
        std::string name;
        usize offset = 0, length = 0;
    };
    std::vector<u8> bytes_;
    std::vector<Field> fields_;
    usize rows_ = 0, header_ = 0, record_ = 0;
    std::string error_;
    int column(const std::string& field) const;
};

// Which of a set of polygons holds a point. Built once; each query looks only at the polygons whose
// one-degree squares the point is in, and in each only at the edges crossing the point's latitude.
class PolygonIndex {
public:
    explicit PolygonIndex(const std::vector<Shape>& shapes);
    // The first shape holding the point (lng, lat in degrees), or -1.
    int find(double lng, double lat) const;

private:
    struct Edge {
        double x0, y0, x1, y1;
    };
    struct Item {
        double min_x, min_y, max_x, max_y;
        double band_height;
        std::vector<Edge> edges;
        std::vector<u32> band_start; // edges_in_band[band_start[b] .. band_start[b+1])
        std::vector<u32> band_edges;
    };
    std::vector<Item> items_;
    std::vector<std::vector<u32>> squares_; // 360 × 180 one-degree squares: the shapes touching each
    bool inside(const Item& it, double x, double y) const;
};

} // namespace ucbid::baker
