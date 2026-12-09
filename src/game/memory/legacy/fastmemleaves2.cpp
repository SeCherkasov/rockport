#include "game/memory/pools/fast_memory.h"
#include "game/stl/vectors/releasevectorstorage.h"
#include "game/memory/runtime_memory.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



namespace nfs::memory {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x005D64E0: the child's destructor, thiscall, bare `ret`.
// 0x005D7710, 59 bytes. The block at +0x0 is freed (0x00652B10) and the
// pointer cleared; a child at +0x10 is destroyed (0x005D64E0) and pushed
// on the free list headed at 0x00925B30 (gFastMem) inline, as the deleting
// destructor 0x005D70F0 does; +0x10 is cleared either way. thiscall, bare
// `ret`.
void NFS_THISCALL Release_5d7710(void* self) {
    runtime::Release(At<void*>(self, 0x0));
    void* const child = At<void*>(self, 0x10);
    At<void*>(self, 0x0) = nullptr;
    if (child != nullptr) {
        ::nfs::stl::ReleaseFastCountedHandleVectorStorage(child);
        At<void*>(child, 0x0) = NFS_OBJ(fastMemoryPool, .heads[0]);
        NFS_OBJ(fastMemoryPool, .heads[0]) = child;
    }
    At<void*>(self, 0x10) = nullptr;
}

}  // namespace nfs::memory

NFS_BIND_CODE(0x005d7710, nfs::memory::Release_5d7710);
NFS_DIAGNOSTIC_CODE(0x005d7710, nfs::memory::Release_5d7710);
