#pragma once

#include <opencad/base/Status.h>
#include <opencad/core/Document.h>

#include <opencad/base/json/Json.h>

namespace opencad::storage {

struct DocumentJsonCodec final {
    static opencad::base::json::JsonValue encode(const opencad::core::Document& doc);
    static opencad::base::Result<opencad::core::Document> decode(const opencad::base::json::JsonValue& root);
};

} // namespace opencad::storage
