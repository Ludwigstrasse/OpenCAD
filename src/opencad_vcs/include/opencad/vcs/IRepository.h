#pragma once

#include <opencad/base/Status.h>

#include <opencad/core/Document.h>

#include <opencad/vcs/Commit.h>
#include <opencad/vcs/Diff.h>

#include <string>
#include <vector>

namespace opencad::vcs {

// Interface boundary so UI / automation can mock repositories (in-memory, remote, etc.)
class IRepository {
public:
    virtual ~IRepository() = default;

    virtual bool isValid() const = 0;
    virtual std::string head() const = 0;

    virtual opencad::base::Status commit(const opencad::core::Document& doc,
                                         std::string message,
                                         std::string author,
                                         Commit* outCommit = nullptr) = 0;

    virtual opencad::base::Result<std::vector<Commit>> log(int maxCount = 50) const = 0;
    virtual opencad::base::Status checkout(const std::string& hash, opencad::core::Document* outDoc) const = 0;
    virtual opencad::base::Result<DiffReport> diff(const std::string& aHash, const std::string& bHash) const = 0;
};

} // namespace opencad::vcs
