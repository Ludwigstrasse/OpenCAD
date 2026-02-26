#pragma once

#include <chrono>
#include <string>

namespace opencad::base::time {

// Format as ISO-8601 UTC with milliseconds, ending in 'Z'.
// Example: 2026-02-20T13:37:42.123Z
std::string toIsoUtcWithMs(std::chrono::system_clock::time_point tp);

inline std::string nowIsoUtcWithMs() { return toIsoUtcWithMs(std::chrono::system_clock::now()); }

} // namespace opencad::base::time
