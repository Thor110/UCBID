// The baker's readers (baker) and the Earth anchor (earth): roadmap step 4.
#include "test.hpp"

#include "baker/bake.hpp"
#include "baker/geology.hpp"
#include "baker/inflate.hpp"
#include "baker/json.hpp"
#include "baker/sha256.hpp"
#include "baker/shapes.hpp"
#include "baker/tiff.hpp"
#include "baker/zip.hpp"
#include "civic/sites.hpp"
#include "core/text.hpp"
#include "gen/geology.hpp"
#include "gen/pit.hpp"
#include "gen/cavern.hpp"
#include "gen/track.hpp"
#include "core/time.hpp"
#include "olap/grid.hpp"
#include "planet/earth.hpp"
#include "record/replay.hpp"
#include "ui/screens.hpp"
#include "view/look.hpp"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <set>
#include <string>

using namespace ucbid;

namespace {

const planet::Grid& grid() {
    static const auto g = planet::make_h3_grid();
    return *g;
}

std::vector<u8> bytes_of(const std::string& s) { return {s.begin(), s.end()}; }
std::string text_of(const std::vector<u8>& b) { return {b.begin(), b.end()}; }

const std::string kText = [] {
    std::string s;
    for (int i = 0; i < 6; ++i) s += "Underground, the cities keep the warmth of the rock. ";
    return s + "The surface is given back to nature.";
}();

// Made with Python's zlib and zipfile (level 9: a dynamic block, a fixed block; level 0: stored), and a
// GeoTIFF of 4 x 2 floats with Deflate and the floating-point predictor, written by hand to TIFF 6.0.
const std::vector<u8> kDynamic = {
    0x78, 0xda, 0xed, 0xcb, 0xdb, 0x0d, 0x80, 0x20, 0x0c, 0x46, 0xe1, 0x55, 0xfe, 0x01, 0x8c, 0xd3, 0xc8,
    0x00, 0x15, 0xca, 0x25, 0x44, 0x6a, 0x4a, 0xd1, 0xf5, 0x35, 0xb8, 0x86, 0x6f, 0xe7, 0x7b, 0x38, 0xae,
    0x05, 0xd6, 0xa4, 0x32, 0x5a, 0x58, 0x60, 0x99, 0xe1, 0x8b, 0x15, 0xee, 0xa8, 0xcc, 0xe7, 0xf4, 0x4d,
    0x7a, 0x58, 0x86, 0xc4, 0x29, 0x15, 0x5f, 0x57, 0xb8, 0x7f, 0xfa, 0xa6, 0xed, 0xad, 0x3e, 0x34, 0x92,
    0x67, 0x94, 0x8e, 0x54, 0x2e, 0x6e, 0xd8, 0xc9, 0x57, 0x98, 0xa0, 0x91, 0x0d, 0xe5, 0xf5, 0x01, 0x87,
    0xcf, 0x7f, 0x1b};
const std::vector<u8> kFixed = {
    0x78, 0xda, 0xcb, 0x48, 0xcd, 0xc9, 0xc9, 0xd7, 0x51, 0xc8, 0x40, 0xa2, 0x14, 0xca, 0xf3, 0x8b, 0x72,
    0x52, 0x00, 0x74, 0x87, 0x09, 0x1d};
const std::vector<u8> kStored = {
    0x78, 0x01, 0x01, 0x0c, 0x00, 0xf3, 0xff, 0x73, 0x74, 0x6f, 0x72, 0x65, 0x64, 0x20, 0x62, 0x79, 0x74,
    0x65, 0x73, 0x1f, 0xcf, 0x04, 0xd9};
const std::vector<u8> kZip = {
    0x50, 0x4b, 0x03, 0x04, 0x14, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x21, 0x00, 0xf5, 0x7a, 0x28,
    0xd7, 0x12, 0x00, 0x00, 0x00, 0x12, 0x00, 0x00, 0x00, 0x07, 0x00, 0x00, 0x00, 0x61, 0x2f, 0x62, 0x2e,
    0x74, 0x78, 0x74, 0x70, 0x6c, 0x61, 0x69, 0x6e, 0x20, 0x74, 0x65, 0x78, 0x74, 0x2c, 0x20, 0x73, 0x74,
    0x6f, 0x72, 0x65, 0x64, 0x50, 0x4b, 0x03, 0x04, 0x14, 0x00, 0x00, 0x00, 0x08, 0x00, 0x00, 0x00, 0x21,
    0x00, 0xac, 0xdd, 0xb0, 0x8e, 0x52, 0x00, 0x00, 0x00, 0x62, 0x01, 0x00, 0x00, 0x07, 0x00, 0x00, 0x00,
    0x61, 0x2f, 0x63, 0x2e, 0x64, 0x62, 0x66, 0xed, 0xcb, 0xdb, 0x0d, 0x80, 0x20, 0x0c, 0x46, 0xe1, 0x55,
    0xfe, 0x01, 0x8c, 0xd3, 0xc8, 0x00, 0x15, 0xca, 0x25, 0x44, 0x6a, 0x4a, 0xd1, 0xf5, 0x35, 0xb8, 0x86,
    0x6f, 0xe7, 0x7b, 0x38, 0xae, 0x05, 0xd6, 0xa4, 0x32, 0x5a, 0x58, 0x60, 0x99, 0xe1, 0x8b, 0x15, 0xee,
    0xa8, 0xcc, 0xe7, 0xf4, 0x4d, 0x7a, 0x58, 0x86, 0xc4, 0x29, 0x15, 0x5f, 0x57, 0xb8, 0x7f, 0xfa, 0xa6,
    0xed, 0xad, 0x3e, 0x34, 0x92, 0x67, 0x94, 0x8e, 0x54, 0x2e, 0x6e, 0xd8, 0xc9, 0x57, 0x98, 0xa0, 0x91,
    0x0d, 0xe5, 0xf5, 0x01, 0x50, 0x4b, 0x01, 0x02, 0x14, 0x03, 0x14, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x21, 0x00, 0xf5, 0x7a, 0x28, 0xd7, 0x12, 0x00, 0x00, 0x00, 0x12, 0x00, 0x00, 0x00, 0x07, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x01, 0x00, 0x00, 0x00, 0x00, 0x61,
    0x2f, 0x62, 0x2e, 0x74, 0x78, 0x74, 0x50, 0x4b, 0x01, 0x02, 0x14, 0x03, 0x14, 0x00, 0x00, 0x00, 0x08,
    0x00, 0x00, 0x00, 0x21, 0x00, 0xac, 0xdd, 0xb0, 0x8e, 0x52, 0x00, 0x00, 0x00, 0x62, 0x01, 0x00, 0x00,
    0x07, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x01, 0x37, 0x00, 0x00,
    0x00, 0x61, 0x2f, 0x63, 0x2e, 0x64, 0x62, 0x66, 0x50, 0x4b, 0x05, 0x06, 0x00, 0x00, 0x00, 0x00, 0x02,
    0x00, 0x02, 0x00, 0x6a, 0x00, 0x00, 0x00, 0xae, 0x00, 0x00, 0x00, 0x00, 0x00};
const std::vector<u8> kTiff = {
    0x49, 0x49, 0x2a, 0x00, 0x08, 0x00, 0x00, 0x00, 0x0f, 0x00, 0x00, 0x01, 0x03, 0x00, 0x01, 0x00, 0x00,
    0x00, 0x04, 0x00, 0x00, 0x00, 0x01, 0x01, 0x03, 0x00, 0x01, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00,
    0x02, 0x01, 0x03, 0x00, 0x01, 0x00, 0x00, 0x00, 0x20, 0x00, 0x00, 0x00, 0x03, 0x01, 0x03, 0x00, 0x01,
    0x00, 0x00, 0x00, 0x08, 0x00, 0x00, 0x00, 0x06, 0x01, 0x03, 0x00, 0x01, 0x00, 0x00, 0x00, 0x01, 0x00,
    0x00, 0x00, 0x11, 0x01, 0x04, 0x00, 0x01, 0x00, 0x00, 0x00, 0x21, 0x01, 0x00, 0x00, 0x15, 0x01, 0x03,
    0x00, 0x01, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x16, 0x01, 0x03, 0x00, 0x01, 0x00, 0x00, 0x00,
    0x02, 0x00, 0x00, 0x00, 0x17, 0x01, 0x04, 0x00, 0x01, 0x00, 0x00, 0x00, 0x25, 0x00, 0x00, 0x00, 0x3d,
    0x01, 0x03, 0x00, 0x01, 0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00, 0x53, 0x01, 0x03, 0x00, 0x01, 0x00,
    0x00, 0x00, 0x03, 0x00, 0x00, 0x00, 0x0e, 0x83, 0x0c, 0x00, 0x03, 0x00, 0x00, 0x00, 0xc2, 0x00, 0x00,
    0x00, 0x82, 0x84, 0x0c, 0x00, 0x06, 0x00, 0x00, 0x00, 0xda, 0x00, 0x00, 0x00, 0xaf, 0x87, 0x03, 0x00,
    0x08, 0x00, 0x00, 0x00, 0x0a, 0x01, 0x00, 0x00, 0x81, 0xa4, 0x02, 0x00, 0x07, 0x00, 0x00, 0x00, 0x1a,
    0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xe0, 0x3f, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0xe0, 0x3f, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x24, 0xc0, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x34, 0x40, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x01, 0x00, 0x00, 0x00,
    0x01, 0x00, 0x01, 0x04, 0x00, 0x00, 0x01, 0x00, 0x01, 0x00, 0x2d, 0x39, 0x39, 0x39, 0x39, 0x39, 0x00,
    0x78, 0xda, 0xb3, 0x6f, 0x6c, 0x69, 0xfa, 0x15, 0x90, 0xb5, 0xe1, 0x1a, 0x03, 0xc3, 0x3d, 0x25, 0x06,
    0x20, 0x70, 0xab, 0x6c, 0x3c, 0xc0, 0xf5, 0xcd, 0xe1, 0x80, 0xf3, 0x5e, 0x10, 0x8f, 0x01, 0x00, 0xd1,
    0x4d, 0x0b, 0x01};

} // namespace

TEST("baker", "checksums: CRC-32, Adler-32 and SHA-256 against their published values") {
    CHECK_EQ(baker::crc32(bytes_of("123456789")), u32{0xCBF43926});
    CHECK_EQ(baker::adler32(bytes_of("Wikipedia")), u32{0x11E60398});
    CHECK_EQ(baker::sha256_hex({}), std::string("e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"));
    CHECK_EQ(baker::sha256_hex(bytes_of("abc")),
             std::string("ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"));
    CHECK_EQ(baker::sha256_hex(bytes_of("abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq")),
             std::string("248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1"));
    // fed in pieces that straddle the 64-byte blocks
    baker::Sha256 h;
    const std::vector<u8> a(1000, 'a');
    for (int i = 0; i < 1000; ++i) h.add(a);
    CHECK_EQ(h.hex(), std::string("cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0"));
}

TEST("baker", "Deflate: stored, fixed and dynamic blocks; damage refused") {
    const baker::Inflated d = baker::zlib_inflate(kDynamic);
    CHECK(d.ok());
    CHECK_EQ(text_of(d.bytes), kText);
    const baker::Inflated f = baker::zlib_inflate(kFixed);
    CHECK(f.ok());
    CHECK_EQ(text_of(f.bytes), std::string("hello, hello, hello world"));
    const baker::Inflated s = baker::zlib_inflate(kStored);
    CHECK(s.ok());
    CHECK_EQ(text_of(s.bytes), std::string("stored bytes"));
    // a flipped bit fails the checksum or the decoding; a cut stream fails
    std::vector<u8> bad = kDynamic;
    bad[bad.size() / 2] ^= 0x10;
    CHECK(!baker::zlib_inflate(bad).ok());
    std::vector<u8> cut(kDynamic.begin(), kDynamic.end() - 9);
    CHECK(!baker::zlib_inflate(cut).ok());
}

TEST("baker", "zip: stored and Deflate entries, CRCs checked") {
    const baker::Zip zip(kZip);
    CHECK(zip.error().empty());
    CHECK_EQ(zip.entries().size(), usize{2});
    const auto b = zip.extract("b.txt");
    CHECK(b.has_value());
    if (b) CHECK_EQ(text_of(*b), std::string("plain text, stored"));
    const auto c = zip.extract(".dbf");
    CHECK(c.has_value());
    if (c) CHECK_EQ(text_of(*c), kText);
    std::string why;
    CHECK(!zip.extract(".shp", &why).has_value());
    CHECK(!why.empty());
    std::vector<u8> bad = kZip;
    bad[40] ^= 0xFF; // inside the first entry's data
    CHECK(!baker::Zip(bad).extract("b.txt").has_value());
}

TEST("baker", "GeoTIFF: Deflate, the floating-point predictor, and the georeferencing") {
    const baker::GeoTiff t(kTiff);
    CHECK(t.error().empty());
    CHECK_EQ(t.width(), u32{4});
    CHECK_EQ(t.height(), u32{2});
    std::string why;
    const std::vector<float> v = t.block(0, &why);
    CHECK(why.empty());
    const std::vector<float> want{1.5f, -2.25f, 1000.0f, -10935.5f, 0.0f, 8848.75f, -0.5f, 3.0f};
    CHECK(v == want);
    // pixels are areas: the first pixel's centre is half a pixel in from the tie point (-10, 20)
    CHECK(std::fabs(t.lng_of(0) - -9.75) < 1e-12);
    CHECK(std::fabs(t.lat_of(0) - 19.75) < 1e-12);
    CHECK(t.has_nodata());
    CHECK_EQ(t.nodata(), -99999.0);
}

TEST("baker", "shapes: a polygon with a hole, an island, and a table") {
    // a square with a square hole, and a separate island: the even-odd rule over all rings
    baker::Shape s;
    s.rings = {{{0, 0}, {10, 0}, {10, 10}, {0, 10}, {0, 0}},
               {{4, 4}, {6, 4}, {6, 6}, {4, 6}, {4, 4}},
               {{20, 20}, {21, 20}, {21, 21}, {20, 21}, {20, 20}}};
    s.min_x = 0, s.min_y = 0, s.max_x = 21, s.max_y = 21;
    baker::Shape far;
    far.rings = {{{-170, -50}, {-160, -50}, {-160, -40}, {-170, -40}, {-170, -50}}};
    far.min_x = -170, far.min_y = -50, far.max_x = -160, far.max_y = -40;
    const baker::PolygonIndex idx({s, far});
    CHECK_EQ(idx.find(2, 2), 0);
    CHECK_EQ(idx.find(5, 5), -1); // in the hole
    CHECK_EQ(idx.find(20.5, 20.5), 0);
    CHECK_EQ(idx.find(15, 15), -1);
    CHECK_EQ(idx.find(-165, -45), 1);
    CHECK_EQ(idx.find(9.999, 9.5), 0);

    // a dBASE table of two text fields, padded as Natural Earth pads them
    std::vector<u8> dbf(32, 0);
    dbf[0] = 3;
    dbf[4] = 2;                                   // two records
    auto field = [&](const char* name, u8 len) {
        std::vector<u8> f(32, 0);
        for (int i = 0; name[i]; ++i) f[static_cast<usize>(i)] = static_cast<u8>(name[i]);
        f[11] = 'C';
        f[16] = len;
        dbf.insert(dbf.end(), f.begin(), f.end());
    };
    field("CODE", 4);
    field("NAME", 12);
    dbf.push_back(0x0D);
    dbf[8] = static_cast<u8>(dbf.size());         // header length
    dbf[10] = 1 + 4 + 12;                          // record length
    for (const char* rec : {" FRA France      ", " ISL Ísland     "}) {
        const std::string r(rec);
        dbf.insert(dbf.end(), r.begin(), r.begin() + 17);
    }
    // "Ísland" is seven bytes in UTF-8: pad the record to its length
    dbf.resize(dbf[8] + 2 * 17, ' ');
    const baker::Table t(dbf);
    CHECK(t.error().empty());
    CHECK_EQ(t.rows(), usize{2});
    CHECK_EQ(t.get(0, "CODE"), std::string("FRA"));
    CHECK_EQ(t.get(0, "NAME"), std::string("France"));
    CHECK_EQ(t.get(1, "CODE"), std::string("ISL"));
    CHECK(!t.has("POP"));
}

TEST("baker", "licences: only sources marked cleared are used") {
    const std::string md = "| Dataset | Layer | Licence | Status | Notes |\n"
                           "| --- | --- | --- | --- | --- |\n"
                           "| NOAA ETOPO 2022 (15″) | elevation | CC0 | **cleared** | ok |\n"
                           "| CRUST1.0 | crust | none stated | **to verify** | mentions **cleared** later |\n";
    CHECK(baker::licence_cleared(md, "NOAA ETOPO 2022"));
    CHECK(!baker::licence_cleared(md, "CRUST1.0"));
    CHECK(!baker::licence_cleared(md, "Natural Earth"));
}

TEST("core", "text: accents folded for the built-in font") {
    CHECK_EQ(ascii_fold("Île-de-France"), std::string("Ile-de-France"));
    CHECK_EQ(ascii_fold("Łódzkie"), std::string("Lodzkie"));
    CHECK_EQ(ascii_fold("Entre Ríos"), std::string("Entre Rios"));
    CHECK_EQ(ascii_fold("Baden-Württemberg"), std::string("Baden-Wurttemberg"));
    CHECK_EQ(ascii_fold("Constanța"), std::string("Constanta"));
    CHECK_EQ(ascii_fold("Æbeltoft, Straße"), std::string("AEbeltoft, Strasse"));
    CHECK_EQ(ascii_fold("Hawaiʻi"), std::string("Hawai'i"));
    CHECK_EQ(ascii_fold("東京"), std::string("??"));
}

TEST("earth", "the anchor's format: a round trip, and damage refused") {
    // a small Earth at resolution 1 (842 cells)
    planet::Earth e;
    e.resolution = 1;
    e.notice = "test";
    e.sources = {{"s", "Source", "1", "s.zip", std::string(64, 'a'), "CC0", "credit"}};
    e.continents = {"", "Middle"};
    e.countries = {{"", "", 0}, {"AAA", "Aland", 1}, {"BBB", "Béland", 1}};
    e.regions = {{"", "", "", 0}, {"AAA-1", "North", "Province", 1}};
    e.plates = {{"", ""}, {"AA", "Aplate"}, {"BB", "Bplate"}};
    e.boundaries = {{}, {1, 2, planet::BoundaryKind::SpreadingRidge, 254, 0},
                    {2, 1, planet::BoundaryKind::Subduction, 712, 1803}};
    const usize n = static_cast<usize>(grid().cell_count(1));
    for (usize i = 0; i < n; ++i) {
        const i16 h = static_cast<i16>(static_cast<int>(i * 37 % 9000) - 6000);
        e.elevation.push_back(h);
        e.lowest.push_back(static_cast<i16>(h - static_cast<int>(i % 300)));
        e.highest.push_back(static_cast<i16>(h + static_cast<int>(i % 700)));
        e.land.push_back(h > 0 ? 1 : 0);
        e.country.push_back(h > 0 ? static_cast<u16>(1 + i % 2) : u16{0});
        e.region.push_back(h > 0 && i % 2 == 0 ? u16{1} : u16{0});
        e.latitude.push_back(static_cast<i8>(static_cast<int>(i % 181) - 90));
        e.rock.push_back(h > 0 ? static_cast<u8>((1 + i % 16) | (i % 5 == 0 ? planet::glim::kInferred : 0)) : u8{0});
        e.plate.push_back(static_cast<u8>(1 + i % 2));
        e.edge.push_back(static_cast<u16>(1 + i % 2));
        e.edge_km.push_back(static_cast<u16>(i * 13 % 4000));
        e.ridge.push_back(h < 0 ? u16{1} : u16{0});
        e.ridge_km.push_back(h < 0 ? static_cast<u16>(i * 7 % 3000) : u16{65535});
        e.island.push_back(i % 97 == 0 ? u8{1} : u8{0});
    }
    const std::vector<u8> bytes = planet::encode_earth(e);
    const planet::EarthLoad l = planet::decode_earth(bytes, grid());
    CHECK(l.error.empty());
    CHECK(l.earth.has_value());
    if (l.earth) {
        CHECK_EQ(l.earth->digest(), e.digest());
        CHECK(l.earth->elevation == e.elevation);
        CHECK(l.earth->lowest == e.lowest);
        CHECK(l.earth->highest == e.highest);
        CHECK(l.earth->country == e.country);
        CHECK(l.earth->region == e.region);
        CHECK(l.earth->latitude == e.latitude);
        CHECK(l.earth->rock == e.rock);
        CHECK(l.earth->plate == e.plate);
        CHECK(l.earth->edge == e.edge);
        CHECK(l.earth->edge_km == e.edge_km);
        CHECK(l.earth->ridge == e.ridge);
        CHECK(l.earth->ridge_km == e.ridge_km);
        CHECK(l.earth->island == e.island);
        CHECK_EQ(l.earth->countries[2].name, std::string("Béland"));
        CHECK_EQ(l.earth->plates[2].name, std::string("Bplate"));
        CHECK_EQ(l.earth->boundaries[2].age, i16{1803});
        CHECK(l.earth->boundaries[1].kind == planet::BoundaryKind::SpreadingRidge);
    }
    CHECK(planet::encode_earth(*l.earth) == bytes); // the same bytes again
    for (usize at : {usize{3}, usize{40}, bytes.size() / 2, bytes.size() - 3}) {
        std::vector<u8> bad = bytes;
        bad[at] ^= 0x01;
        CHECK(!planet::decode_earth(bad, grid()).earth.has_value());
    }
    std::vector<u8> cut(bytes.begin(), bytes.end() - 1);
    CHECK(!planet::decode_earth(cut, grid()).earth.has_value());
}

namespace {

const planet::EarthMap& earth() {
    static const planet::EarthMap m = [] {
        planet::EarthLoad l = planet::load_earth(std::string(UCBID_SOURCE_DIR) + "/data/earth.anchor", grid());
        if (!l.earth) {
            std::fprintf(stderr, "%s\n", l.error.c_str());
            std::abort();
        }
        return planet::EarthMap(grid(), std::move(*l.earth));
    }();
    return m;
}

double rad(double d) { return d * 3.14159265358979323846 / 180; }

// The anchor cell at a latitude and longitude, in degrees.
u32 at(double lat, double lng) {
    const auto i = earth().index_of(grid().cell_at({rad(lat), rad(lng)}, 9));
    CHECK(i.has_value());
    return i.value_or(0);
}

std::string country_at(double lat, double lng) {
    const planet::Earth& e = earth().data();
    return e.countries[e.country[at(lat, lng)]].code;
}

} // namespace

TEST("earth", "the anchor: its sources, tables and digest") {
    const planet::Earth& e = earth().data();
    CHECK_EQ(e.resolution, 5);
    CHECK_EQ(e.size(), usize{2016842});
    CHECK_EQ(e.sources.size(), usize{7}); // ETOPO, Natural Earth's three, GLiM, PB2002's two
    for (const planet::EarthSource& s : e.sources) {
        CHECK_EQ(s.sha256.size(), usize{64});
        CHECK(!s.licence.empty() && !s.credit.empty());
    }
    CHECK_EQ(e.continents.size(), usize{9});   // none, and Natural Earth's eight
    CHECK_EQ(e.countries.size(), usize{259});  // none, and 258
    CHECK_EQ(e.regions.size(), usize{4597});   // none, and 4,596
    // The anchor in data/ is the one DESIGN.md records; a new bake changes this on purpose.
    CHECK_EQ(e.digest(), u64{0x84dfe81dfd0ef3a0ull});
}

TEST("earth", "the anchor: the real Earth's places and extremes") {
    const planet::Earth& e = earth().data();
    CHECK_EQ(country_at(48.8566, 2.3522), std::string("FRA"));    // Paris
    CHECK_EQ(country_at(51.5074, -0.1278), std::string("GBR"));   // London
    CHECK_EQ(country_at(35.6762, 139.6503), std::string("JPN"));  // Tokyo
    CHECK_EQ(country_at(-15.7939, -47.8828), std::string("BRA")); // Brasília
    CHECK_EQ(country_at(-35.2809, 149.13), std::string("AUS"));   // Canberra
    CHECK_EQ(country_at(-1.2921, 36.8219), std::string("KEN"));   // Nairobi
    CHECK_EQ(country_at(-82.0, 60.0), std::string("ATA"));        // the Antarctic ice
    CHECK_EQ(e.country[at(0.0, -150.0)], u16{0});                 // the middle of the Pacific
    CHECK_EQ(e.land[at(0.0, -150.0)], u8{0});
    CHECK(e.elevation[at(0.0, -150.0)] < -3000);

    // a region and its country agree
    const u32 paris = at(48.8566, 2.3522);
    CHECK(e.region[paris] != 0);
    CHECK_EQ(e.regions[e.region[paris]].country, e.country[paris]);

    CHECK(e.highest[at(27.9881, 86.9250)] > 8000);  // Everest
    CHECK(e.lowest[at(11.35, 142.20)] < -10000);    // the Challenger Deep
    CHECK(e.lowest[at(31.50, 35.50)] < -400);       // the Dead Sea
    CHECK(e.elevation[at(-80.0, 0.0)] > 2000);      // the East Antarctic ice sheet

    usize land = 0;
    for (u8 l : e.land) land += l;
    const double share = static_cast<double>(land) / static_cast<double>(e.size());
    CHECK(share > 0.27 && share < 0.31); // a little under a third of the Earth's surface
}

TEST("earth", "sectors: one region within one resolution-3 cell each") {
    const planet::EarthMap& m = earth();
    const planet::Earth& e = m.data();
    std::set<std::pair<planet::CellId, u16>> seen;
    std::vector<u32> count(m.sectors().size(), 0);
    for (u32 i = 0; i < m.size(); ++i) {
        const planet::EarthMap::Sector& s = m.sectors()[m.sector_of(i)];
        CHECK_EQ(s.region, e.region[i]);
        CHECK_EQ(s.block, grid().parent(m.cell(i), 3));
        seen.insert({s.block, s.region});
        ++count[m.sector_of(i)];
    }
    CHECK_EQ(seen.size(), m.sectors().size()); // no pair split into two sectors
    for (usize k = 0; k < count.size(); ++k) CHECK_EQ(count[k], m.sectors()[k].cells);
    // from any resolution to the anchor cell
    const planet::CellId fine = grid().cell_at({rad(48.8566), rad(2.3522)}, 9);
    CHECK_EQ(m.cell(*m.index_of(fine)), grid().parent(fine, 5));
    const planet::CellId coarse = grid().parent(fine, 2);
    CHECK_EQ(m.cell(*m.index_of(coarse)), grid().centre_child(coarse, 5));
}

TEST("earth", "the look: coarse cells average the anchor cells beneath them") {
    const planet::EarthMap& m = earth();
    const planet::Earth& e = m.data();
    const view::EarthLook look(m);
    // a coast, a mountain range and an ocean: each one's resolution-1 to 4 ancestors, against the mean
    // of their anchor cells worked out directly
    for (const auto& [lat, lng] : {std::pair{48.8566, 2.3522}, std::pair{27.9881, 86.9250}, std::pair{0.0, -150.0}}) {
        const planet::CellId fine = grid().cell_at({rad(lat), rad(lng)}, 5);
        for (int r = 1; r <= 4; ++r) {
            const planet::CellId c = grid().parent(fine, r);
            double sum = 0, land = 0, n = 0;
            for (planet::CellId k : grid().children(c, 5)) {
                const u32 i = *m.index_of(k);
                sum += e.elevation[i];
                land += e.land[i];
                n += 1;
            }
            const view::EarthLook::Ground g = look.ground(c);
            CHECK(std::fabs(g.elevation - sum / n) < 0.5);
            CHECK(std::fabs(g.land - land / n) < 1e-4);
        }
    }
    // and the anchor's own cells give their own values
    const u32 everest = at(27.9881, 86.9250);
    CHECK_EQ(look.ground(m.cell(everest)).elevation, static_cast<float>(e.elevation[everest]));
}

// ---------------------------------------------------------------- step 5: the geology

TEST("baker", "JSON: objects, arrays, numbers, escapes; damage refused") {
    const std::string text = R"({"type": "FeatureCollection", "n": -1.5e2, "ok": true, "none": null,
        "name": "Café \"A\"\n", "list": [1, [2, 3], {"k": "v"}], "pair": "🌍"})";
    const auto j = baker::Json::parse(std::span<const u8>(reinterpret_cast<const u8*>(text.data()), text.size()));
    CHECK(j.has_value());
    if (j) {
        CHECK_EQ((*j)["type"].string(), std::string("FeatureCollection"));
        CHECK_EQ((*j)["n"].number(), -150.0);
        CHECK((*j)["ok"].boolean());
        CHECK((*j)["none"].is_null());
        CHECK((*j)["missing"].is_null());
        CHECK_EQ((*j)["name"].string(), std::string("Caf\xC3\xA9 \"A\"\n"));
        CHECK_EQ((*j)["list"].size(), usize{3});
        CHECK_EQ((*j)["list"][1][1].number(), 3.0);
        CHECK_EQ((*j)["list"][2]["k"].string(), std::string("v"));
        CHECK_EQ((*j)["pair"].string(), std::string("\xF0\x9F\x8C\x8D")); // a surrogate pair, the globe emoji
    }
    for (const char* bad : {"{\"a\": }", "[1, 2", "{\"a\" 1}", "\"open", "[1] 2", "tru"}) {
        const std::string b = bad;
        std::string why;
        CHECK(!baker::Json::parse(std::span<const u8>(reinterpret_cast<const u8*>(b.data()), b.size()), &why));
        CHECK(!why.empty());
    }
}

TEST("baker", "ASCII grids: the header, pixels by place, wrapping in longitude") {
    const std::string text = "ncols 4\nnrows 2\nxllcorner -180\nyllcorner -90\ncellsize 90\nNODATA_value -9999\n"
                             "1 2 3 4\n5 -9999 7 8\n";
    const baker::AsciiGrid g = baker::read_ascii_grid(std::span<const u8>(reinterpret_cast<const u8*>(text.data()), text.size()));
    CHECK(g.error.empty());
    CHECK_EQ(g.at(-170, 45), 1);  // the north-west pixel: rows run from the north
    CHECK_EQ(g.at(100, 10), 4);
    CHECK_EQ(g.at(-45, -45), -9999);
    CHECK_EQ(g.at(170, -1), 8);
    CHECK_EQ(g.pixel(4, 0), 1);   // past the east edge, round to the west
    CHECK_EQ(g.pixel(-1, 1), 8);
    CHECK_EQ(g.pixel(0, 2), -9999); // past the pole
    const std::string short_text = "ncols 4\nnrows 2\nxllcorner 0\nyllcorner 0\ncellsize 1\nNODATA_value -1\n1 2 3\n";
    CHECK(!baker::read_ascii_grid(std::span<const u8>(reinterpret_cast<const u8*>(short_text.data()), short_text.size()))
               .error.empty());
}

namespace {

constexpr const char* kGeologyGolden = "0x305b70e2e62df19e"; // recorded 9 December 2026 (Linux, GCC 13)

std::string plate_at(double lat, double lng) {
    const planet::Earth& e = earth().data();
    return e.plates[e.plate[at(lat, lng)]].code;
}

const gen::Geology& geology() {
    static const gen::Geology g(earth(), Seed{0x5EED});
    return g;
}

gen::Column column_at(double lat, double lng) { return geology().column(at(lat, lng)); }

} // namespace

TEST("earth", "the anchor's geology: GLiM's rock, PB2002's plates, boundaries and ridges") {
    const planet::Earth& e = earth().data();
    CHECK_EQ(e.plates.size(), usize{53});        // none, and PB2002's 52
    CHECK_EQ(e.boundaries.size(), usize{5825});  // none, and 5,824 steps
    CHECK_EQ(plate_at(48.8566, 2.3522), std::string("EU"));   // Paris
    CHECK_EQ(plate_at(-33.87, 151.21), std::string("AU"));    // Sydney
    CHECK_EQ(plate_at(-23.55, -46.63), std::string("SA"));    // São Paulo
    CHECK_EQ(plate_at(0.0, -150.0), std::string("PA"));       // the middle of the Pacific
    CHECK_EQ(plate_at(-82.0, 60.0), std::string("AN"));       // Antarctica
    for (u8 p : e.plate) CHECK(p != 0); // every cell on a plate

    // rock: the land has it, the sea has none (its sea floor is modelled), and the ice is GLiM's
    CHECK(e.rock[at(48.8566, 2.3522)] != 0);
    CHECK_EQ(e.rock[at(0.0, -150.0)], u8{0});
    CHECK_EQ(e.rock[at(-78.5, 106.8)] & planet::glim::kClassMask, planet::glim::IceAndGlaciers); // Vostok
    usize land = 0, with_rock = 0;
    for (usize i = 0; i < e.size(); ++i) {
        land += e.land[i];
        with_rock += e.land[i] && e.rock[i];
        if (!e.land[i]) CHECK_EQ(e.rock[i], u8{0});
    }
    CHECK(with_rock * 1000 > land * 999); // all but a few coastal specks

    // the Mid-Atlantic Ridge, and the sea floor's age away from it
    const u32 ridge = at(30.0, -42.0);
    CHECK(e.ridge_km[ridge] < 60);
    CHECK(e.boundaries[e.ridge[ridge]].kind == planet::BoundaryKind::SpreadingRidge);
    CHECK(e.ridge_km[at(30.0, -60.0)] > 1000 && e.ridge_km[at(30.0, -60.0)] < 2500);
    CHECK_EQ(e.ridge_km[at(48.8566, 2.3522)], u16{65535}); // not reached through the land
    // Hawaii is an island of oceanic crust; Britain is not
    CHECK_EQ(e.island[at(19.6, -155.5)], u8{1});
    CHECK_EQ(e.island[at(52.5, -1.5)], u8{0});
}

TEST("earth", "columns: whole, ordered, warming with depth, the buildable level at 70 C") {
    const planet::EarthMap& m = earth();
    for (u32 i = 0; i < m.size(); i += 997) {
        const gen::Column c = geology().column(i);
        const gen::Summary sum = geology().summary(i);
        CHECK(!c.layers.empty());
        if (c.layers.empty()) continue;
        CHECK_EQ(c.layers.front().top, 0);
        for (usize k = 1; k < c.layers.size(); ++k) {
            CHECK_EQ(c.layers[k].top, c.layers[k - 1].bottom);
            CHECK(c.layers[k].bottom > c.layers[k].top);
        }
        CHECK(c.layers.back().rock == gen::Rock::Peridotite);
        CHECK_EQ(c.layers.back().top, c.crust_m);
        CHECK(c.crust == sum.crust);
        CHECK_EQ(c.heat_flow, sum.heat_flow);
        CHECK_EQ(c.age_myr10, sum.age_myr10);
        CHECK_EQ(c.profile_mc.size(), static_cast<usize>((c.bottom_m() + gen::kProfileStep - 1) / gen::kProfileStep + 1));
        const i32 ice = c.layers.front().rock == gen::Rock::Ice ? c.layers.front().bottom : 0;
        for (usize k = 1; k < c.profile_mc.size(); ++k)
            if (static_cast<i32>(k) * gen::kProfileStep > ice) CHECK(c.profile_mc[k] >= c.profile_mc[k - 1]);
        CHECK(c.buildable_m > 0 && c.buildable_m <= c.bottom_m());
        if (c.buildable_m < c.bottom_m()) CHECK(std::abs(c.temperature_mc(c.buildable_m) - gen::kBuildableC * 1000) < 2500);
        CHECK(c.heat_flow >= 25 && c.heat_flow <= 300);
    }
}

TEST("earth", "columns: the real Earth's crust, heat and sea floor, near the published values") {
    // the crust: thick under Tibet, ordinary under Paris, thin under the ocean
    CHECK(column_at(32.0, 88.0).crust_m > 55000);
    const gen::Column paris = column_at(48.8566, 2.3522);
    CHECK(paris.crust == gen::Crust::Continental && paris.crust_m > 25000 && paris.crust_m < 45000);
    const gen::Column pacific = column_at(0.0, -150.0);
    CHECK(pacific.crust == gen::Crust::Oceanic && pacific.crust_m > 4500 && pacific.crust_m < 9000);
    // the sea floor's age: young at the ridge, about 120 million years off Bermuda (Müller et al. 2008
    // give 110 to 130)
    CHECK(column_at(30.0, -42.0).age_myr10 < 50);
    const i32 bermuda = column_at(30.0, -60.0).age_myr10;
    CHECK(bermuda > 950 && bermuda < 1500);
    // heat: Iceland hot, the Canadian Shield cool, the deep Atlantic between
    CHECK(column_at(64.1, -21.9).heat_flow > 120);
    CHECK(column_at(58.0, -95.0).heat_flow < 50);
    // the buildable level: a few kilometres under Paris (its Dogger aquifer is about 70 C at 1.7 to 2 km),
    // less than one in Iceland
    CHECK(paris.buildable_m > 1500 && paris.buildable_m < 4000);
    CHECK(column_at(64.1, -21.9).buildable_m < 1000);
    // under the Antarctic ice: the ice first, and the rock beneath it generated
    const gen::Column vostok = column_at(-78.5, 106.8);
    CHECK(vostok.layers.front().rock == gen::Rock::Ice && vostok.layers.front().bottom > 1500);

    // the world over: the heat flow's means near the published ones (Davies 2013: about 67 mW/m² on the
    // continents and 105 in the oceans, where hydrothermal circulation is corrected for)
    double cont = 0, ocean = 0, nc = 0, no = 0;
    const planet::Earth& e = earth().data();
    for (u32 i = 0; i < e.size(); i += 7) {
        const gen::Summary s = geology().summary(i);
        if (s.crust == gen::Crust::Oceanic && !e.land[i]) ocean += s.heat_flow, no += 1;
        else if (e.land[i]) cont += s.heat_flow, nc += 1;
    }
    CHECK(cont / nc > 45 && cont / nc < 75);
    CHECK(ocean / no > 70 && ocean / no < 120);
}

TEST("determinism", "geology: the same seed draws the same columns; another seed others") {
    Hasher h;
    const gen::Geology other(earth(), Seed{0x5EED + 1});
    usize differ = 0;
    for (u32 i = 0; i < earth().size(); i += 4999) {
        const gen::Column c = geology().column(i);
        h.add(static_cast<i64>(c.crust_m)).add(static_cast<i64>(c.heat_flow)).add(static_cast<i64>(c.buildable_m));
        for (const gen::Layer& l : c.layers)
            h.add(static_cast<i64>(l.top)).add(static_cast<i64>(l.bottom)).add(u64{static_cast<u8>(l.rock)})
                .add(u64{static_cast<u8>(l.provenance)});
        for (i32 t : c.profile_mc) h.add(static_cast<i64>(t));
        const gen::Column d = other.column(i);
        differ += d.crust_m != c.crust_m || d.layers.size() != c.layers.size();
    }
    // Whole-number arithmetic only: every system draws these same columns. A change to the generator
    // changes this on purpose.
    CHECK_EQ(hex_u64(h.digest()), std::string(kGeologyGolden));
    CHECK(differ > 0);
}

// ---------------------------------------------------------------- the First Centre's pit (step 6)

namespace {

// A column of one rock, as deep as asked: for checking the pit's arithmetic against §6's figures.
gen::Column solid_column(gen::Rock rock, i32 depth_m) {
    gen::Column c;
    c.layers.push_back({0, depth_m, rock, gen::Provenance::Generated});
    return c;
}

} // namespace

TEST("pit", "a 5 km pit with a 45 degree wall holds what section 6 says") {
    // §6: about 15 km³ at 200 m deep, 36 at 500 m, 64 at 1 km; at 2.7 t/m³, 41, 96 and 170 billion tonnes
    struct Case {
        i32 depth;
        double km3, gt;
    };
    for (const Case& k : {Case{200, 15.1, 40.7}, Case{500, 35.5, 95.8}, Case{1000, 63.9, 172.5}}) {
        const gen::Column rock = solid_column(gen::Rock::Diorite, 5000); // 2,800 kg/m³
        gen::PitSettings s;
        s.depth_m = k.depth;
        const gen::PitDesign pit = gen::design_pit(rock, s);
        CHECK_EQ(pit.depth_dm, k.depth * 10);
        const double km3 = static_cast<double>(pit.volume_m3) / 1e9;
        // the benches' crests lie on the 45° line, and their steeper faces cut a little behind it, so the
        // stepped wall holds a little more than the straight cone; within 2%
        CHECK(km3 > k.km3 * 0.98 && km3 < k.km3 * 1.02);
        const double gt = static_cast<double>(pit.tonnes) / 1e9;
        CHECK(gt > k.gt * 2.8 / 2.7 * 0.98 && gt < k.gt * 2.8 / 2.7 * 1.02);
    }
}

TEST("pit", "benches follow the rock: steep and high in strong rock, low and plain in soft ground") {
    gen::Column c;
    c.layers.push_back({0, 3, gen::Rock::Soil, gen::Provenance::Generated});
    c.layers.push_back({3, 103, gen::Rock::Sandstone, gen::Provenance::Generated});
    c.layers.push_back({103, 3000, gen::Rock::Granite, gen::Provenance::Measured});
    const gen::PitDesign pit = gen::design_pit(c);
    CHECK_EQ(pit.depth_dm, 5000);
    CHECK(pit.benches.front().rock == gen::Rock::Soil);
    CHECK_EQ(pit.benches.front().face_deg, 35);
    CHECK_EQ(pit.benches.front().berm_dm, 0); // soft ground: no berm
    i32 z = 0, r = 50000;
    for (usize i = 0; i < pit.benches.size(); ++i) {
        const gen::Bench& b = pit.benches[i];
        CHECK_EQ(b.top_dm, z); // touching, from the rim down
        CHECK_EQ(b.crest_dm, r);
        CHECK(b.bottom_dm > b.top_dm && b.toe_dm < b.crest_dm && b.berm_dm >= 0);
        if (b.rock == gen::Rock::Granite) {
            CHECK_EQ(b.face_deg, 75);
            CHECK(b.bottom_dm - b.top_dm <= 150);
            if (b.bottom_dm - b.top_dm == 150 && i + 1 < pit.benches.size()) {
                CHECK(b.crest_dm - b.toe_dm == 40); // 4.0 m run: 15 / tan 75°
                CHECK(b.berm_dm == 109 || b.berm_dm == 110); // and the berm makes it 45° overall
            }
        }
        if (b.rock == gen::Rock::Sandstone) CHECK_EQ(b.face_deg, 55);
        z = b.bottom_dm;
        r = b.toe_dm - b.berm_dm;
    }
    CHECK_EQ(pit.benches.back().berm_dm, 0); // none at the floor's edge
    CHECK_EQ(pit.floor_radius_dm, r);
    // overall about 45°: 500 m down, about 500 m in (a little more for the soil's gentler slope)
    CHECK(50000 - pit.floor_radius_dm > 4950 && 50000 - pit.floor_radius_dm < 5150);
}

TEST("pit", "the volume, the tonnes and the depth agree, dug down bench by bench") {
    const gen::Column rock = solid_column(gen::Rock::Granite, 3000);
    const gen::PitDesign pit = gen::design_pit(rock);
    i64 last = -1;
    for (i32 d = 0; d <= pit.depth_dm; d += 37) {
        const i64 t = gen::tonnes_to(pit, rock, d);
        CHECK(t >= last);
        last = t;
        const i32 back = gen::depth_for_tonnes(pit, rock, t);
        CHECK(back >= d - 1 && back <= d); // the deepest decimetre with no more than these tonnes
        CHECK(gen::depth_for_tonnes(pit, rock, t) <= pit.depth_dm);
    }
    CHECK_EQ(gen::tonnes_to(pit, rock, pit.depth_dm), pit.tonnes);
    CHECK_EQ(gen::depth_for_tonnes(pit, rock, pit.tonnes + 1), pit.depth_dm);
    // the volume between two depths adds up
    const i64 whole = gen::volume_between_m3(pit, 0, pit.depth_dm);
    const i64 parts = gen::volume_between_m3(pit, 0, 1234) + gen::volume_between_m3(pit, 1234, pit.depth_dm);
    CHECK(std::llabs(whole - parts) <= whole / 1'000'000); // the split face's radius, to the decimetre
}

TEST("pit", "the dug ground: the profile and the depth across the pit") {
    const gen::Column rock = solid_column(gen::Rock::Granite, 3000);
    const gen::PitDesign pit = gen::design_pit(rock);
    CHECK(gen::pit_profile(pit, 0).empty());
    const i32 dug = 1234; // part way down a face
    const auto prof = gen::pit_profile(pit, dug);
    CHECK(prof.size() > 2);
    CHECK_EQ(prof.front().radius_dm, 50000);
    CHECK_EQ(prof.front().depth_dm, 0);
    CHECK_EQ(prof.back().depth_dm, dug);
    for (usize i = 1; i < prof.size(); ++i) {
        CHECK(prof[i].radius_dm <= prof[i - 1].radius_dm);
        CHECK(prof[i].depth_dm >= prof[i - 1].depth_dm);
    }
    CHECK_EQ(gen::dug_depth_at_dm(pit, dug, 50001), 0);
    CHECK_EQ(gen::dug_depth_at_dm(pit, dug, 0), dug);
    CHECK_EQ(gen::dug_depth_at_dm(pit, dug, prof.back().radius_dm - 1), dug);
    for (const gen::ProfilePoint& p : prof) {
        const i32 d = gen::dug_depth_at_dm(pit, dug, p.radius_dm);
        CHECK(std::abs(d - p.depth_dm) <= 150); // at a berm's edge: its level or the face's
    }
    i32 prev = -1;
    for (i64 r = 50000; r >= 0; r -= 97) {
        const i32 d = gen::dug_depth_at_dm(pit, dug, r);
        CHECK(d >= prev && d <= dug);
        prev = d;
    }
}

TEST("pit", "the spoil: every tonne has a use or a place, and it swells") {
    gen::Column c;
    c.layers.push_back({0, 2, gen::Rock::Soil, gen::Provenance::Generated});
    c.layers.push_back({2, 60, gen::Rock::Limestone, gen::Provenance::Generated});
    c.layers.push_back({60, 3000, gen::Rock::Granite, gen::Provenance::Measured});
    const gen::PitDesign pit = gen::design_pit(c);
    const gen::Spoil s = gen::pit_spoil(pit, c, pit.depth_dm);
    CHECK(std::llabs(s.total_tonnes() - pit.tonnes) <= 3); // one rounding per layer
    CHECK(s.tonnes[static_cast<usize>(gen::SpoilUse::Topsoil)] > 0);
    CHECK(s.tonnes[static_cast<usize>(gen::SpoilUse::CementRock)] > 0);
    CHECK(s.tonnes[static_cast<usize>(gen::SpoilUse::Aggregate)] > s.total_tonnes() / 2);
    CHECK(std::llabs(s.bank_m3 - pit.volume_m3) <= 3);
    CHECK(s.loose_m3 > s.bank_m3 * 3 / 2 && s.loose_m3 < s.bank_m3 * 17 / 10);
    const gen::Spoil half = gen::pit_spoil(pit, c, pit.depth_dm / 2);
    CHECK(half.total_tonnes() > s.total_tonnes() / 2); // the upper half of the pit is the wider
    CHECK(half.total_tonnes() < s.total_tonnes() * 6 / 10);
}

TEST("pit", "the First Centre: Kymenlaakso, Finland, in the Fennoscandian Shield's granite") {
    const auto fc = gen::first_centre(geology(), grid());
    CHECK(fc.has_value());
    if (!fc) return;
    // the block cell pinned in pit.hpp is the one at §6.1's 60.876° N, 26.416° E
    CHECK_EQ(fc->cell, grid().cell_at({rad(60.876), rad(26.416)}, 9));
    CHECK_EQ(country_at(60.876, 26.416), std::string("FIN"));
    const planet::Earth& e = earth().data();
    CHECK_EQ(e.regions[e.region[fc->anchor_index]].name, std::string("Kymenlaakso"));
    // hard crystalline rock at the surface, cool enough to build kilometres down
    const gen::Layer* first = nullptr;
    for (const gen::Layer& l : fc->column.layers)
        if (l.rock != gen::Rock::Soil) {
            first = &l;
            break;
        }
    CHECK(first != nullptr);
    if (first) CHECK(gen::rock_info(first->rock).strength >= 150);
    CHECK(fc->column.buildable_m > 2000);
    CHECK_EQ(fc->design.depth_dm, 5000);
    const double gt = static_cast<double>(fc->design.tonnes) / 1e9;
    CHECK(gt > 85 && gt < 105); // §6: about 96 billion tonnes at 500 m
    // the shield's rock mass (the night's N8, N9): good rock, its halls as wide as the Gjøvik hall
    const gen::RockMass m = gen::rock_mass_at(fc->column, geology().seeds(fc->anchor_index).cell, 300);
    CHECK(m.rock_mass && m.rmr_class <= 2);
    CHECK(gen::design_support(m, gen::Opening::Hall, 300, 200).feasible);
}

TEST("pit", "the game: G flies to the First Centre, N shows the plan, the cut-away goes through it") {
    ui::Settings settings;
    ui::Bindings bindings;
    ui::Interface ui(settings, bindings);
    ui.set_grid(&grid());
    ui.set_earth(&earth());
    ui.set_geology(&geology());
    record::Session session(Seed{0x5EED}, 16);
    ui.set_session(&session);
    ui.show(ui::Interface::Screen::Game);
    ui::UiContext ctx;
    ui::DrawList dl;
    ui::UiRequests req;
    ui::UiInput in;
    in.real_ms = 16;
    auto frame = [&] {
        dl.clear();
        ui.frame(in, ctx, 1920, 1080, dl, req);
        in.pressed.clear();
    };
    frame();
    CHECK(ui.first_centre() != nullptr);
    CHECK(ui.scene().pit != nullptr);
    CHECK(ui.scene().pit->rings.empty()); // nothing dug at the start
    in.pressed = {"G"};
    frame();
    for (int i = 0; i < 150; ++i) frame();
    const planet::LatLng site = grid().centre_latlng(ui.first_centre()->cell);
    CHECK(std::fabs(ui.camera().lat - site.lat) < 1e-6);
    CHECK(ui.camera().height_km < 20);
    // the plan: the pit as designed, dug to the floor
    in.pressed = {"N"};
    frame();
    frame();
    CHECK(!ui.scene().pit->rings.empty());
    CHECK_EQ(ui.pit_dug_dm(), ui.first_centre()->design.depth_dm);
    // the cut-away, with nothing selected, goes through the First Centre while its panel is open
    in.pressed = {"C"};
    frame();
    CHECK(ui.cut_away());
    bool through = false;
    for (const ui::DrawCmd& c : dl.commands())
        if (c.kind == ui::DrawCmd::Kind::Text && c.text.find("the First Centre's pit") != std::string::npos) through = true;
    CHECK(through);
    // Esc: the cut-away first, then the panel, then the menu
    in.pressed = {"Escape"};
    frame();
    CHECK(!ui.cut_away());
    in.pressed = {"Escape"};
    frame();
    CHECK(ui.screen() == ui::Interface::Screen::Game);
    in.pressed = {"Escape"};
    frame();
    CHECK(ui.screen() == ui::Interface::Screen::MainMenu);
}

TEST("pit", "the AI's figures for a draft: the design's tonnes, a table every 100 m, the walls' rock") {
    const auto fc = gen::first_centre(geology(), grid());
    CHECK(fc.has_value());
    if (!fc) return;
    civic::PitDraft draft;
    const civic::PitFacts f = gen::pit_facts(fc->column, draft);
    CHECK_EQ(f.tonnes, fc->design.tonnes);
    CHECK_EQ(f.volume_m3, fc->design.volume_m3);
    CHECK_EQ(f.useful_t + f.placed_t, f.tonnes);
    CHECK(f.loose_m3 > f.volume_m3);
    CHECK_EQ(f.tonnes_by_100m.size(), usize{10}); // down to 1,000 m, for the counter-proposals
    CHECK_EQ(f.tonnes_by_100m[4], f.tonnes);
    for (usize i = 1; i < f.tonnes_by_100m.size(); ++i) CHECK(f.tonnes_by_100m[i] > f.tonnes_by_100m[i - 1]);
    CHECK_EQ(f.strength_mpa, 200); // granite all the way down
    CHECK_EQ(f.knowledge, u8{0});  // measured
    CHECK_EQ(f.buildable_m, fc->column.buildable_m);
    // a deeper draft: the same table, further
    civic::PitDraft deep = draft;
    deep.depth_m = 1500;
    const civic::PitFacts g = gen::pit_facts(fc->column, deep);
    CHECK_EQ(g.tonnes_by_100m.size(), usize{15});
    CHECK_EQ(g.tonnes_by_100m[4], f.tonnes);
    CHECK_EQ(g.tonnes, g.tonnes_by_100m[14]);
    CHECK_EQ(civic::tonnes_to_depth(g, 1500), g.tonnes);
}

TEST("pit", "the game: the draft put to the committees, the card, waiting, the pit dug") {
    ui::Settings settings;
    ui::Bindings bindings;
    ui::Interface ui(settings, bindings);
    ui.set_grid(&grid());
    ui.set_earth(&earth());
    ui.set_geology(&geology());
    record::Session session(Seed{0x5EED}, 16);
    ui.set_session(&session);
    ui.show(ui::Interface::Screen::Game);
    ui::UiContext ctx;
    ui::DrawList dl;
    ui::UiRequests req;
    ui::UiInput in;
    in.real_ms = 16;
    auto frame = [&] {
        dl.clear();
        ui.frame(in, ctx, 1920, 1080, dl, req);
        in.pressed.clear();
        in.left_click = false;
        in.mouse_moved = false;
    };
    auto shown = [&](const std::string& part) -> const ui::DrawCmd* {
        for (const ui::DrawCmd& c : dl.commands())
            if (c.kind == ui::DrawCmd::Kind::Text && c.text.find(part) != std::string::npos) return &c;
        return nullptr;
    };
    // click a control by the start of its label, as drawn last frame
    auto click = [&](const std::string& label) {
        const ui::DrawCmd* c = nullptr;
        for (const ui::DrawCmd& x : dl.commands())
            if (x.kind == ui::DrawCmd::Kind::Text && (x.text == label || x.text.rfind(label + " (", 0) == 0)) c = &x; // the last: panels are drawn over the rest
        CHECK(c != nullptr);
        if (!c) return;
        in.mouse_x = c->rect.x + 2;
        in.mouse_y = c->rect.y + 2;
        in.mouse_moved = true;
        in.left_click = true;
        in.pressed = {"MouseLeft"};
        frame();
        frame(); // the button released
    };
    frame();
    in.pressed = {"G"};
    frame();
    // the opening debate: where the First Centre starts (the easy site, shown first)
    CHECK(shown("Where the First Centre starts") != nullptr);
    // and the horizon (step 13): a billion years, logged before the site
    CHECK(shown("The horizon") != nullptr);
    click("1 billion");
    CHECK(shown("oxygen-rich air ends") != nullptr);
    click("Start here");
    CHECK(session.world().site_chosen());
    CHECK_EQ(int{session.world().site_index()}, int{civic::kDefaultSite});
    CHECK(session.log().entries.back().verb == record::Verb::Site);
    CHECK(session.log().entries.size() >= 2 && session.log().entries[session.log().entries.size() - 2].verb == record::Verb::Horizon);
    CHECK_EQ(session.world().horizon(), kYear * 1'000'000'000);
    CHECK(shown("Where the First Centre starts") == nullptr);
    // no proposals yet: P shows an empty card
    in.pressed = {"P"};
    frame();
    CHECK(shown("No proposals yet") != nullptr);
    in.pressed = {"P"};
    frame();
    CHECK(shown("No proposals yet") == nullptr);
    // the draft: 300 m, at 3 billion t a year
    click("300 m");
    click("3");
    frame();
    CHECK(shown("Put it to the committees") != nullptr);
    click("Put it to the committees");
    CHECK(session.world().open_proposal() != nullptr);
    CHECK(session.log().entries.back().verb == record::Verb::Propose);
    if (!session.world().proposal(1)) return;
    const civic::Proposal& p = *session.world().proposal(1);
    CHECK_EQ(p.draft.depth_m, 300);
    CHECK_EQ(p.draft.pace_tpy, i64{3'000'000'000});
    CHECK(shown("Proposal 1: the First Centre's pit") != nullptr); // the card opened
    CHECK(shown("In assessment") != nullptr);
    CHECK(ui.selected() == planet::kNoCell); // the clicks on the panels never reached the globe
    // wait for the teams, then for the decision, then the first blast
    for (const char* wait : {"Wait for the teams", "Wait for the decision", "Wait for the first blast"}) {
        click(wait);
        for (int i = 0; i < 200 && session.jumping(); ++i) frame();
        frame();
    }
    CHECK(session.world().proposal(1)->stage == civic::Stage::Construction);
    CHECK(shown("Under construction") != nullptr);
    CHECK(shown("Excavation") != nullptr);
    CHECK(shown("Shallow First (standing") != nullptr);
    // a year on: dug at the pace, and drawn
    session.start_jump(kYear);
    for (int i = 0; i < 200 && session.jumping(); ++i) frame();
    frame();
    CHECK_EQ(session.world().pit_tonnes(), i64{3'000'000'000});
    CHECK(ui.pit_dug_dm() > 0);
    // Esc closes the card before anything else
    in.pressed = {"Escape"};
    frame();
    CHECK(shown("Proposal 1: the First Centre's pit") == nullptr);
    CHECK(ui.screen() == ui::Interface::Screen::Game);
}

TEST("earth", "the OLAP grid's default orientation: 13 of the 26 stations on land, where §6.1 has them") {
    const olap::Layout layout;
    const planet::Earth& e = earth().data();
    int land = 0;
    std::vector<std::string> where;
    for (usize s = 0; s < olap::stations().size(); ++s) {
        const LatLngNd ll = layout.station_at(s);
        const u32 i = at(static_cast<double>(ll.lat) / 1e9, static_cast<double>(ll.lng) / 1e9);
        if (!e.land[i]) continue;
        ++land;
        where.push_back(e.countries[e.country[i]].code + "/" + e.regions[e.region[i]].name);
    }
    CHECK_EQ(land, olap::GridFacts::kLandStationsDefault);
    const std::set<std::string> want{"FIN/Kymenlaakso", "MEX/Jalisco",          "RUS/Sakha (Yakutia)", "MRT/Hodh ech Chargui",
                                     "OMN/Ash Sharqiyah South", "CAN/Québec", "IDN/Kalimantan Timur", "ZAF/Free State",
                                     "BRA/Amazonas", "AUS/South Australia",   "CHN/Xizang",          "USA/Alaska",
                                     "CAF/Haut-Mbomou"};
    CHECK(std::set<std::string>(where.begin(), where.end()) == want);
}

TEST("earth", "a ring line's track over the real Earth: its ground, its level, its land and sea") {
    const u8 home = civic::site_station(civic::kDefaultSite);
    int lines = 0;
    for (usize a = 0; a < olap::arcs().size(); ++a) {
        const olap::Arc& arc = olap::arcs()[a];
        if (arc.from != home && arc.to != home) continue;
        ++lines;
        const gen::Track t = gen::track_for(static_cast<u8>(a), home, earth(), civic::grid_layout());
        const civic::LineFacts& f = t.facts;
        CHECK_EQ(f.from, home);
        CHECK_EQ(f.length_m, olap::arc_length_m(arc.angle_nd));
        CHECK_EQ(f.land_m + f.sea_m, f.length_m);
        CHECK(f.longest_sea_m <= f.sea_m);
        CHECK(f.grade_pm <= civic::kLineGradePm);
        CHECK_EQ(t.points.front().along_m, i64{0});
        CHECK_EQ(t.points.back().along_m, f.length_m);
        for (const gen::TrackPoint& p : t.points) CHECK(p.level_m <= p.ground_m - civic::kLineCoverM);
        CHECK(t.points.front().land); // Kymenlaakso
        CHECK_EQ(static_cast<usize>(f.stops), t.stops_m.size());
        // its figures, through the log's text and back
        civic::LineFacts back;
        CHECK(civic::line_from_text(civic::line_to_text(f), back));
        CHECK(back == f);
        // bored from the other end, the same line
        const gen::Track r = gen::track_for(static_cast<u8>(a), f.to, earth(), civic::grid_layout());
        CHECK_EQ(r.facts.length_m, f.length_m);
        CHECK(std::llabs(r.facts.land_m - f.land_m) <= 2 * gen::kTrackStepM);
        CHECK_EQ(r.facts.deepest_m, f.deepest_m);
        CHECK_EQ(r.facts.highest_m, f.highest_m);
    }
    CHECK_EQ(lines, 8); // a quad-station: four rings through it, eight ways out
    // to Xizang it is under land all the way, and climbs under the Tibetan plateau
    const usize tibet = olap::arc_between(home, civic::site_station(civic::site_by_id("xizang")));
    CHECK(tibet < olap::arcs().size());
    const gen::Track x = gen::track_for(static_cast<u8>(tibet), home, earth(), civic::grid_layout());
    CHECK_EQ(x.facts.sea_m, i64{0});
    CHECK(x.facts.highest_m > 4000);
    CHECK(x.facts.stops > 50);
    CHECK(civic::line_work(x.facts).build_time < 6 * kYear);
}
