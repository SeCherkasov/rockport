#include "game/world/triggers/world_publication.h"
#include "game/memory/runtime_memory.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::world {
void NFS_THISCALL DeleteRefs_781bf0(void* self, void* trigger);
}  // namespace nfs::world



// ReleaseAndUnregister, zWorld2.obj.

namespace nfs::sweep04 {

namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<unsigned char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        reinterpret_cast<const unsigned char*>(self) + offset);
}

}  // namespace

// 0x00782EE0. Releases self[0x18] through the relay at 0x00652B10 (bypassed
// to its target, 0x007C7250) unless bit 0x10000 of self[0x10] is set, then
// unregisters self from the global list at 0x0091CF90+0x10... actually the
// registry pointer itself, via the already-original remover at 0x00781BF0.
void NFS_THISCALL ReleaseAndUnregister_782ee0(void* self) {
    if ((At<unsigned>(self, 0x10u) & 0x10000u) == 0u) {
        void* const held = At<void*>(self, 0x18u);
        if (held != nullptr) {
            ::nfs::memory::runtime::Release(held);
        }
    }
    void* const registry = NFS_OBJ(publishedWorldTriggerManager);
    if (registry != nullptr) {
        using RemoveFn = void NFS_THISCALL(void*, void*);
        ::nfs::Named<RemoveFn>(&::nfs::world::DeleteRefs_781bf0)(registry, self);
    }
}

}  // namespace nfs::sweep04

NFS_BIND_CODE(0x00782ee0, nfs::sweep04::ReleaseAndUnregister_782ee0);
NFS_DIAGNOSTIC_CODE(0x00782ee0, nfs::sweep04::ReleaseAndUnregister_782ee0);
