#include <windows.h>
#include <cwchar>

int main(int argc, char** argv, char** environment) {
    constexpr wchar_t gamePath[] = L"lib\\rockport-game-x64.dll";
    wchar_t path[32768];
    const DWORD length = GetModuleFileNameW(nullptr, path, ARRAYSIZE(path));
    wchar_t* const separator = length && length < ARRAYSIZE(path) ? std::wcsrchr(path, L'\\') : nullptr;
    if (!separator || path + ARRAYSIZE(path) - (separator + 1) < ARRAYSIZE(gamePath)) {
        MessageBoxW(nullptr, L"Unable to resolve the Rockport installation directory.",
                    L"Rockport", MB_OK | MB_ICONERROR);
        return 1;
    }
    std::wmemcpy(separator + 1, gamePath, ARRAYSIZE(gamePath));
    const HMODULE game = LoadLibraryExW(path, nullptr,
        LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32);
    using GameEntry = int (*)(int, char**, char**);
    const auto entry = game ? reinterpret_cast<GameEntry>(GetProcAddress(game, "RockportMain")) : nullptr;
    if (!entry) {
        MessageBoxW(nullptr, L"Unable to load Rockport or its dependencies from the lib directory.",
                    L"Rockport", MB_OK | MB_ICONERROR);
        return 1;
    }
    return entry(argc, argv, environment);
}
