#pragma once

#include <opencad/base/Status.h>

#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace opencad::base::json {

struct JsonObject;
struct JsonArray;

// A small, self-contained JSON value model.
//
// Goals:
// - No Qt dependency.
// - Deterministic stringify (sorted object keys) for stable hashing/diff.
// - Strict enough for persistence, tolerant enough for loading.
struct JsonValue final {
    using ObjectPtr = std::shared_ptr<JsonObject>;
    using ArrayPtr = std::shared_ptr<JsonArray>;
    using Variant = std::variant<std::nullptr_t, bool, std::int64_t, double, std::string, ObjectPtr, ArrayPtr>;

    Variant v{};

    JsonValue() : v(nullptr) {}
    JsonValue(std::nullptr_t) : v(nullptr) {}
    JsonValue(bool b) : v(b) {}
    JsonValue(std::int64_t i) : v(i) {}
    JsonValue(double d) : v(d) {}
    JsonValue(std::string s) : v(std::move(s)) {}
    JsonValue(const char* s) : v(std::string(s)) {}

    static JsonValue object();
    static JsonValue array();

    bool isNull() const { return std::holds_alternative<std::nullptr_t>(v); }
    bool isBool() const { return std::holds_alternative<bool>(v); }
    bool isInt() const { return std::holds_alternative<std::int64_t>(v); }
    bool isDouble() const { return std::holds_alternative<double>(v); }
    bool isString() const { return std::holds_alternative<std::string>(v); }
    bool isObject() const { return std::holds_alternative<ObjectPtr>(v); }
    bool isArray() const { return std::holds_alternative<ArrayPtr>(v); }

    const std::string& asString() const;
    std::string& asString();

    const JsonObject& asObject() const;
    JsonObject& asObject();

    const JsonArray& asArray() const;
    JsonArray& asArray();
};

struct JsonObject final {
    // Use ordered map for deterministic stringify.
    std::map<std::string, JsonValue, std::less<>> values;

    const JsonValue* tryGet(std::string_view key) const;
    JsonValue* tryGet(std::string_view key);
};

struct JsonArray final {
    std::vector<JsonValue> values;
};

struct StringifyOptions final {
    bool pretty{false};
    int indent{2};
};

opencad::base::Result<JsonValue> parse(std::string_view jsonText);

// Deterministic stringify. If pretty=false, produces compact JSON without whitespace.
std::string stringify(const JsonValue& v, const StringifyOptions& opt = {});

// Structural equality.
bool equals(const JsonValue& a, const JsonValue& b);

} // namespace opencad::base::json
