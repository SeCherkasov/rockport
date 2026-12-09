#include "core/paths.h"

#include <windows.h>

#include <cstdio>

namespace nfs {

void PathNextToModule(const char* filename, char* out, unsigned size) {
    if (!size) return;
    const DWORD length = GetModuleFileNameA(nullptr, out, size);
    if (length && length < size) {
        char* slash = nullptr;
        for (char* p = out; *p != '\0'; ++p) {
            if (*p == '\\' || *p == '/') {
                slash = p;
            }
        }
        if (slash != nullptr) {
            snprintf(slash + 1, size - static_cast<unsigned>(slash + 1 - out),
                     "%s", filename);
            return;
        }
    }
    snprintf(out, size, "%s", filename);
}

}  // namespace nfs
