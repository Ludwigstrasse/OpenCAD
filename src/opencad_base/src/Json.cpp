#include <opencad/base/json/Json.h>

#include <cctype>
#include <charconv>
#include <cmath>
#include <cstring>
#include <locale>
#include <sstream>
#include <stdexcept>

namespace opencad::base::json {

JsonValue JsonValue::object()
{
    JsonValue v;
    v.v = std::make_shared<JsonObject>();
    return v;
}

JsonValue JsonValue::array()
{
    JsonValue v;
    v.v = std::make_shared<JsonArray>();
    return v;
}

const std::string& JsonValue::asString() const
{
    return std::get<std::string>(v);
}

std::string& JsonValue::asString()
{
    return std::get<std::string>(v);
}

const JsonObject& JsonValue::asObject() const
{
    return *std::get<ObjectPtr>(v);
}

JsonObject& JsonValue::asObject()
{
    return *std::get<ObjectPtr>(v);
}

const JsonArray& JsonValue::asArray() const
{
    return *std::get<ArrayPtr>(v);
}

JsonArray& JsonValue::asArray()
{
    return *std::get<ArrayPtr>(v);
}

const JsonValue* JsonObject::tryGet(std::string_view key) const
{
    auto it = values.find(key);
    if (it == values.end())
        return nullptr;
    return &it->second;
}

JsonValue* JsonObject::tryGet(std::string_view key)
{
    auto it = values.find(key);
    if (it == values.end())
        return nullptr;
    return &it->second;
}

// ---------------- parsing ----------------

class Parser final {
public:
    explicit Parser(std::string_view s) : _s(s) {}

    opencad::base::Result<JsonValue> parseRoot()
    {
        skipWs();
        auto r = parseValue();
        if (!r.ok())
            return r;
        skipWs();
        if (!eof())
            return opencad::base::Status(opencad::base::StatusCode::CorruptData, err("Trailing characters"));
        return r;
    }

private:
    bool eof() const { return _i >= _s.size(); }
    char peek() const { return eof() ? '\0' : _s[_i]; }
    char get() { return eof() ? '\0' : _s[_i++]; }

    void skipWs()
    {
        while (!eof() && std::isspace(static_cast<unsigned char>(_s[_i])))
            ++_i;
    }

    std::string err(const char* msg) const
    {
        std::ostringstream os;
        os << msg << " at offset " << _i;
        return os.str();
    }

    opencad::base::Result<JsonValue> parseValue()
    {
        skipWs();
        if (eof())
            return opencad::base::Status(opencad::base::StatusCode::CorruptData, err("Unexpected end"));

        const char c = peek();
        if (c == 'n') return parseNull();
        if (c == 't') return parseTrue();
        if (c == 'f') return parseFalse();
        if (c == '"') return parseString();
        if (c == '{') return parseObject();
        if (c == '[') return parseArray();
        if (c == '-' || (c >= '0' && c <= '9')) return parseNumber();

        return opencad::base::Status(opencad::base::StatusCode::CorruptData, err("Unexpected character"));
    }

    opencad::base::Result<JsonValue> parseNull()
    {
        if (matchLiteral("null"))
            return JsonValue(nullptr);
        return opencad::base::Status(opencad::base::StatusCode::CorruptData, err("Invalid literal"));
    }

    opencad::base::Result<JsonValue> parseTrue()
    {
        if (matchLiteral("true"))
            return JsonValue(true);
        return opencad::base::Status(opencad::base::StatusCode::CorruptData, err("Invalid literal"));
    }

    opencad::base::Result<JsonValue> parseFalse()
    {
        if (matchLiteral("false"))
            return JsonValue(false);
        return opencad::base::Status(opencad::base::StatusCode::CorruptData, err("Invalid literal"));
    }

    bool matchLiteral(const char* lit)
    {
        const std::size_t n = std::strlen(lit);
        if (_i + n > _s.size())
            return false;
        if (_s.substr(_i, n) != lit)
            return false;
        _i += n;
        return true;
    }

    opencad::base::Result<JsonValue> parseString()
    {
        if (get() != '"')
            return opencad::base::Status(opencad::base::StatusCode::CorruptData, err("Expected string"));

        std::string out;
        while (!eof()) {
            const char c = get();
            if (c == '"')
                return JsonValue(std::move(out));
            if (c == '\\') {
                if (eof())
                    return opencad::base::Status(opencad::base::StatusCode::CorruptData, err("Bad escape"));
                const char e = get();
                switch (e) {
                case '"': out.push_back('"'); break;
                case '\\': out.push_back('\\'); break;
                case '/': out.push_back('/'); break;
                case 'b': out.push_back('\b'); break;
                case 'f': out.push_back('\f'); break;
                case 'n': out.push_back('\n'); break;
                case 'r': out.push_back('\r'); break;
                case 't': out.push_back('\t'); break;
                case 'u': {
                    // Minimal \uXXXX support (BMP only). Surrogates are rejected.
                    if (_i + 4 > _s.size())
                        return opencad::base::Status(opencad::base::StatusCode::CorruptData, err("Bad unicode escape"));
                    unsigned int code = 0;
                    for (int k = 0; k < 4; ++k) {
                        const char h = _s[_i++];
                        code <<= 4;
                        if (h >= '0' && h <= '9') code |= (h - '0');
                        else if (h >= 'a' && h <= 'f') code |= (h - 'a' + 10);
                        else if (h >= 'A' && h <= 'F') code |= (h - 'A' + 10);
                        else return opencad::base::Status(opencad::base::StatusCode::CorruptData, err("Bad unicode escape"));
                    }
                    if (code >= 0xD800 && code <= 0xDFFF)
                        return opencad::base::Status(opencad::base::StatusCode::CorruptData, err("Unicode surrogate not supported"));
                    // Encode as UTF-8
                    if (code <= 0x7F) {
                        out.push_back(static_cast<char>(code));
                    } else if (code <= 0x7FF) {
                        out.push_back(static_cast<char>(0xC0 | ((code >> 6) & 0x1F)));
                        out.push_back(static_cast<char>(0x80 | (code & 0x3F)));
                    } else {
                        out.push_back(static_cast<char>(0xE0 | ((code >> 12) & 0x0F)));
                        out.push_back(static_cast<char>(0x80 | ((code >> 6) & 0x3F)));
                        out.push_back(static_cast<char>(0x80 | (code & 0x3F)));
                    }
                    break;
                }
                default:
                    return opencad::base::Status(opencad::base::StatusCode::CorruptData, err("Bad escape"));
                }
                continue;
            }
            out.push_back(c);
        }
        return opencad::base::Status(opencad::base::StatusCode::CorruptData, err("Unterminated string"));
    }

    opencad::base::Result<JsonValue> parseNumber()
    {
        const std::size_t start = _i;
        if (peek() == '-')
            ++_i;
        if (eof())
            return opencad::base::Status(opencad::base::StatusCode::CorruptData, err("Bad number"));
        if (peek() == '0') {
            ++_i;
        } else {
            if (!std::isdigit(static_cast<unsigned char>(peek())))
                return opencad::base::Status(opencad::base::StatusCode::CorruptData, err("Bad number"));
            while (!eof() && std::isdigit(static_cast<unsigned char>(peek())))
                ++_i;
        }

        bool isFloat = false;
        if (!eof() && peek() == '.') {
            isFloat = true;
            ++_i;
            if (eof() || !std::isdigit(static_cast<unsigned char>(peek())))
                return opencad::base::Status(opencad::base::StatusCode::CorruptData, err("Bad number"));
            while (!eof() && std::isdigit(static_cast<unsigned char>(peek())))
                ++_i;
        }

        if (!eof() && (peek() == 'e' || peek() == 'E')) {
            isFloat = true;
            ++_i;
            if (!eof() && (peek() == '+' || peek() == '-'))
                ++_i;
            if (eof() || !std::isdigit(static_cast<unsigned char>(peek())))
                return opencad::base::Status(opencad::base::StatusCode::CorruptData, err("Bad exponent"));
            while (!eof() && std::isdigit(static_cast<unsigned char>(peek())))
                ++_i;
        }

        const auto token = _s.substr(start, _i - start);
        if (isFloat) {
            // Use strtod for full JSON numeric range.
            char* endPtr = nullptr;
            const std::string tmp(token);
            const double d = std::strtod(tmp.c_str(), &endPtr);
            if (!endPtr || *endPtr != '\0' || !std::isfinite(d))
                return opencad::base::Status(opencad::base::StatusCode::CorruptData, err("Bad float"));
            return JsonValue(d);
        }

        std::int64_t i64 = 0;
        auto [p, ec] = std::from_chars(token.data(), token.data() + token.size(), i64);
        if (ec != std::errc() || p != token.data() + token.size())
            return opencad::base::Status(opencad::base::StatusCode::CorruptData, err("Bad int"));
        return JsonValue(i64);
    }

    opencad::base::Result<JsonValue> parseArray()
    {
        if (get() != '[')
            return opencad::base::Status(opencad::base::StatusCode::CorruptData, err("Expected ["));

        JsonValue a = JsonValue::array();
        auto& arr = a.asArray().values;

        skipWs();
        if (!eof() && peek() == ']') {
            get();
            return a;
        }

        while (true) {
            auto v = parseValue();
            if (!v.ok())
                return v;
            arr.push_back(std::move(v.value()));

            skipWs();
            if (eof())
                return opencad::base::Status(opencad::base::StatusCode::CorruptData, err("Unterminated array"));
            const char c = get();
            if (c == ']')
                break;
            if (c != ',')
                return opencad::base::Status(opencad::base::StatusCode::CorruptData, err("Expected , or ]"));
        }
        return a;
    }

    opencad::base::Result<JsonValue> parseObject()
    {
        if (get() != '{')
            return opencad::base::Status(opencad::base::StatusCode::CorruptData, err("Expected {"));

        JsonValue o = JsonValue::object();
        auto& m = o.asObject().values;

        skipWs();
        if (!eof() && peek() == '}') {
            get();
            return o;
        }

        while (true) {
            skipWs();
            if (peek() != '"')
                return opencad::base::Status(opencad::base::StatusCode::CorruptData, err("Expected object key"));

            auto k = parseString();
            if (!k.ok())
                return k;
            const std::string key = std::move(k.value().asString());

            skipWs();
            if (eof() || get() != ':')
                return opencad::base::Status(opencad::base::StatusCode::CorruptData, err("Expected :"));

            auto v = parseValue();
            if (!v.ok())
                return v;
            m[key] = std::move(v.value());

            skipWs();
            if (eof())
                return opencad::base::Status(opencad::base::StatusCode::CorruptData, err("Unterminated object"));
            const char c = get();
            if (c == '}')
                break;
            if (c != ',')
                return opencad::base::Status(opencad::base::StatusCode::CorruptData, err("Expected , or }"));
        }
        return o;
    }

private:
    std::string_view _s;
    std::size_t _i{0};
};

opencad::base::Result<JsonValue> parse(std::string_view jsonText)
{
    Parser p(jsonText);
    return p.parseRoot();
}

// ---------------- stringify ----------------

static void appendEscaped(std::string& out, std::string_view s)
{
    for (const unsigned char uc : s) {
        const char c = static_cast<char>(uc);
        switch (c) {
        case '"': out += "\\\""; break;
        case '\\': out += "\\\\"; break;
        case '\b': out += "\\b"; break;
        case '\f': out += "\\f"; break;
        case '\n': out += "\\n"; break;
        case '\r': out += "\\r"; break;
        case '\t': out += "\\t"; break;
        default:
            if (uc < 0x20) {
                // Control character -> \u00XX
                static const char* hex = "0123456789ABCDEF";
                out += "\\u00";
                out.push_back(hex[(uc >> 4) & 0xF]);
                out.push_back(hex[uc & 0xF]);
            } else {
                out.push_back(c);
            }
            break;
        }
    }
}

static void indent(std::string& out, int n)
{
    out.append(static_cast<std::size_t>(n), ' ');
}

static void stringifyImpl(std::string& out, const JsonValue& v, const StringifyOptions& opt, int depth)
{
    if (v.isNull()) {
        out += "null";
        return;
    }
    if (v.isBool()) {
        out += (std::get<bool>(v.v) ? "true" : "false");
        return;
    }
    if (v.isInt()) {
        out += std::to_string(std::get<std::int64_t>(v.v));
        return;
    }
    if (v.isDouble()) {
        // Ensure a JSON-friendly representation. Use ostringstream for locale-independent formatting.
        std::ostringstream os;
        os.imbue(std::locale::classic());
        os << std::get<double>(v.v);
        out += os.str();
        return;
    }
    if (v.isString()) {
        out.push_back('"');
        appendEscaped(out, std::get<std::string>(v.v));
        out.push_back('"');
        return;
    }
    if (v.isArray()) {
        const auto& a = v.asArray().values;
        out.push_back('[');
        if (a.empty()) {
            out.push_back(']');
            return;
        }
        if (opt.pretty) out.push_back('\n');
        for (std::size_t i = 0; i < a.size(); ++i) {
            if (opt.pretty) indent(out, (depth + 1) * opt.indent);
            stringifyImpl(out, a[i], opt, depth + 1);
            if (i + 1 < a.size()) out.push_back(',');
            if (opt.pretty) out.push_back('\n');
        }
        if (opt.pretty) indent(out, depth * opt.indent);
        out.push_back(']');
        return;
    }
    // object
    const auto& o = v.asObject().values;
    out.push_back('{');
    if (o.empty()) {
        out.push_back('}');
        return;
    }
    if (opt.pretty) out.push_back('\n');
    std::size_t i = 0;
    for (const auto& kv : o) {
        if (opt.pretty) indent(out, (depth + 1) * opt.indent);
        out.push_back('"');
        appendEscaped(out, kv.first);
        out.push_back('"');
        out.push_back(':');
        if (opt.pretty) out.push_back(' ');
        stringifyImpl(out, kv.second, opt, depth + 1);
        if (++i < o.size()) out.push_back(',');
        if (opt.pretty) out.push_back('\n');
    }
    if (opt.pretty) indent(out, depth * opt.indent);
    out.push_back('}');
}

std::string stringify(const JsonValue& v, const StringifyOptions& opt)
{
    std::string out;
    out.reserve(1024);
    stringifyImpl(out, v, opt, 0);
    return out;
}

// ---------------- equals ----------------

static bool equalsObj(const JsonObject& a, const JsonObject& b);
static bool equalsArr(const JsonArray& a, const JsonArray& b);

bool equals(const JsonValue& a, const JsonValue& b)
{
    if (a.v.index() != b.v.index())
        return false;

    if (a.isNull()) return true;
    if (a.isBool()) return std::get<bool>(a.v) == std::get<bool>(b.v);
    if (a.isInt()) return std::get<std::int64_t>(a.v) == std::get<std::int64_t>(b.v);
    if (a.isDouble()) return std::get<double>(a.v) == std::get<double>(b.v);
    if (a.isString()) return std::get<std::string>(a.v) == std::get<std::string>(b.v);
    if (a.isArray()) return equalsArr(a.asArray(), b.asArray());
    return equalsObj(a.asObject(), b.asObject());
}

static bool equalsArr(const JsonArray& a, const JsonArray& b)
{
    if (a.values.size() != b.values.size())
        return false;
    for (std::size_t i = 0; i < a.values.size(); ++i)
        if (!equals(a.values[i], b.values[i]))
            return false;
    return true;
}

static bool equalsObj(const JsonObject& a, const JsonObject& b)
{
    if (a.values.size() != b.values.size())
        return false;
    auto ita = a.values.begin();
    auto itb = b.values.begin();
    for (; ita != a.values.end(); ++ita, ++itb) {
        if (ita->first != itb->first)
            return false;
        if (!equals(ita->second, itb->second))
            return false;
    }
    return true;
}

} // namespace opencad::base::json
