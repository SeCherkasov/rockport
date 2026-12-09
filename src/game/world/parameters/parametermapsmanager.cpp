#include "game/memory/runtime_memory.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/file/legacy/file.h"
#include "game/memory/legacy/memory.h"
#include "game/memory/pools/objpool.h"
#include "game/string/string.h"
#include "game/world/parameters/parametermapsmanager.h"
#include "game/containers/intrusive_list_disposal.h"
#include "game/world/parameters/parameter_map_registry_storage.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep19 {
void NFS_THISCALL ParameterAccessor_SetLayer(void* self, void* owner);
}  // namespace nfs::sweep19
namespace nfs::world {
void NFS_THISCALL Destroy_75c1e0(void* self);
void NFS_THISCALL Unload_75a5e0(void* self);
}  // namespace nfs::world



// ParameterMapsManager, zWorld.obj.

namespace nfs::world {
namespace detail {
constinit ParameterMapRegistryStorage parameterMapRegistryStorage{};
}  // namespace detail

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

struct __attribute__((may_alias)) LayerLifetimeView {
    containers::RingLinks links;
    unsigned char unk_08[0x18];
    containers::IntrusiveObjectList accessors;
};
static_assert(offsetof(LayerLifetimeView, links) == 0);
static_assert(offsetof(LayerLifetimeView, accessors) == 0x20);

using LayerLifecycle = void NFS_THISCALL(void*);

void UnlinkLayer(void* next, void* previous) {
    static_cast<volatile containers::RingLinks*>(previous)->next = next;
    static_cast<volatile containers::RingLinks*>(next)->previous = previous;
}

void NFS_THISCALL ReleaseLayerRing(containers::RingLinks* ring) {
    auto* const head = static_cast<volatile containers::RingLinks*>(ring);
    for (void* layer = head->next; layer != ring; layer = head->next) {
        auto* const links = static_cast<volatile containers::RingLinks*>(layer);
        void* const previous = links->previous;
        void* const next = links->next;
        UnlinkLayer(next, previous);
        Named<LayerLifecycle>(&Destroy_75c1e0)(layer);
        memory::runtime::Release(layer);
    }
}

void NFS_THISCALL DestroyParameterMapsManager(containers::RingLinks* ring) {
    auto* const head = static_cast<volatile containers::RingLinks*>(ring);
    for (void* layer = head->next; layer != ring; layer = head->next) {
        auto* const fields = static_cast<LayerLifetimeView*>(layer);
        auto* const links = static_cast<volatile containers::RingLinks*>(&fields->links);
        void* const next = links->next;
        void* const previous = links->previous;
        UnlinkLayer(next, previous);
        Named<LayerLifecycle>(&Unload_75a5e0)(layer);
        fields->accessors.Clear();
        memory::runtime::Release(layer);
    }
    // Native 75C888 still enters the base destructor even if the ring is empty.
    ReleaseLayerRing(ring);
}

}  // namespace

void ReleaseParameterMapRegistry() {
    DestroyParameterMapsManager(Opaque(&ParameterMapRegistryState().loadedMaps));
}

// 0x007586B0, 64 bytes. ParameterMapsManager::GetDataForLayer: walks the
// ring whose head is this object (next at +0x0) for the node whose layer
// record at +0x8 (null counting as key 0) begins with the key; the
// accessor (second argument) then takes that node (ParameterAccessor::
// SetLayer 0x00758600, thiscall, `ret 0x4`) and the answer is true;
// false when no node matches. The third argument is never read.
// Thiscall, `ret 0xC`.
using Layer7586b0SetFn = void NFS_THISCALL(void* accessor, void* node);

// The answer is a whole word, as the original's `mov eax,1` / `xor eax,eax`:
// its callers test eax, not al, and a bool left the upper bytes to chance.
int NFS_THISCALL GetDataForLayer_7586b0(void* self, int key, void* accessor,
                                        int unused) {
    auto* const maps = static_cast<::nfs::world::ParameterMapsManager*>(self);
    (void)unused;
    for (void* node = maps->field_0; node != self;
         node = At<void*>(node, 0x0)) {
        int* const record = At<int*>(node, 0x8);
        const int layer = record != nullptr ? *record : 0;
        if (layer == key) {
            ::nfs::Named<Layer7586b0SetFn>(&::nfs::sweep19::ParameterAccessor_SetLayer)(accessor, node);
            return 1;
        }
    }
    return 0;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x007586b0, nfs::world::GetDataForLayer_7586b0);
NFS_DIAGNOSTIC_CODE(0x007586b0, nfs::world::GetDataForLayer_7586b0);

namespace nfs::sweep19 {
namespace {
template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

using ThisOnlyFn = void NFS_THISCALL(void*);

}  // namespace

// 0x0075C2B0. Empties a ring twice: once releasing every node through
// 0x0075A5E0, once unlinking, tearing down through 0x0075C1E0 and freeing.
// See the file comment on 0x00652B00.
void NFS_THISCALL ParameterMapsManager_UnloadAllLayers(void* self) {
    auto* const maps = static_cast<::nfs::world::ParameterMapsManager*>(self);
    void* node = maps->field_0;
    while (node != self) {
        ::nfs::Named<ThisOnlyFn>(&::nfs::world::Unload_75a5e0)(node);
        node = At<void*>(node, 0x0);
    }
    ::nfs::world::ReleaseLayerRing(static_cast<containers::RingLinks*>(self));
}

}  // namespace nfs::sweep19

NFS_BIND_CODE(0x0075c2b0, nfs::sweep19::ParameterMapsManager_UnloadAllLayers);
NFS_DIAGNOSTIC_CODE(0x0075c2b0, nfs::sweep19::ParameterMapsManager_UnloadAllLayers);

NFS_BIND_CODE(0x0075c440, nfs::world::ReleaseLayerRing);
NFS_DIAGNOSTIC_CODE(0x0075c440, nfs::world::ReleaseLayerRing);
NFS_BIND_CODE(0x0075c7f0, nfs::world::DestroyParameterMapsManager);
NFS_DIAGNOSTIC_CODE(0x0075c7f0, nfs::world::DestroyParameterMapsManager);
