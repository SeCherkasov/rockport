#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
int NFS_THISCALL IndexOfWidget_7a7580(void* self, unsigned hash);
}  // namespace nfs::frontend



// The index of the selected entry; frontend/selectionmessages.cpp asks it.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x00515EF0 (frontend/movie.cpp): cdecl, one word, answers the entry.
using Entry7a75e0Fn = void*(void* key);
// 0x007A7580: one word, `ret 0x4`, maps a hash to 1..5 or 0. It never reads
// ecx; the original loads it with the object all the same.
using Index7a75e0Fn = int NFS_THISCALL(void* self, unsigned hash);

}  // namespace

// 0x007A75E0, 36 bytes. Finds the entry for the key at +0x10
// (0x00515EF0) and answers the index 0x007A7580 gives its word at +0x10,
// or 0 without an entry. Thiscall, no stack words, bare `ret`.
int NFS_THISCALL SelectedIndex_7a75e0(void* self) {
    void* const entry =
        ::nfs::CodeAt<Entry7a75e0Fn>(0x00515ef0u)(At<void*>(self, 0x10));
    if (entry == nullptr) {
        return 0;
    }
    return ::nfs::Named<Index7a75e0Fn>(&::nfs::frontend::IndexOfWidget_7a7580)(
        self, At<unsigned>(entry, 0x10));
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007a75e0, nfs::frontend::SelectedIndex_7a75e0);
NFS_DIAGNOSTIC_CODE(0x007a75e0, nfs::frontend::SelectedIndex_7a75e0);
