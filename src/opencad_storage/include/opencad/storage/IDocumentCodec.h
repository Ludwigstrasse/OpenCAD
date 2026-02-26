#pragma once

#include <opencad/base/Status.h>

#include <opencad/core/Document.h>

#include <string>
#include <string_view>

namespace opencad::storage {

// Interface boundary: storage and VCS can serialize documents without binding the core to any specific JSON library.
class IDocumentCodec {
public:
    virtual ~IDocumentCodec() = default;

    virtual std::string schemaId() const = 0; // e.g. "opencad.document.v3"

    // Must be deterministic for identical documents (stable ordering, stable numeric formatting).
    virtual opencad::base::Result<std::string> encodeToPrettyString(const opencad::core::Document& doc) const = 0;
    virtual opencad::base::Result<std::string> encodeToCompactString(const opencad::core::Document& doc) const = 0;

    virtual opencad::base::Result<opencad::core::Document> decodeFromString(std::string_view bytes) const = 0;
};

} // namespace opencad::storage
