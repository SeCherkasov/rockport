#include "game/render/geometry/render_pools.h"
#include "game/race/status/race_publication.h"
#include "game/containers/word_range.h"
#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"
#include "game/anim/original_data/objects.h"
#include "game/frontend/original_data/objects.h"
#include "game/render/original_data/objects.h"
#include "game/world/original_data/objects.h"
#include "game/memory/pools/slotpool_manager.h"
#include "game/memory/pools/pooled_list_nodes.h"
#include "game/memory/runtime_memory.h"
#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



namespace nfs::memory {

void HeapFree(void* block);
}  // namespace nfs::memory

namespace nfs::shape15 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// The same slot, the same tag, in front of a fill rather than a copy.
template <auto Target>
unsigned* ForwardFillDropTag(unsigned* dest, unsigned count,
                             const unsigned* value) {
    return Target(dest, count, value);
}

// A global let go and cleared. Which function lets it go is the only thing that
// differs between the copies, and both of them are ours already, so both are
// reached by name.
template <auto Global, auto Target>
void ReleaseGlobal() {
    Target(*reinterpret_cast<void**>(Global.Address()));
    *reinterpret_cast<void**>(Global.Address()) = nullptr;
}

// A global singleton destroyed and cleared: the destructor first, through ecx,
// then the memory. The clearing happens either way -- the branch skips only the
// two calls -- so an empty global is written empty again.
//
// The freeing goes to 0x007c7250 rather than to the five-byte relay that stands
// in front of it in six of the seven copies. That relay is one we have replaced
// with a jump of our own, and an OriginalAt on it would come back here; the
// relay does nothing but jump, so its far end is the same call one hop earlier.
template <auto Global, unsigned Destructor>
void DestroyGlobal() {
    void* const object = *reinterpret_cast<void**>(Global.Address());
    if (object != nullptr) {
        CodeAt<void NFS_THISCALL(void*)>(Destructor)(object);
        ::nfs::memory::runtime::Release(object);
    }
    *reinterpret_cast<void**>(Global.Address()) = nullptr;
}

// A circular list emptied: every node is unlinked from its two neighbours and
// then let go, and the head is read again each time round rather than followed,
// because letting a node go is free to move what the head points at.
template <auto Target>
void NFS_THISCALL ClearRing(void* self) {
    void* node = At<void*>(self, 0);
    while (node != self) {
        void* const next = At<void*>(node, 0);
        void* const previous = At<void*>(node, 4);
        At<void*>(previous, 0) = next;
        At<void*>(next, 4) = previous;
        Target(node);
        node = At<void*>(self, 0);
    }
}

}  // namespace nfs::shape15

namespace {

NFS_BIND_CODE(0x00425bf0, nfs::shape15::ForwardFillDropTag<&::nfs::containers::FillWords>);
NFS_DIAGNOSTIC_CODE(0x00425bf0, nfs::shape15::ForwardFillDropTag<&::nfs::containers::FillWords>);
NFS_BIND_CODE(0x0044d600, nfs::shape15::ClearRing<&::nfs::memory::PooledListNodes::Release>);
NFS_DIAGNOSTIC_CODE(0x0044d600, nfs::shape15::ClearRing<&::nfs::memory::PooledListNodes::Release>);
NFS_BIND_CODE(0x004fcd20, nfs::shape15::ReleaseGlobal<
    ::nfs::render::kTexturePackPool, &::nfs::memory::SlotPoolManager::DestroyCurrent>);
NFS_DIAGNOSTIC_CODE(0x004fcd20, nfs::shape15::ReleaseGlobal<
    ::nfs::render::kTexturePackPool, &::nfs::memory::SlotPoolManager::DestroyCurrent>);
NFS_BIND_CODE(0x00569ca0, nfs::shape15::ReleaseGlobal<NFS_COPY_LOCATION(bss_0091CF2C), &::nfs::memory::HeapFree>);
NFS_DIAGNOSTIC_CODE(0x00569ca0, nfs::shape15::ReleaseGlobal<NFS_COPY_LOCATION(bss_0091CF2C), &::nfs::memory::HeapFree>);

}  // namespace
