// baker: a small JSON reader, for the GeoJSON files PB2002's plates and boundaries come in.
//
// The whole document is read into a tree of values. Numbers are kept as doubles, as GeoJSON's
// coordinates are; strings are UTF-8 with their escapes decoded.
#pragma once

#include "core/types.hpp"

#include <map>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace ucbid::baker {

class Json {
public:
    enum class Kind { Null, Bool, Number, String, Array, Object };

    Kind kind() const { return kind_; }
    bool is_null() const { return kind_ == Kind::Null; }
    double number(double otherwise = 0) const { return kind_ == Kind::Number ? number_ : otherwise; }
    bool boolean() const { return kind_ == Kind::Bool && bool_; }
    const std::string& string() const { return string_; } // empty unless a string
    const std::vector<Json>& array() const { return array_; } // empty unless an array
    usize size() const { return kind_ == Kind::Array ? array_.size() : 0; }
    const Json& operator[](usize i) const;               // a null value past the end
    const Json& operator[](const std::string& key) const; // a null value if there is no such key
    bool has(const std::string& key) const { return object_.count(key) != 0; }

    // The document, or nothing with the reason in *why.
    static std::optional<Json> parse(std::span<const u8> text, std::string* why = nullptr);

private:
    friend class JsonParser;
    Kind kind_ = Kind::Null;
    bool bool_ = false;
    double number_ = 0;
    std::string string_;
    std::vector<Json> array_;
    std::map<std::string, Json> object_;
};

} // namespace ucbid::baker
