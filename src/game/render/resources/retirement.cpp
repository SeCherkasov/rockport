#include "game/runtime/flow/launch_flags.h"
#include "game/render/resources/geometry_record_ring.h"
#include "game/memory/pools/pooled_list_nodes.h"
#include "game/containers/linked_list.h"
#include "game/runtime/exit_registry.h"
#include "core/hook.h"
#include "game/render/resources/retirement.h"
#include "core/original.h"
#include "platform/render.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::egami { void Release_7e94f0(void* node); }
namespace nfs::stl { void* NFS_THISCALL ListLinkTail(void*, unsigned value); }

namespace nfs::render {

constinit ResourceLink ResourceRetirement::textureRecords_{};
constinit ResourceLink ResourceRetirement::heldTextureInterfaces_{};

namespace {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
ResourceLink& GeometryRecords() { return Global<ResourceLink>(::nfs::render::GeometryRecordRingAddress()); }
ResourceLink& PendingGeometryInterfaces() { return Global<ResourceLink>(NFS_AT(bss_009877E8)); }

void InitializeResourceRing(ResourceLink& ring) {
    containers::RingLinks::InitializeSentinel(
        reinterpret_cast<containers::RingLinks*>(&ring));
}

void ReleaseGeometryRecords() {
    reinterpret_cast<containers::RingLinks*>(&GeometryRecords())->ClearRuntimeNodes();
}
__attribute__((force_align_arg_pointer))
int InitializeGeometryRecords() {
    InitializeResourceRing(GeometryRecords());
    return runtime::ExitRegistry::RegisterAtExit(&ReleaseGeometryRecords);
}

void ReleasePendingGeometryInterfaces() {
    reinterpret_cast<containers::RingLinks*>(&PendingGeometryInterfaces())->ClearPooled();
}
__attribute__((force_align_arg_pointer))
int InitializePendingGeometryInterfaces() {
    InitializeResourceRing(PendingGeometryInterfaces());
    return runtime::ExitRegistry::RegisterAtExit(&ReleasePendingGeometryInterfaces);
}

void ReleaseTextureRecords() {
    reinterpret_cast<containers::RingLinks*>(&ResourceRetirement::TextureRecords())->ClearRuntimeNodes();
}
__attribute__((force_align_arg_pointer))
int InitializeTextureRecords() {
    InitializeResourceRing(ResourceRetirement::TextureRecords());
    return runtime::ExitRegistry::RegisterAtExit(&ReleaseTextureRecords);
}

void ReleaseHeldTextureInterfaces() {
    reinterpret_cast<containers::RingLinks*>(&ResourceRetirement::HeldTextureInterfaces())->ClearPooled();
}
__attribute__((force_align_arg_pointer))
int InitializeHeldTextureInterfaces() {
    InitializeResourceRing(ResourceRetirement::HeldTextureInterfaces());
    return runtime::ExitRegistry::RegisterAtExit(&ReleaseHeldTextureInterfaces);
}

void ReleaseFully(void* object) {
    while (platform::render::ReleaseObject(object) != 0u) {}
}
void* Payload(ResourceLink* link) {
    return reinterpret_cast<PooledInterfaceNode*>(link)->interface;
}
}  // namespace

void ResourceLink::Unlink() {
    ResourceLink* const after = next;
    ResourceLink* const before = previous;
    before->next = after;
    after->previous = before;
}

ResourceRetirement ResourceRetirement::Current() {
    return {PendingGeometryInterfaces(), HeldTextureInterfaces(),
            GeometryRecords(), TextureRecords()};
}

void ResourceRetirement::RetireTexture(TextureResourceNode& node) {
    void* const held = node.interface;
    if (held == nullptr) return;
    stl::ListLinkTail(&held_, reinterpret_cast<unsigned>(held));
    node.interface = nullptr;
    node.links.Unlink();
}

void ResourceRetirement::RetireGlobalNodes() {
    if (Global<unsigned>(NFS_AT(retailSkipMovies)) == 0u) {
        auto** const owner = Global<TextureResourceNode**>(NFS_AT(bss_00982D1C));
        RetireTexture(**owner);
        Global<void*>(NFS_AT(bss_00982D1C)) = nullptr;
    }
    void* const other = Global<void*>(NFS_AT(bss_00982D18));
    if (other != nullptr) egami::Release_7e94f0(other);
    Global<void*>(NFS_AT(bss_00982D18)) = nullptr;
}

void ResourceRetirement::DrainHeldFrame() {
    if (Global<unsigned char>(NFS_AT(bss_00982AE8)) != 0u) return;
    ResourceLink* node = held_.next;
    for (unsigned taken = 0; node != &held_ && taken < 3u; ++taken) {
        platform::render::ReleaseObject(Payload(node));
        // Release can insert a new head. The held queue deliberately reloads it.
        ResourceLink* const doomed = held_.next;
        doomed->Unlink();
        memory::PooledListNodes::Release(doomed);
        node = held_.next;
    }
}

void ResourceRetirement::DrainPendingFrame() {
    ResourceLink* node = pending_.next;
    for (unsigned taken = 0; node != &pending_ && taken < 3u; ++taken) {
        void* const payload = Payload(node);
        if (payload != nullptr) platform::render::ReleaseObject(payload);
        ResourceLink* const doomed = node;
        // The pending queue follows the current node after Release, unlike held.
        node = node->next;
        doomed->Unlink();
        memory::PooledListNodes::Release(doomed);
    }
}

unsigned ResourceRetirement::UnloadGeometry(GeometryResourceHandle& handle) {
    GeometryResourceRecord* const record = handle.record;
    void* const owned = record->interface;
    if (owned != nullptr) {
        platform::render::ReleaseObject(owned);
        record->interface = nullptr;
    }
    for (int index = 0; index < record->entryCount; ++index) {
        GeometryResourceEntry* const entry = record->entries + index;
        void* const held = entry->interface;
        if (held != nullptr) {
            if (entry->retirementEnabled != 0u) {
                stl::ListLinkTail(&pending_, reinterpret_cast<unsigned>(held));
            }
            // Appending may relocate the table through an allocation callback.
            record->entries[index].interface = nullptr;
        }
    }
    record->links.Unlink();
    handle.record = nullptr;
    return 1u;
}

void ResourceRetirement::DrainRecordsAndPending() {
    while (records_.next != &records_) {
        auto* const record = reinterpret_cast<GeometryResourceRecord*>(records_.next);
        record->links.Unlink();
        void* const owned = record->interface;
        if (owned != nullptr) {
            platform::render::ReleaseObject(owned);
            record->interface = nullptr;
        }
        for (int index = 0; index < record->entryCount; ++index) {
            GeometryResourceEntry* const entry = record->entries + index;
            void* const held = entry->interface;
            if (held != nullptr && entry->retirementEnabled != 0u) {
                platform::render::ReleaseObject(held);
                entry->retirementEnabled = 0u;
                entry->interface = nullptr;
            }
        }
    }
    ResourceLink* node = pending_.next;
    while (node != &pending_) {
        platform::render::ReleaseObject(Payload(node));
        ResourceLink* const doomed = node;
        node = node->next;
        doomed->Unlink();
        memory::PooledListNodes::Release(doomed);
    }
}

void ResourceRetirement::DrainOwnedAndHeld() {
    while (owned_.next != &owned_) {
        auto* const node = reinterpret_cast<TextureResourceNode*>(owned_.next);
        node->links.Unlink();
        void* const held = node->interface;
        if (held != nullptr) {
            ReleaseFully(held);
            node->interface = nullptr;
        }
    }
    owned_.next = &owned_;
    owned_.previous = &owned_;
    while (held_.next != &held_) {
        ReleaseFully(Payload(held_.next));
        ResourceLink* const doomed = held_.next;
        doomed->Unlink();
        memory::PooledListNodes::Release(doomed);
    }
}

}  // namespace nfs::render

NFS_BIND_CODE(0x00888b30, nfs::render::InitializeGeometryRecords);
NFS_DIAGNOSTIC_CODE(0x00888b30, nfs::render::InitializeGeometryRecords);
NFS_BIND_CODE(0x00888b50, nfs::render::InitializePendingGeometryInterfaces);
NFS_DIAGNOSTIC_CODE(0x00888b50, nfs::render::InitializePendingGeometryInterfaces);
NFS_BIND_CODE(0x00888b90, nfs::render::InitializeTextureRecords);
NFS_DIAGNOSTIC_CODE(0x00888b90, nfs::render::InitializeTextureRecords);
NFS_BIND_CODE(0x00888bb0, nfs::render::InitializeHeldTextureInterfaces);
NFS_DIAGNOSTIC_CODE(0x00888bb0, nfs::render::InitializeHeldTextureInterfaces);
