#pragma once

#include <string>
#include <string_view>

namespace opencad::base::platform {

// Content-addressable hashing API used by repository snapshots and commit objects.
// NOTE: output must be lowercase hex.
class IHasher {
public:
    virtual ~IHasher() = default;

    virtual std::string algorithmId() const = 0; // e.g. "sha1", "sha256"
    virtual std::string hex(std::string_view bytes) const = 0;
};

} // namespace opencad::base::platform
