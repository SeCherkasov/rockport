#include "platform/game_directory.h"

#include "core/log.h"

#include <filesystem>
#include <system_error>

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace nfs::platform {
namespace {

bool ExecutableDirectory(std::filesystem::path& directory) {
#ifdef _WIN32
    // Read the process image, rather than this module: the same boot service
    // can be linked into the executable or its native module library.
    wchar_t path[32768];
    const DWORD length = GetModuleFileNameW(nullptr, path, 32768);
    if (length == 0 || length >= 32768) {
        LogError("Windows startup: could not resolve the executable path (%lu)",
                 GetLastError());
        return false;
    }
    directory = std::filesystem::path(path).parent_path();
#else
    char path[4096];
    const auto length = readlink("/proc/self/exe", path, sizeof(path));
    if (length <= 0 || static_cast<std::size_t>(length) >= sizeof(path)) {
        LogError("Linux startup: could not resolve the executable path");
        return false;
    }
    directory = std::filesystem::path(path, path + length).parent_path();
#endif
    return true;
}

bool HasGameFiles(const std::filesystem::path& directory) {
    std::error_code error;
    return std::filesystem::is_directory(directory / "GLOBAL", error);
}

}  // namespace

std::filesystem::path BundledAssetPath(const std::filesystem::path& filename) {
    std::filesystem::path executable;
    if (!ExecutableDirectory(executable)) return {};
    return executable / "assets" / filename;
}

bool EnterGameDirectory() {
    std::filesystem::path executable;
    if (!ExecutableDirectory(executable)) return false;
    std::filesystem::path game = executable / "data";
    if (!HasGameFiles(game)) game = executable;
    if (!HasGameFiles(game)) {
        LogError("Game assets not found next to executable or in data/");
        return false;
    }
    std::error_code error;
    std::filesystem::current_path(game, error);
    if (error) {
        LogError("Game startup: could not enter %s (%d)",
                 game.string().c_str(), error.value());
        return false;
    }
    LogInfo("Game assets %s", game.string().c_str());
    return true;
}

}  // namespace nfs::platform
