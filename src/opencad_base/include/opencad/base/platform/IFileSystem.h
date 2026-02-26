#pragma once

#include <opencad/base/Status.h>

#include <filesystem>
#include <cstddef>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace opencad::base::platform {

// Abstraction boundary: storage/VCS must not talk to std::filesystem or std::fstream directly.
// This allows deterministic testing, better error handling, and future sandboxing.
class IFileSystem {
public:
    virtual ~IFileSystem() = default;

    virtual bool exists(const std::filesystem::path& p) const = 0;
    virtual Status createDirectories(const std::filesystem::path& p) = 0;

    virtual opencad::base::Result<std::string> readAllText(const std::filesystem::path& p) const = 0;
    virtual Status writeAllTextAtomic(const std::filesystem::path& p, std::string_view bytes) = 0;

    // Optional: for binary formats later.
    virtual opencad::base::Result<std::vector<std::byte>> readAllBytes(const std::filesystem::path& p) const = 0;
    virtual Status writeAllBytesAtomic(const std::filesystem::path& p, std::span<const std::byte> bytes) = 0;

    // Lists immediate children (non-recursive). Returned paths are absolute or as provided by the implementation.
    virtual opencad::base::Result<std::vector<std::filesystem::path>> listDirectory(const std::filesystem::path& dir) const = 0;
};

} // namespace opencad::base::platform
