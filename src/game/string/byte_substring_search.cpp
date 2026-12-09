#include "game/string/byte_string.h"
#include "core/hook.h"

namespace nfs::str::bytes {

const char* FindSubstring(const char* text, const char* pattern) {
    if (pattern[0] == '\0') {
        return text;
    }
    for (const char* candidate = text; *candidate != '\0'; ++candidate) {
        unsigned matched = 0;
        while (pattern[matched] != '\0' && candidate[matched] == pattern[matched]) {
            ++matched;
        }
        if (pattern[matched] == '\0') {
            return candidate;
        }
    }
    return nullptr;
}

}  // namespace nfs::str::bytes

NFS_BIND_CODE(0x007c6610, nfs::str::bytes::FindSubstring);
NFS_DIAGNOSTIC_CODE(0x007c6610, nfs::str::bytes::FindSubstring);
