#pragma once

#include <opencad/vcs/IRepository.h>

#include <opencad/base/platform/IClock.h>
#include <opencad/base/platform/IFileSystem.h>
#include <opencad/base/platform/IHasher.h>

#include <opencad/storage/IDocumentCodec.h>

#include <filesystem>
#include <memory>
#include <string>
#include <vector>

namespace opencad::vcs {

// A tiny content-addressed repository stored under <workingDir>/.opencad
//
// Layout:
// - repo.json                (HEAD pointer)
// - commits/<hash>.json      (commit objects)
// - snapshots/<hash>.json    (document snapshots)
//
// No Qt dependency. UI may adapt std::filesystem::path / std::string as needed.
class Repository final : public IRepository {
public:
    Repository() = default; // invalid until openOrInit()

    // Professional construction: inject platform & codec dependencies.
    static opencad::base::Result<Repository> openOrInit(
        const std::filesystem::path& workingDir,
        std::shared_ptr<opencad::base::platform::IFileSystem> fs,
        std::shared_ptr<opencad::base::platform::IClock> clock,
        std::shared_ptr<opencad::base::platform::IHasher> hasher,
        std::shared_ptr<opencad::storage::IDocumentCodec> codec);

    // Convenience: uses default implementations (StdFileSystem/SystemClock/DefaultHasher + default document codec).
    static opencad::base::Result<Repository> openOrInit(const std::filesystem::path& workingDir);

    bool isValid() const override { return _valid; }
    const std::filesystem::path& root() const { return _root; }
    std::string head() const override { return _head; }
    const std::string& headRef() const { return _head; }

    opencad::base::Status commit(const opencad::core::Document& doc,
                                 std::string message,
                                 std::string author,
                                 Commit* outCommit = nullptr) override;

    opencad::base::Result<std::vector<Commit>> log(int maxCount = 50) const override;

    opencad::base::Status checkout(const std::string& hash, opencad::core::Document* outDoc) const override;

    opencad::base::Result<DiffReport> diff(const std::string& aHash, const std::string& bHash) const override;

private:
    explicit Repository(std::filesystem::path root,
                        std::shared_ptr<opencad::base::platform::IFileSystem> fs,
                        std::shared_ptr<opencad::base::platform::IClock> clock,
                        std::shared_ptr<opencad::base::platform::IHasher> hasher,
                        std::shared_ptr<opencad::storage::IDocumentCodec> codec);

    opencad::base::Status loadRepoState();
    opencad::base::Status saveRepoState() const;

    std::filesystem::path commitsDirPath() const;
    std::filesystem::path snapshotsDirPath() const;

private:
    std::filesystem::path _root;
    bool _valid{false};
    std::string _head;

    std::shared_ptr<opencad::base::platform::IFileSystem> _fs;
    std::shared_ptr<opencad::base::platform::IClock> _clock;
    std::shared_ptr<opencad::base::platform::IHasher> _hasher;
    std::shared_ptr<opencad::storage::IDocumentCodec> _codec;
};

} // namespace opencad::vcs
