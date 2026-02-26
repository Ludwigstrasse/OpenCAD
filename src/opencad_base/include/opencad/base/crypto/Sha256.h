#pragma once

#include <string>
#include <string_view>

namespace opencad::base::crypto {

// Returns lowercase hex SHA-256 digest of the input bytes.
std::string sha256Hex(std::string_view bytes);

} // namespace opencad::base::crypto
