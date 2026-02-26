#pragma once

#include <opencad/base/Status.h>
#include <opencad/core/Document.h>

#include <vector>

namespace opencad::core {

struct RegenItem final {
    ObjectId id;
    opencad::base::Status status;
};

struct RegenReport final {
    std::vector<RegenItem> items;

    [[nodiscard]] bool ok() const;
};

class RegenManager final {
public:
    RegenReport rebuildAll(Document& doc);
};

} // namespace opencad::core
