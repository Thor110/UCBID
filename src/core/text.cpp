#include "core/text.hpp"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace {
// Paths are UTF-8 everywhere in UCBID (SDL gives them so); this makes that explicit on Windows too.
std::filesystem::path utf8_path(const std::string& s) {
    return std::filesystem::path(std::u8string(reinterpret_cast<const char8_t*>(s.data()), s.size()));
}
} // namespace

namespace ucbid {

std::string_view trim(std::string_view s) {
    while (!s.empty() && (s.front() == ' ' || s.front() == '\t' || s.front() == '\r' || s.front() == '\n'))
        s.remove_prefix(1);
    while (!s.empty() && (s.back() == ' ' || s.back() == '\t' || s.back() == '\r' || s.back() == '\n'))
        s.remove_suffix(1);
    return s;
}

std::vector<std::string_view> split(std::string_view s, char sep) {
    std::vector<std::string_view> out;
    usize start = 0;
    for (usize i = 0; i <= s.size(); ++i) {
        if (i == s.size() || s[i] == sep) {
            out.push_back(s.substr(start, i - start));
            start = i + 1;
        }
    }
    return out;
}

std::vector<std::string_view> split_lines(std::string_view s) {
    auto lines = split(s, '\n');
    for (auto& l : lines)
        if (!l.empty() && l.back() == '\r') l.remove_suffix(1);
    if (!lines.empty() && lines.back().empty()) lines.pop_back();
    return lines;
}

std::vector<std::string_view> split_words(std::string_view s) {
    std::vector<std::string_view> out;
    usize i = 0;
    while (i < s.size()) {
        while (i < s.size() && (s[i] == ' ' || s[i] == '\t')) ++i;
        const usize start = i;
        while (i < s.size() && s[i] != ' ' && s[i] != '\t') ++i;
        if (i > start) out.push_back(s.substr(start, i - start));
    }
    return out;
}

std::string to_lower(std::string_view s) {
    std::string out(s);
    for (char& c : out)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return out;
}

std::optional<i64> parse_i64(std::string_view s) {
    s = trim(s);
    if (s.empty()) return std::nullopt;
    bool neg = false;
    usize i = 0;
    if (s[0] == '-' || s[0] == '+') {
        neg = s[0] == '-';
        i = 1;
    }
    if (i == s.size()) return std::nullopt;
    u64 v = 0;
    for (; i < s.size(); ++i) {
        if (s[i] == ',' || s[i] == '_') continue; // "1,000,000" is allowed
        if (s[i] < '0' || s[i] > '9') return std::nullopt;
        const u64 next = v * 10 + static_cast<u64>(s[i] - '0');
        if (next / 10 != v || next > (u64{1} << 63)) return std::nullopt;
        v = next;
    }
    if (!neg && v > static_cast<u64>(INT64_MAX)) return std::nullopt;
    return neg ? static_cast<i64>(u64{0} - v) : static_cast<i64>(v);
}

std::optional<u64> parse_hex_u64(std::string_view s) {
    s = trim(s);
    if (s.size() > 2 && s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) s.remove_prefix(2);
    if (s.empty() || s.size() > 16) return std::nullopt;
    u64 v = 0;
    for (char c : s) {
        int d;
        if (c >= '0' && c <= '9') d = c - '0';
        else if (c >= 'a' && c <= 'f') d = c - 'a' + 10;
        else if (c >= 'A' && c <= 'F') d = c - 'A' + 10;
        else return std::nullopt;
        v = (v << 4) | static_cast<u64>(d);
    }
    return v;
}

std::string hex_u64(u64 v) {
    static const char digits[] = "0123456789abcdef";
    std::string s = "0x";
    for (int i = 60; i >= 0; i -= 4) s += digits[(v >> i) & 0xF];
    return s;
}

bool read_text_file(const std::string& path, std::string& out) {
    std::ifstream f(utf8_path(path), std::ios::binary);
    if (!f) return false;
    std::ostringstream ss;
    ss << f.rdbuf();
    out = ss.str();
    return true;
}

bool write_text_file(const std::string& path, std::string_view text) {
    const auto target = utf8_path(path);
    auto tmp = target;
    tmp += ".tmp";
    {
        std::ofstream f(tmp, std::ios::binary | std::ios::trunc);
        if (!f) return false;
        f.write(text.data(), static_cast<std::streamsize>(text.size()));
        if (!f) return false;
    }
    std::error_code ec;
    std::filesystem::rename(tmp, target, ec);
    if (ec) {
        std::filesystem::remove(target, ec);
        std::filesystem::rename(tmp, target, ec);
    }
    return !ec;
}

std::string ascii_fold(std::string_view s) {
    // U+00C0 to U+00FF, then U+0100 to U+017F; the digits 1 to 5 stand for the letters written as two.
    static constexpr char kLatin1[] = "AAAAAA1CEEEEIIIIDNOOOOOxOUUUUY23aaaaaa4ceeeeiiiidnooooo/ouuuuy5y";
    static constexpr char kExtendedA[] = "AaAaAaCcCcCcCcDdDdEeEeEeEeEeGgGgGgGgHhHhIiIiIiIiIiIiJjKkkLlLlLlLlLlNnNnNnnNnOoOoOoOoRrRrRrSsSsSsSsTtTtTtUuUuUuUuUuUuWwYyYZzZzZzs";
    static constexpr const char* kPairs[] = {"", "AE", "Th", "ss", "ae", "th"};
    std::string out;
    out.reserve(s.size());
    usize i = 0;
    while (i < s.size()) {
        const unsigned char c = static_cast<unsigned char>(s[i]);
        u32 cp = c;
        usize len = 1;
        if (c >= 0xF0) len = 4, cp = c & 0x07;
        else if (c >= 0xE0) len = 3, cp = c & 0x0F;
        else if (c >= 0xC0) len = 2, cp = c & 0x1F;
        if (i + len > s.size()) break;
        for (usize k = 1; k < len; ++k) cp = (cp << 6) | (static_cast<unsigned char>(s[i + k]) & 0x3F);
        i += len;
        char f = '?';
        if (cp < 0x80) f = static_cast<char>(cp);
        else if (cp >= 0xC0 && cp <= 0xFF) f = kLatin1[cp - 0xC0];
        else if (cp >= 0x100 && cp <= 0x17F) f = kExtendedA[cp - 0x100];
        else if (cp >= 0x218 && cp <= 0x21B) f = "SsTt"[cp - 0x218]; // the comma-below letters of Romanian
        else if (cp == 0x2018 || cp == 0x2019 || cp == 0x02BB || cp == 0x02BC) f = '\'';
        else if (cp == 0x201C || cp == 0x201D) f = '"';
        else if (cp == 0x2013 || cp == 0x2014) f = '-';
        else if (cp == 0xA0) f = ' ';
        if (f >= '1' && f <= '5' && cp >= 0x80) out += kPairs[f - '0'];
        else out += f;
    }
    return out;
}

} // namespace ucbid
