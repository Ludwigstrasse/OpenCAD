#pragma once

#include <string>

namespace opencad::base::platform {

class IClock {
public:
    virtual ~IClock() = default;

    // ISO-8601 UTC with millisecond precision, e.g. 2026-02-20T12:34:56.789Z
    virtual std::string nowIsoUtcWithMs() const = 0;
};

} // namespace opencad::base::platform
