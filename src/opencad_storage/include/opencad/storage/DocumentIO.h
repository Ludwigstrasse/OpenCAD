#pragma once

#include <opencad/base/Status.h>
#include <opencad/core/Document.h>

#include <opencad/base/platform/IFileSystem.h>

#include <opencad/storage/IDocumentCodec.h>

#include <filesystem>

namespace opencad::storage {

class DocumentIO final {
public:
    // Dependency-inversion entrypoints (preferred)
    static opencad::base::Status save(const opencad::core::Document& doc,
                                      const std::filesystem::path& filePath,
                                      const IDocumentCodec& codec,
                                      opencad::base::platform::IFileSystem& fs);

    static opencad::base::Result<opencad::core::Document> load(const std::filesystem::path& filePath,
                                                               const IDocumentCodec& codec,
                                                               const opencad::base::platform::IFileSystem& fs);

    // Convenience wrappers (default codec/filesystem)
    static opencad::base::Status saveJson(const opencad::core::Document& doc, const std::filesystem::path& filePath);
    static opencad::base::Result<opencad::core::Document> loadJson(const std::filesystem::path& filePath);
};

} // namespace opencad::storage
