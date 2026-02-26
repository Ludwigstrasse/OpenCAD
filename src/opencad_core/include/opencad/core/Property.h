#pragma once

#include <opencad/core/PropertyValue.h>

#include <cstdint>
#include <string>

namespace opencad::core {

enum class PropertyFlags : std::uint32_t {
    None = 0,
    ReadOnly = 1u << 0,
};

inline PropertyFlags operator|(PropertyFlags a, PropertyFlags b)
{
    return static_cast<PropertyFlags>(static_cast<std::uint32_t>(a) | static_cast<std::uint32_t>(b));
}

inline bool hasFlag(PropertyFlags f, PropertyFlags bit)
{
    return (static_cast<std::uint32_t>(f) & static_cast<std::uint32_t>(bit)) != 0;
}

struct Property final {
    std::string key;        // stable identifier ("Length", "Radius", ...)
    PropertyValue value;    // current value
    PropertyFlags flags{PropertyFlags::None};

    Property() = default;
    Property(std::string k, PropertyValue v) : key(std::move(k)), value(std::move(v)) {}
};

} // namespace opencad::core
