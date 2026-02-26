#include <opencad/storage/DocumentIO.h>

#include <opencad/base/platform/DefaultServices.h>

#if OPENCAD_USE_JSONCPP
  #include <opencad/storage/JsonCppDocumentCodec.h>
#else
  #include <opencad/base/json/Json.h>
  #include <opencad/storage/DocumentJsonCodec.h>
#endif

namespace opencad::storage {

opencad::base::Status DocumentIO::save(const opencad::core::Document& doc,
                                      const std::filesystem::path& filePath,
                                      const IDocumentCodec& codec,
                                      opencad::base::platform::IFileSystem& fs)
{
    const auto bytes = codec.encodeToPrettyString(doc);
    if (!bytes.ok())
        return bytes.status();
    return fs.writeAllTextAtomic(filePath, bytes.value());
}

opencad::base::Result<opencad::core::Document> DocumentIO::load(const std::filesystem::path& filePath,
                                                               const IDocumentCodec& codec,
                                                               const opencad::base::platform::IFileSystem& fs)
{
    const auto r = fs.readAllText(filePath);
    if (!r.ok())
        return r.status();
    return codec.decodeFromString(r.value());
}

opencad::base::Status DocumentIO::saveJson(const opencad::core::Document& doc, const std::filesystem::path& filePath)
{
    auto fs = opencad::base::platform::makeStdFileSystem();
#if OPENCAD_USE_JSONCPP
    static JsonCppDocumentCodec codec;
    return save(doc, filePath, codec, *fs);
#else
    // Legacy codec (internal JSON). Prefer OPENCAD_USE_JSONCPP=ON.
    const auto root = DocumentJsonCodec::encode(doc);
    const std::string bytes = opencad::base::json::stringify(root, {.pretty = true, .indent = 2});
    return fs->writeAllTextAtomic(filePath, bytes);
#endif
}

opencad::base::Result<opencad::core::Document> DocumentIO::loadJson(const std::filesystem::path& filePath)
{
    auto fs = opencad::base::platform::makeStdFileSystem();
#if OPENCAD_USE_JSONCPP
    static JsonCppDocumentCodec codec;
    return load(filePath, codec, *fs);
#else
    // Legacy codec (internal JSON). Prefer OPENCAD_USE_JSONCPP=ON.
    const auto r = fs->readAllText(filePath);
    if (!r.ok())
        return r.status();
    const auto j = opencad::base::json::parse(r.value());
    if (!j.ok())
        return j.status();
    return DocumentJsonCodec::decode(j.value());
#endif
}

} // namespace opencad::storage
