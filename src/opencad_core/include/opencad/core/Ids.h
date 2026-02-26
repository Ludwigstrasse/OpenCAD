#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <string_view>

namespace opencad::core {

struct ObjectId final {
    std::array<std::uint8_t, 16> bytes{};

    friend bool operator==(const ObjectId& a, const ObjectId& b) { return a.bytes == b.bytes; }
    friend bool operator!=(const ObjectId& a, const ObjectId& b) { return !(a == b); }
};

struct ObjectIdHash final {
    std::size_t operator()(const ObjectId& id) const noexcept;
};

ObjectId newObjectId();

std::string toString(const ObjectId& id);         // 32-hex (no dashes)
ObjectId fromString(std::string_view hex32);      // throws std::invalid_argument on bad input

} // namespace opencad::core
