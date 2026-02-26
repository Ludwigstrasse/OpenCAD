#pragma once

#include <cstdint>
#include <string>
#include <variant>

namespace opencad::core {

using PropertyValue = std::variant<std::monostate, bool, std::int64_t, double, std::string>;

enum class PropertyType : std::uint8_t {
    Null,
    Bool,
    Int,
    Double,
    String,
};

inline PropertyType propertyType(const PropertyValue& v)
{
    switch (v.index()) {
    case 0: return PropertyType::Null;
    case 1: return PropertyType::Bool;
    case 2: return PropertyType::Int;
    case 3: return PropertyType::Double;
    case 4: return PropertyType::String;
    default: return PropertyType::Null;
    }
}

} // namespace opencad::core
