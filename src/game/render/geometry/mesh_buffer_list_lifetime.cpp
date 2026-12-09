#include "game/render/geometry/mesh_buffers.h"
#include "game/memory/pools/slotpool_manager.h"
#include "game/memory/runtime_memory.h"
#include "game/world/scenery/shadow_mesh_builder.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/world/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::render {
void BuildLoadedShadowMeshes(void* section);
void RemoveUnloadedShadowMeshes(void* section);
namespace {
using DeleteObject = void NFS_THISCALL(void*, unsigned);
using SectionCallback = void(void*);

template<class T> volatile T& WordAt(void* base, unsigned offset) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(static_cast<unsigned char*>(base) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    return WordAt<T>(reinterpret_cast<void*>(address), 0);
}
}  // namespace

struct MeshBufferList::Construction {
    MeshBufferListState& list;
    bool active;
};

struct MeshBufferList::HeapConstruction {
    MeshBufferListState* object;
    bool active;
};

void MeshBufferList::InitializeAllocatedList(void* payload) {
    auto& construction = *static_cast<HeapConstruction*>(payload);
    auto* const result = &Initialize(*construction.object);
    Global<MeshBufferListState*>(NFS_AT(bss_00982D10)) = result;
    construction.active = false;
}

void MeshBufferList::ReleaseUnbuiltList(void* payload) {
    auto& construction = *static_cast<HeapConstruction*>(payload);
    if (construction.active) memory::runtime::Release(construction.object);
}

MeshBufferListState* MeshBufferList::Create() {
    auto* const object = static_cast<MeshBufferListState*>(
        memory::runtime::Allocate(sizeof(MeshBufferListState)));
    if (object == nullptr) {
        Global<MeshBufferListState*>(NFS_AT(bss_00982D10)) = nullptr;
        return nullptr;
    }
    HeapConstruction construction{object, true};
    platform::RunWithRuntimeCleanup(InitializeAllocatedList, ReleaseUnbuiltList,
                                    &construction);
    return object;
}

void MeshBufferList::Clear(MeshBufferLink& head) {
    MeshBufferLink* node = head.next;
    while (node != &head) {
        MeshBufferLink* const next = node->next;
        MeshBufferLink* const previous = node->previous;
        previous->next = next;
        next->previous = previous;
        auto* const object = reinterpret_cast<MeshBuffer*>(
            reinterpret_cast<unsigned>(node) - offsetof(MeshBuffer, link));
        if (object != nullptr) {
            void* const dispatch = object->dispatch;
            WordAt<DeleteObject*>(dispatch, 0)(object, 1);
        }
        // Destruction may unlink other objects too.
        node = head.next;
    }
}

void MeshBufferList::CreatePoolAndCallbacks(void* payload) {
    auto& construction = *static_cast<Construction*>(payload);
    construction.list.pool = memory::SlotPoolManager::Current().Create(
        0x50, 40, NFS_AT(rdata_008AFEE8), 0);
    auto& buildCallback = Global<SectionCallback*>(NFS_AT(bss_009A3A40));
    if (buildCallback == nullptr) buildCallback = BuildLoadedShadowMeshes;
    auto& removeCallback = Global<SectionCallback*>(NFS_AT(bss_009A3A44));
    if (removeCallback == nullptr) removeCallback = RemoveUnloadedShadowMeshes;
    construction.active = false;
}

void MeshBufferList::UnwindConstruction(void* payload) {
    auto& construction = *static_cast<Construction*>(payload);
    if (construction.active) Clear(construction.list.head);
}

MeshBufferListState& MeshBufferList::Initialize(MeshBufferListState& list) {
    list.head.next = &list.head;
    list.head.previous = &list.head;
    // Native state 0 protects the list while pool creation registers callbacks.
    Construction construction{list, true};
    platform::RunWithRuntimeCleanup(CreatePoolAndCallbacks, UnwindConstruction,
                                    &construction);
    return list;
}

void MeshBufferList::ClosePool(void* payload) {
    auto& list = *static_cast<MeshBufferListState*>(payload);
    memory::SlotPoolManager::Current().Destroy(list.pool);
    list.pool = nullptr;
}

void MeshBufferList::ClearAfterPool(void* payload) {
    Clear(static_cast<MeshBufferListState*>(payload)->head);
}

void MeshBufferList::Shutdown(MeshBufferListState& list) {
    // Both normal return and native unwind drain the list. On normal return
    // the cleanup boundary deactivates its handler before calling Clear.
    platform::RunWithRuntimeCleanup(ClosePool, ClearAfterPool, &list);
}

MeshBufferListState* MeshBufferList::Destroy(MeshBufferListState& list,
        const volatile unsigned& flags) {
    Shutdown(list);
    if ((flags & 1u) != 0) memory::runtime::Release(&list);
    return &list;
}

struct MeshBufferListEntries {
    static void* Destroy(MeshBufferListState* list, const volatile unsigned* flags) {
        return MeshBufferList::Destroy(*list, *flags);
    }
};

// The loader callbacks discard EAX (73155C / 73093F); both are cdecl1/C3.
void BuildLoadedShadowMeshes(void* section) {
    auto& list = *Global<MeshBufferListState*>(NFS_AT(bss_00982D10));
    world::ShadowMeshBuilder::Build(list.head,
        *static_cast<world::ShadowMeshSection*>(section));
}
void RemoveUnloadedShadowMeshes(void* section) {
    auto& list = *Global<MeshBufferListState*>(NFS_AT(bss_00982D10));
    MeshBufferList::Remove(list.head, *static_cast<MeshBufferKey*>(section));
}

void* NFS_THISCALL ConstructMeshList_6dc430(void* self) {
    return &MeshBufferList::Initialize(*static_cast<MeshBufferListState*>(self));
}
MeshBufferListState* CreateMeshBufferList_6dc510() { return MeshBufferList::Create(); }
void NFS_THISCALL DestroyMeshList_6dc4b0(void* self) {
    MeshBufferList::Shutdown(*static_cast<MeshBufferListState*>(self));
}
void NFS_THISCALL ClearMeshBufferList_6d9a00(void* self) {
    MeshBufferList::Clear(*static_cast<MeshBufferLink*>(self));
}
__attribute__((naked, noinline)) void* NFS_THISCALL DeleteMeshBufferList_6dc570(
        [[maybe_unused]] void* self, [[maybe_unused]] unsigned flags) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tlea 8(%%esp),%%esp\n\tret $4"
                 :: "i"(&MeshBufferListEntries::Destroy));
}
}  // namespace nfs::render

NFS_BIND_CODE(0x006dc430, nfs::render::ConstructMeshList_6dc430);
NFS_DIAGNOSTIC_CODE(0x006dc430, nfs::render::ConstructMeshList_6dc430);
NFS_BIND_CODE(0x006dc4b0, nfs::render::DestroyMeshList_6dc4b0);
NFS_DIAGNOSTIC_CODE(0x006dc4b0, nfs::render::DestroyMeshList_6dc4b0);
NFS_BIND_CODE(0x006d9a00, nfs::render::ClearMeshBufferList_6d9a00);
NFS_DIAGNOSTIC_CODE(0x006d9a00, nfs::render::ClearMeshBufferList_6d9a00);
NFS_BIND_CODE(0x006dc570, nfs::render::DeleteMeshBufferList_6dc570);
NFS_DIAGNOSTIC_CODE(0x006dc570, nfs::render::DeleteMeshBufferList_6dc570);
NFS_BIND_CODE(0x006dc3f0, nfs::render::BuildLoadedShadowMeshes);
NFS_DIAGNOSTIC_CODE(0x006dc3f0, nfs::render::BuildLoadedShadowMeshes);
NFS_BIND_CODE(0x006dc410, nfs::render::RemoveUnloadedShadowMeshes);
NFS_DIAGNOSTIC_CODE(0x006dc410, nfs::render::RemoveUnloadedShadowMeshes);
NFS_BIND_CODE(0x006dc510, nfs::render::CreateMeshBufferList_6dc510);
NFS_DIAGNOSTIC_CODE(0x006dc510, nfs::render::CreateMeshBufferList_6dc510);
