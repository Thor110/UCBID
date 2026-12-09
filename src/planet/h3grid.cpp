#include "planet/grid.hpp"

#include <h3api.h>

#include <cmath>

namespace ucbid::planet {

Vec3i to_millimetres(LatLng p) {
    const double r = static_cast<double>(kEarthRadiusMm);
    const double c = std::cos(p.lat);
    return {static_cast<i64>(std::llround(r * c * std::cos(p.lng))),
            static_cast<i64>(std::llround(r * c * std::sin(p.lng))),
            static_cast<i64>(std::llround(r * std::sin(p.lat)))};
}

LatLng to_latlng(double x, double y, double z) {
    return {std::atan2(z, std::sqrt(x * x + y * y)), std::atan2(y, x)};
}

Vec3i Grid::centre(CellId cell) const { return to_millimetres(centre_latlng(cell)); }

namespace {

class H3Grid final : public Grid {
public:
    int max_resolution() const override { return 15; }

    bool valid(CellId cell) const override { return isValidCell(cell) != 0; }
    int resolution(CellId cell) const override { return getResolution(cell); }
    bool is_pentagon(CellId cell) const override { return isPentagon(cell) != 0; }

    u64 cell_count(int res) const override {
        int64_t n = 0;
        if (getNumCells(res, &n) != E_SUCCESS) return 0;
        return static_cast<u64>(n);
    }

    std::vector<CellId> base_cells() const override {
        std::vector<CellId> out(static_cast<usize>(res0CellCount()));
        getRes0Cells(out.data());
        return out;
    }

    CellId parent(CellId cell, int res) const override {
        H3Index p = 0;
        return cellToParent(cell, res, &p) == E_SUCCESS ? p : kNoCell;
    }

    std::vector<CellId> children(CellId cell, int res) const override {
        int64_t n = 0;
        if (cellToChildrenSize(cell, res, &n) != E_SUCCESS) return {};
        std::vector<CellId> out(static_cast<usize>(n));
        if (cellToChildren(cell, res, out.data()) != E_SUCCESS) return {};
        return out;
    }

    CellId centre_child(CellId cell, int res) const override {
        H3Index c = 0;
        return cellToCenterChild(cell, res, &c) == E_SUCCESS ? c : kNoCell;
    }

    std::vector<CellId> neighbours(CellId cell) const override {
        H3Index ring[7] = {};
        if (gridDisk(cell, 1, ring) != E_SUCCESS) return {};
        std::vector<CellId> out;
        for (H3Index h : ring)
            if (h != 0 && h != cell) out.push_back(h);
        return out;
    }

    std::string to_string(CellId cell) const override {
        char buf[17] = {};
        if (h3ToString(cell, buf, sizeof buf) != E_SUCCESS) return {};
        return buf;
    }

    std::optional<CellId> parse(const std::string& text) const override {
        H3Index h = 0;
        if (text.empty() || stringToH3(text.c_str(), &h) != E_SUCCESS || !isValidCell(h)) return std::nullopt;
        return h;
    }

    LatLng centre_latlng(CellId cell) const override {
        ::LatLng c{};
        cellToLatLng(cell, &c);
        return {c.lat, c.lng};
    }

    std::vector<LatLng> corners(CellId cell) const override {
        CellBoundary b{};
        if (cellToBoundary(cell, &b) != E_SUCCESS) return {};
        std::vector<LatLng> out(static_cast<usize>(b.numVerts));
        for (int i = 0; i < b.numVerts; ++i) out[static_cast<usize>(i)] = {b.verts[i].lat, b.verts[i].lng};
        return out;
    }

    CellId cell_at(LatLng where, int res) const override {
        const ::LatLng p{where.lat, where.lng};
        H3Index h = 0;
        return latLngToCell(&p, res, &h) == E_SUCCESS ? h : kNoCell;
    }

    double typical_edge_km(int res) const override {
        double km = 0;
        getHexagonEdgeLengthAvgKm(res, &km);
        return km;
    }
};

} // namespace

std::unique_ptr<Grid> make_h3_grid() { return std::make_unique<H3Grid>(); }

} // namespace ucbid::planet
