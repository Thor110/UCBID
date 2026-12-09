#include "baker/json.hpp"

#include <cstdlib>
#include <cstring>

namespace ucbid::baker {

namespace {
const Json kNull{};
} // namespace

const Json& Json::operator[](usize i) const { return kind_ == Kind::Array && i < array_.size() ? array_[i] : kNull; }

const Json& Json::operator[](const std::string& key) const {
    if (kind_ != Kind::Object) return kNull;
    const auto it = object_.find(key);
    return it == object_.end() ? kNull : it->second;
}

class JsonParser {
public:
    explicit JsonParser(std::span<const u8> in) : in_(in) {}

    bool value(Json& out, int depth) {
        if (depth > 200) return fail("nested too deeply");
        space();
        if (pos_ >= in_.size()) return fail("the text ends early");
        const char c = static_cast<char>(in_[pos_]);
        if (c == '{') return object(out, depth);
        if (c == '[') return array(out, depth);
        if (c == '"') {
            out.kind_ = Json::Kind::String;
            return string(out.string_);
        }
        if (c == 't' || c == 'f' || c == 'n') return word(out);
        return number(out);
    }

    bool finish() {
        space();
        return pos_ == in_.size() || fail("text after the document");
    }
    std::string error;

private:
    std::span<const u8> in_;
    usize pos_ = 0;

    bool fail(const std::string& why) {
        if (error.empty()) error = why + " (at byte " + std::to_string(pos_) + ")";
        return false;
    }
    void space() {
        while (pos_ < in_.size() && (in_[pos_] == ' ' || in_[pos_] == '\n' || in_[pos_] == '\r' || in_[pos_] == '\t'))
            ++pos_;
    }
    bool eat(char c) {
        space();
        if (pos_ < in_.size() && in_[pos_] == static_cast<u8>(c)) {
            ++pos_;
            return true;
        }
        return false;
    }

    bool object(Json& out, int depth) {
        out.kind_ = Json::Kind::Object;
        ++pos_;
        if (eat('}')) return true;
        for (;;) {
            space();
            std::string key;
            if (pos_ >= in_.size() || in_[pos_] != '"' || !string(key)) return fail("a key was expected");
            if (!eat(':')) return fail("':' was expected");
            Json v;
            if (!value(v, depth + 1)) return false;
            out.object_[key] = std::move(v);
            if (eat(',')) continue;
            if (eat('}')) return true;
            return fail("',' or '}' was expected");
        }
    }

    bool array(Json& out, int depth) {
        out.kind_ = Json::Kind::Array;
        ++pos_;
        if (eat(']')) return true;
        for (;;) {
            out.array_.emplace_back();
            if (!value(out.array_.back(), depth + 1)) return false;
            if (eat(',')) continue;
            if (eat(']')) return true;
            return fail("',' or ']' was expected");
        }
    }

    void utf8(std::string& s, u32 cp) {
        if (cp < 0x80) {
            s += static_cast<char>(cp);
        } else if (cp < 0x800) {
            s += static_cast<char>(0xC0 | (cp >> 6));
            s += static_cast<char>(0x80 | (cp & 0x3F));
        } else if (cp < 0x10000) {
            s += static_cast<char>(0xE0 | (cp >> 12));
            s += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
            s += static_cast<char>(0x80 | (cp & 0x3F));
        } else {
            s += static_cast<char>(0xF0 | (cp >> 18));
            s += static_cast<char>(0x80 | ((cp >> 12) & 0x3F));
            s += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
            s += static_cast<char>(0x80 | (cp & 0x3F));
        }
    }

    bool hex4(u32& v) {
        if (pos_ + 4 > in_.size()) return fail("a short \\u escape");
        v = 0;
        for (int k = 0; k < 4; ++k) {
            const char c = static_cast<char>(in_[pos_++]);
            v <<= 4;
            if (c >= '0' && c <= '9') v |= static_cast<u32>(c - '0');
            else if (c >= 'a' && c <= 'f') v |= static_cast<u32>(c - 'a' + 10);
            else if (c >= 'A' && c <= 'F') v |= static_cast<u32>(c - 'A' + 10);
            else return fail("a bad \\u escape");
        }
        return true;
    }

    bool string(std::string& s) {
        ++pos_; // the opening quote
        while (pos_ < in_.size()) {
            const u8 c = in_[pos_++];
            if (c == '"') return true;
            if (c != '\\') {
                s += static_cast<char>(c);
                continue;
            }
            if (pos_ >= in_.size()) break;
            const char e = static_cast<char>(in_[pos_++]);
            switch (e) {
            case '"': s += '"'; break;
            case '\\': s += '\\'; break;
            case '/': s += '/'; break;
            case 'b': s += '\b'; break;
            case 'f': s += '\f'; break;
            case 'n': s += '\n'; break;
            case 'r': s += '\r'; break;
            case 't': s += '\t'; break;
            case 'u': {
                u32 cp = 0;
                if (!hex4(cp)) return false;
                if (cp >= 0xD800 && cp < 0xDC00 && pos_ + 6 <= in_.size() && in_[pos_] == '\\' && in_[pos_ + 1] == 'u') {
                    pos_ += 2;
                    u32 lo = 0;
                    if (!hex4(lo)) return false;
                    cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00);
                }
                utf8(s, cp);
                break;
            }
            default: return fail("a bad escape");
            }
        }
        return fail("a string does not end");
    }

    bool word(Json& out) {
        auto is = [&](const char* w) {
            const usize n = std::strlen(w);
            if (pos_ + n <= in_.size() && std::memcmp(in_.data() + pos_, w, n) == 0) {
                pos_ += n;
                return true;
            }
            return false;
        };
        if (is("true")) {
            out.kind_ = Json::Kind::Bool;
            out.bool_ = true;
            return true;
        }
        if (is("false")) {
            out.kind_ = Json::Kind::Bool;
            return true;
        }
        if (is("null")) return true;
        return fail("an unknown word");
    }

    bool number(Json& out) {
        const usize start = pos_;
        while (pos_ < in_.size()) {
            const char c = static_cast<char>(in_[pos_]);
            if ((c >= '0' && c <= '9') || c == '-' || c == '+' || c == '.' || c == 'e' || c == 'E') ++pos_;
            else break;
        }
        if (pos_ == start || pos_ - start > 64) return fail("a number was expected");
        char buf[72];
        std::memcpy(buf, in_.data() + start, pos_ - start);
        buf[pos_ - start] = 0;
        char* end = nullptr;
        out.kind_ = Json::Kind::Number;
        out.number_ = std::strtod(buf, &end);
        return end == buf + (pos_ - start) || fail("a bad number");
    }
};

std::optional<Json> Json::parse(std::span<const u8> text, std::string* why) {
    // a byte-order mark, which some tools write, is skipped
    if (text.size() >= 3 && text[0] == 0xEF && text[1] == 0xBB && text[2] == 0xBF) text = text.subspan(3);
    JsonParser p(text);
    Json out;
    if (!p.value(out, 0) || !p.finish()) {
        if (why) *why = p.error;
        return std::nullopt;
    }
    return out;
}

} // namespace ucbid::baker
