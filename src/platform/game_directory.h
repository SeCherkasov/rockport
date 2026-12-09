#pragma once

#include <filesystem>

namespace nfs::platform {

// Resolve the installed assets before the game file system is initialized
// (0x007EE0CA). Prefer data/GLOBAL beside the executable, then GLOBAL beside it.
// This boot service owns no game records and accepts native host pointers.
bool EnterGameDirectory();
std::filesystem::path BundledAssetPath(const std::filesystem::path& filename);

}  // namespace nfs::platform
