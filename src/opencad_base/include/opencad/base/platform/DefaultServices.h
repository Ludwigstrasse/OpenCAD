#pragma once

#include <memory>

namespace opencad::base::platform {

class IClock;
class IFileSystem;
class IHasher;

std::shared_ptr<IFileSystem> makeStdFileSystem();
std::shared_ptr<IClock> makeSystemClock();

// Prefers Boost SHA1 if available (OPENCAD_HAS_BOOST=1). Falls back to built-in SHA-256.
std::shared_ptr<IHasher> makeDefaultHasher();

} // namespace opencad::base::platform
