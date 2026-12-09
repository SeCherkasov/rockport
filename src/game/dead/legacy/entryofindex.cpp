#include "core/hook.h"
#include "game/frontend/legacy/eastereggs.h"

namespace nfs::dead {

// 0x004624D0. Two walks over the same string and nothing kept from either: the
// first runs to the terminator, the second starts over and runs to it again,
// and the answer is a null pointer whichever way the walks went. MSVC left both
// loops standing, so they are written here with a barrier on each cursor --
// without it the compiler is free to see what the original's author did not,
// which is that neither walk is read.
void* bFunkDoesServerExist(const char* text) {
    if (*text == 0) {
        return nullptr;
    }
    const volatile char* cursor = text;
    while (*(cursor + 1) != 0) {
        ++cursor;
    }
    cursor = text;
    while (*(cursor + 1) != 0) {
        ++cursor;
    }
    return nullptr;
}

}  // namespace nfs::dead

NFS_BIND_CODE(0x004624d0, nfs::dead::bFunkDoesServerExist);
NFS_DIAGNOSTIC_CODE(0x004624d0, nfs::dead::bFunkDoesServerExist);
