#pragma once

#include <cstring>
#include <limits>

namespace nfs::platform::detail {
// Own every string independently: game putenv replaces/frees entries through
// the game allocator. Host environment storage must never enter that family.
template <class Allocate, class Release>
char** CopyEnvironment(char** source, Allocate allocate, Release release) {
    unsigned count = 0;
    if (source != nullptr) {
        while (source[count] != nullptr) {
            if (count == std::numeric_limits<unsigned>::max() / sizeof(char*) - 1)
                return nullptr;
            ++count;
        }
    }
    auto** result = static_cast<char**>(allocate((count + 1) * sizeof(char*)));
    if (result == nullptr) return nullptr;
    unsigned used = 0;
    for (unsigned i = 0; i < count; ++i) {
        // Windows drive-current-directory entries are not getenv variables.
        if (source[i][0] == '=') continue;
        const auto length = std::strlen(source[i]);
        char* text = nullptr;
        if (length < std::numeric_limits<unsigned>::max())
            text = static_cast<char*>(allocate(static_cast<unsigned>(length + 1)));
        if (text == nullptr) {
            while (used != 0) release(result[--used]);
            release(result);
            return nullptr;
        }
        std::memcpy(text, source[i], length + 1);
        result[used++] = text;
    }
    result[used] = nullptr;
    return result;
}
}  // namespace nfs::platform::detail
