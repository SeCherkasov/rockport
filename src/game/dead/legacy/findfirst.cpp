#include "platform/files.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::file {
}  // namespace nfs::file



namespace nfs::sweep53 {

namespace {

template <typename T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}

template <typename T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline char* Bytes(void* base, unsigned offset) {
    return static_cast<char*>(base) + offset;
}

// A byte copy that stays a byte copy. The barrier inside the loop is what
// keeps -O3 from recognising the shape and emitting a call to strcpy, which
// would not link and, if it did, would not exist beside the game.
inline void CopyString(char* dst, const char* src) {
    unsigned char c;
    do {
        c = static_cast<unsigned char>(*src++);
        *dst++ = static_cast<char>(c);
        __asm__ volatile("" ::: "memory");
    } while (c != 0);
}

}  // namespace

// ---------------------------------------------------------------------------
// The file layer: search paths, the device a path belongs to, the name cache,
// and the two wrappers over FindFirstFile/FindNextFile.
// ---------------------------------------------------------------------------

// 0x007f083a. FindFirstFileA into the game's own three-word record: attributes
// at 0, size at +4, handle at +8 and the name from +0xc.
bool FindFirst_7f083a(const char* pattern, void* record) {
    using FindFirstFileFn = void* NFS_STDCALL(const char*, void*);

    unsigned char found[0x140];
    void* const handle = ::nfs::platform::files::FindFirst(pattern, found);
    if (handle == reinterpret_cast<void*>(0xffffffffu)) {
        At<unsigned>(record, 8u) = 0xffffffffu;
        return false;
    }
    At<unsigned>(record, 0u) = At<unsigned>(found, 0u);       // dwFileAttributes
    At<void*>(record, 8u) = handle;
    At<unsigned>(record, 4u) = At<unsigned>(found, 0x20u);    // nFileSizeLow
    CopyString(Bytes(record, 0xcu), reinterpret_cast<const char*>(found + 0x2c));
    return true;
}
// 0x007f0895. FindNextFileA into the same record, reusing the handle at +8.
bool FindNext_7f0895(void* record) {
    using FindNextFileFn = int NFS_STDCALL(void*, void*);

    unsigned char found[0x140];
    if (::nfs::platform::files::FindNext(At<void*>(record, 8u), found) == 0) {
        return false;
    }
    At<unsigned>(record, 0u) = At<unsigned>(found, 0u);
    At<unsigned>(record, 4u) = At<unsigned>(found, 0x20u);
    CopyString(Bytes(record, 0xcu), reinterpret_cast<const char*>(found + 0x2c));
    return true;
}

}  // namespace nfs::sweep53

NFS_BIND_CODE(0x007f083a, nfs::sweep53::FindFirst_7f083a);
NFS_DIAGNOSTIC_CODE(0x007f083a, nfs::sweep53::FindFirst_7f083a);
NFS_BIND_CODE(0x007f0895, nfs::sweep53::FindNext_7f0895);
NFS_DIAGNOSTIC_CODE(0x007f0895, nfs::sweep53::FindNext_7f0895);
