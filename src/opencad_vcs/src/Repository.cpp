#include <opencad/vcs/Repository.h>

#include <opencad/base/platform/DefaultServices.h>
#include <opencad/base/time/Time.h>

#include <opencad/storage/DocumentIO.h>

#if OPENCAD_USE_JSONCPP
  #include <opencad/storage/JsonCppDocumentCodec.h>
#endif

#include <json/json.h>

#include <utility>

namespace opencad::vcs {

namespace fs = std::filesystem;

static std::string writeJson(const Json::Value& root, bool pretty)
{
    Json::StreamWriterBuilder b;
    b["commentStyle"] = "None";
    b["enableYAMLCompatibility"] = false;
    b["dropNullPlaceholders"] = false;
    b["emitUTF8"] = true;
    b["indentation"] = pretty ? "  " : "";
    return Json::writeString(b, root);
}

static opencad::base::Result<Json::Value> parseJson(std::string_view bytes)
{
    Json::CharReaderBuilder b;
    b["collectComments"] = false;
    std::unique_ptr<Json::CharReader> r(b.newCharReader());

    Json::Value root;
    std::string errs;
    const char* begin = bytes.data();
    const char* end = bytes.data() + bytes.size();
    if (!r->parse(begin, end, &root, &errs))
        return opencad::base::Status(opencad::base::StatusCode::ParseError, "JsonCpp parse error: " + errs);
    return root;
}

static fs::path repoDir(const fs::path& root) { return root / ".opencad"; }
static fs::path commitsDir(const fs::path& root) { return repoDir(root) / "commits"; }
static fs::path snapshotsDir(const fs::path& root) { return repoDir(root) / "snapshots"; }
static fs::path stateFile(const fs::path& root) { return repoDir(root) / "repo.json"; }

Repository::Repository(std::filesystem::path root,
                       std::shared_ptr<opencad::base::platform::IFileSystem> fs,
                       std::shared_ptr<opencad::base::platform::IClock> clock,
                       std::shared_ptr<opencad::base::platform::IHasher> hasher,
                       std::shared_ptr<opencad::storage::IDocumentCodec> codec)
    : _root(std::move(root)), _fs(std::move(fs)), _clock(std::move(clock)), _hasher(std::move(hasher)), _codec(std::move(codec))
{
}

opencad::base::Result<Repository> Repository::openOrInit(
    const fs::path& workingDir,
    std::shared_ptr<opencad::base::platform::IFileSystem> fs,
    std::shared_ptr<opencad::base::platform::IClock> clock,
    std::shared_ptr<opencad::base::platform::IHasher> hasher,
    std::shared_ptr<opencad::storage::IDocumentCodec> codec)
{
    if (!fs || !clock || !hasher || !codec)
        return opencad::base::Status(opencad::base::StatusCode::InvalidArgument, "Repository deps must be non-null");

    Repository repo(workingDir, std::move(fs), std::move(clock), std::move(hasher), std::move(codec));

    // Ensure layout.
    {
        auto st = repo._fs->createDirectories(commitsDir(repo._root));
        if (!st.ok())
            return st;
        st = repo._fs->createDirectories(snapshotsDir(repo._root));
        if (!st.ok())
            return st;
    }

    // Load or init state.
    if (repo._fs->exists(stateFile(repo._root))) {
        const auto bytes = repo._fs->readAllText(stateFile(repo._root));
        if (!bytes.ok())
            return bytes.status();
        const auto j = parseJson(bytes.value());
        if (!j.ok())
            return j.status();

        const auto& root = j.value();
        if (root.isObject() && root["head"].isString())
            repo._head = root["head"].asString();
    } else {
        Json::Value root(Json::objectValue);
        root["schema"] = "opencad.vcs.repo.v1";
        root["head"] = "";
        root["hashAlgo"] = repo._hasher->algorithmId();
        root["docSchema"] = repo._codec->schemaId();
        const auto bytes = writeJson(root, true);
        const auto st = repo._fs->writeAllTextAtomic(stateFile(repo._root), bytes);
        if (!st.ok())
            return st;
    }

    repo._valid = true;
    return repo;
}

opencad::base::Result<Repository> Repository::openOrInit(const fs::path& workingDir)
{
    auto fs = opencad::base::platform::makeStdFileSystem();
    auto clock = opencad::base::platform::makeSystemClock();
    auto hasher = opencad::base::platform::makeDefaultHasher();

#if OPENCAD_USE_JSONCPP
    auto codec = std::make_shared<opencad::storage::JsonCppDocumentCodec>();
#else
    return opencad::base::Status(opencad::base::StatusCode::Unsupported,
                                 "VCS requires OPENCAD_USE_JSONCPP=ON (JsonCpp) for deterministic snapshots");
#endif

    return openOrInit(workingDir, std::move(fs), std::move(clock), std::move(hasher), std::move(codec));
}

static opencad::base::Result<Commit> readCommit(const opencad::base::platform::IFileSystem& fs,
                                                const fs::path& root,
                                                const std::string& hash)
{
    const auto p = commitsDir(root) / (hash + ".json");
    const auto bytes = fs.readAllText(p);
    if (!bytes.ok())
        return bytes.status();
    const auto j = parseJson(bytes.value());
    if (!j.ok())
        return j.status();
    const auto& o = j.value();
    if (!o.isObject())
        return opencad::base::Status(opencad::base::StatusCode::CorruptData, "Commit json is not an object");

    Commit c;
    c.hash = hash;
    c.parentHash = o.get("parent", "").asString();
    c.snapshotHash = o.get("snapshot", "").asString();
    c.message = o.get("message", "").asString();
    c.author = o.get("author", "").asString();
    if (o.isMember("timeUtc"))
        c.timeUtc = o.get("timeUtc", "").asString();
    else
        c.timeUtc = o.get("timestamp", "").asString(); // legacy key
    return c;
}

static opencad::base::Status writeCommit(opencad::base::platform::IFileSystem& fs,
                                         const fs::path& root,
                                         const std::string& hash,
                                         std::string_view bytes)
{
    const auto p = commitsDir(root) / (hash + ".json");
    return fs.writeAllTextAtomic(p, bytes);
}

static opencad::base::Status writeSnapshot(opencad::base::platform::IFileSystem& fs,
                                           const fs::path& root,
                                           const std::string& snapshotHash,
                                           std::string_view bytes)
{
    const auto p = snapshotsDir(root) / (snapshotHash + ".json");
    if (fs.exists(p))
        return opencad::base::Status::Ok();
    return fs.writeAllTextAtomic(p, bytes);
}

static opencad::base::Result<opencad::core::Document> readSnapshot(const opencad::base::platform::IFileSystem& fs,
                                                                   const opencad::storage::IDocumentCodec& codec,
                                                                   const fs::path& root,
                                                                   const std::string& snapshotHash)
{
    const auto p = snapshotsDir(root) / (snapshotHash + ".json");
    const auto bytes = fs.readAllText(p);
    if (!bytes.ok())
        return bytes.status();
    return codec.decodeFromString(bytes.value());
}

opencad::base::Status Repository::commit(const opencad::core::Document& doc,
                                        std::string message,
                                        std::string author,
                                        Commit* outCommit)
{
    if (!_valid)
        return {opencad::base::StatusCode::InvalidState, "Repository is not open"};

    const auto snapBytes = _codec->encodeToCompactString(doc);
    if (!snapBytes.ok())
        return snapBytes.status();
    const std::string snapshotHash = _hasher->hex(snapBytes.value());
    {
        const auto st = writeSnapshot(*_fs, _root, snapshotHash, snapBytes.value());
        if (!st.ok())
            return st;
    }

    Json::Value root(Json::objectValue);
    // Insert keys in deterministic order.
    root["schema"] = "opencad.vcs.commit.v1";
    root["hashAlgo"] = _hasher->algorithmId();
    root["docSchema"] = _codec->schemaId();
    root["parent"] = _head;
    root["snapshot"] = snapshotHash;
    root["author"] = std::move(author);
    root["message"] = std::move(message);
    root["timeUtc"] = _clock->nowIsoUtcWithMs();

    const std::string commitBytes = writeJson(root, false);
    const std::string commitHash = _hasher->hex(commitBytes);

    {
        const auto st = writeCommit(*_fs, _root, commitHash, commitBytes);
        if (!st.ok())
            return st;
    }

    // Update state.
    _head = commitHash;
    {
        Json::Value stRoot(Json::objectValue);
        stRoot["schema"] = "opencad.vcs.repo.v1";
        stRoot["head"] = _head;
        stRoot["hashAlgo"] = _hasher->algorithmId();
        stRoot["docSchema"] = _codec->schemaId();
        const auto bytes = writeJson(stRoot, true);
        const auto st = _fs->writeAllTextAtomic(stateFile(_root), bytes);
        if (!st.ok())
            return st;
    }

    if (outCommit) {
        outCommit->hash = commitHash;
        outCommit->parentHash = root["parent"].asString();
        outCommit->snapshotHash = snapshotHash;
        outCommit->author = root["author"].asString();
        outCommit->message = root["message"].asString();
        outCommit->timeUtc = root["timeUtc"].asString();
    }

    return opencad::base::Status::Ok();
}

opencad::base::Result<std::vector<Commit>> Repository::log(int maxCount) const
{
    if (!_valid)
        return opencad::base::Status(opencad::base::StatusCode::InvalidState, "Repository is not open");

    std::vector<Commit> out;
    out.reserve(static_cast<std::size_t>(std::max(0, maxCount)));

    std::string cur = _head;
    while (!cur.empty() && static_cast<int>(out.size()) < maxCount) {
        const auto c = readCommit(*_fs, _root, cur);
        if (!c.ok())
            return c.status();
        out.push_back(c.value());
        cur = c.value().parentHash;
    }
    return out;
}

opencad::base::Status Repository::checkout(const std::string& hash, opencad::core::Document* outDoc) const
{
    if (!_valid)
        return {opencad::base::StatusCode::InvalidState, "Repository is not open"};
    if (!outDoc)
        return {opencad::base::StatusCode::InvalidArgument, "outDoc is null"};

    const auto c = readCommit(*_fs, _root, hash);
    if (!c.ok())
        return c.status();
    const auto d = readSnapshot(*_fs, *_codec, _root, c.value().snapshotHash);
    if (!d.ok())
        return d.status();

    *outDoc = d.value();
    return opencad::base::Status::Ok();
}

opencad::base::Result<DiffReport> Repository::diff(const std::string& aHash, const std::string& bHash) const
{
    if (!_valid)
        return opencad::base::Status(opencad::base::StatusCode::InvalidState, "Repository is not open");

    const auto a = readCommit(*_fs, _root, aHash);
    if (!a.ok())
        return a.status();
    const auto b = readCommit(*_fs, _root, bHash);
    if (!b.ok())
        return b.status();

    const auto da = readSnapshot(*_fs, *_codec, _root, a.value().snapshotHash);
    if (!da.ok())
        return da.status();
    const auto db = readSnapshot(*_fs, *_codec, _root, b.value().snapshotHash);
    if (!db.ok())
        return db.status();

    return diffDocuments(da.value(), db.value());
}

} // namespace opencad::vcs
