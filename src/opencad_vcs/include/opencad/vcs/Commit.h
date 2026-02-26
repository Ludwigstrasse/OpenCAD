#pragma once

#include <string>

namespace opencad::vcs {

struct Commit final {
    std::string hash;        // sha256 hex
    std::string parentHash;  // empty for root
    std::string snapshotHash;
    std::string message;
    std::string author;
    std::string timeUtc;     // ISO-8601 UTC with ms
};

} // namespace opencad::vcs
