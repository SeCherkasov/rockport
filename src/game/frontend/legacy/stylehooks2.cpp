#include "core/hook.h"
#include "game/memory/scalar_deleting_storage.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
int Notify_7e8960(void* value);
}  // namespace nfs::frontend



// A member front for Notify_7e8960 (frontend/stylehooks.cpp, belongs next
// to it): the word at +0x0C of the object goes to the hook at +0x1C. Its
// three callers (0x00591F40, 0x00594390, 0x0059AC10) are teardown paths
// of unrelated classes; placed by the hook it feeds.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x007E8960 (Notify_7e8960, ours): cdecl, one word, answer in eax.
using Notify585d00Fn = int(void* value);

// 0x00585D00, 11 bytes. Hands the word at +0x0C to 0x007E8960 and leaves
// its answer in eax. Thiscall, no stack words, bare `ret`.
int NFS_THISCALL NotifyHeld_585d00(void* self) {
    return ::nfs::Named<Notify585d00Fn>(&::nfs::frontend::Notify_7e8960)(At<void*>(self, 0xc));
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00585d00, nfs::frontend::NotifyHeld_585d00);
NFS_DIAGNOSTIC_CODE(0x00585d00, nfs::frontend::NotifyHeld_585d00);
NFS_BIND_CODE(0x00591f40,
            nfs::memory::DeleteOwnedStorage<0x00591f40,
                &nfs::frontend::NotifyHeld_585d00>);
NFS_DIAGNOSTIC_CODE(0x00591f40,
            nfs::memory::DeleteOwnedStorage<0x00591f40,
                &nfs::frontend::NotifyHeld_585d00>);
