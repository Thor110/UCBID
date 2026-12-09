// core: small text helpers for the plain-text files (settings, decision logs).
#pragma once

#include "core/types.hpp"

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace ucbid {

std::string_view trim(std::string_view s);
std::vector<std::string_view> split(std::string_view s, char sep);
std::vector<std::string_view> split_lines(std::string_view s);
std::vector<std::string_view> split_words(std::string_view s); // on runs of spaces and tabs
std::string to_lower(std::string_view s);
// UTF-8 text in plain ASCII, for the built-in font: accented Latin letters lose their accents
// ("Île-de-France" to "Ile-de-France", "Łódź" to "Lodz"); what has no plain form becomes '?'.
std::string ascii_fold(std::string_view s);

std::optional<i64> parse_i64(std::string_view s);
std::optional<u64> parse_hex_u64(std::string_view s); // with or without "0x"
std::string hex_u64(u64 v);                             // "0x" and 16 digits

bool read_text_file(const std::string& path, std::string& out);
bool write_text_file(const std::string& path, std::string_view text); // via a temporary file, then renamed

} // namespace ucbid
