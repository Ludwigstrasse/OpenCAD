#pragma once

#include <opencad/storage/IDocumentCodec.h>

namespace opencad::storage {

// JsonCpp-based document codec (preferred).
// Build requires OPENCAD_USE_JSONCPP=ON and a JsonCpp package visible to CMake.
class JsonCppDocumentCodec final : public IDocumentCodec {
public:
    std::string schemaId() const override;

    opencad::base::Result<std::string> encodeToPrettyString(const opencad::core::Document& doc) const override;
    opencad::base::Result<std::string> encodeToCompactString(const opencad::core::Document& doc) const override;

    opencad::base::Result<opencad::core::Document> decodeFromString(std::string_view bytes) const override;
};

} // namespace opencad::storage
