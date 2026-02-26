#pragma once

#include <opencad/core/Document.h>

#include <string>
#include <vector>

namespace opencad::vcs {

struct DiffEntry final {
    std::string kind;      // add/remove/modify
    std::string objectId;  // ObjectId hex
    std::string field;     // e.g. "label", "deps", "props.width"
    std::string before;    // optional
    std::string after;     // optional
};

struct DiffReport final {
    std::vector<DiffEntry> entries;
};

DiffReport diffDocuments(const opencad::core::Document& a, const opencad::core::Document& b);

} // namespace opencad::vcs
