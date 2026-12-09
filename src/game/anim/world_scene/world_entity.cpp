#include "game/world/original_data/world_object_slots.h"
#include "game/anim/resources/animation_library_allocators.h"
#include "game/anim/directory/directory.h"
#include "core/hook.h"
#include "game/memory/release_transport.h"
#include "game/memory/scalar_deleting_entry.h"
#include "game/memory/runtime_memory.h"
#include "game/anim/world_scene/world_entity.h"
#include "game/anim/controllers/world_controller.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/anim/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::anim {
namespace {
template<class T> T volatile& Global(unsigned address) { return *reinterpret_cast<T volatile*>(address); }
using Release = void(void*);
using TaggedRelease = void(void*, unsigned);
using PoolFree = void(void*, void*);
using ModelDestroy = void NFS_THISCALL(void*);
struct Destruction { CWorldAnimEntity* entity; volatile int stage; };
void PublishBase(void* payload) {
    auto& state = *static_cast<Destruction*>(payload);
    if (state.stage >= 0) {
        state.stage = -1;
        state.entity->table = reinterpret_cast<void**>(NFS_AT(rdata_008934E4));
    }
}
void DestroyMembers(void* payload) {
    auto& state = *static_cast<Destruction*>(payload);
    state.entity->table = reinterpret_cast<void**>(NFS_AT(rdata_00893544, 0x30));
    state.stage = 0;
    state.entity->Cleanup();
    state.entity->table = reinterpret_cast<void**>(NFS_AT(rdata_008934E4));
    state.stage = -1;
}
// This prefix is shared by the abstract scene entity and its world base.
struct SceneEntityDispatch { void** table; };

__attribute__((naked, noipa))
unsigned NFS_THISCALL SceneEntityDefaultSlot8(const SceneEntityDispatch*) {
    asm volatile("xorl %%eax, %%eax\n\tret" ::: "eax", "cc");
}

__attribute__((naked, noipa))
void NFS_THISCALL RestoreSceneEntityBase(SceneEntityDispatch*) {
    asm volatile("movl $%c[table],(%%ecx)\n\tret"
                 : : [table] "i"(NFS_AT(rdata_008934E4)) : "memory");
}

__attribute__((naked, noipa))
SceneEntityDispatch* NFS_THISCALL DeleteSceneEntityBase(SceneEntityDispatch*, unsigned) {
    NFS_DELETE_AFTER_BASE_DISPATCH(NFS_AT(rdata_008934E4), &memory::runtime::ReleaseUnspecified);
}

__attribute__((naked, noipa))
SceneEntityDispatch* NFS_THISCALL DeleteWorldEntityBase(SceneEntityDispatch*, unsigned) {
    NFS_DELETE_AFTER_BASE_DISPATCH(NFS_AT(rdata_00893544, 0x28), &memory::runtime::ReleaseUnspecified);
}

}  // namespace

CWorldAnimEntity* CWorldAnimEntity::Initialize() {
    table = reinterpret_cast<void**>(NFS_AT(rdata_00893544, 0x30));
    key = 0;
    flags = 0;
    spaceNode = nullptr;
    model = nullptr;
    controller = nullptr;
    kind = 0;
    return this;
}
void CWorldAnimEntity::Destroy() {
    Destruction state{this, -1};
    platform::RunWithRuntimeCleanup(DestroyMembers, PublishBase, &state);
}
void CWorldAnimEntity::ReleaseController(CWorldAnimCtrl* held) {
    void* const samples = held->samples;
    held->poseSource = nullptr;
    if (samples != nullptr) {
        ::nfs::memory::runtime::Release(samples);
        held->samples = nullptr;
    }
    void* const matrices = held->matrices;
    held->matrixCount = 0;
    if (matrices != nullptr) {
        ::nfs::anim::ReadAnimationReleaser<TaggedRelease>()(matrices, 0x40u);
        held->matrices = nullptr;
    }
    held->unknown30 = 0;
    controller->Cleanup();
    CWorldAnimCtrl* const current = controller;
    if (current != nullptr) {
        current->Destroy();
        Global<unsigned>(NFS_AT(data_0090DA8C)) = Global<unsigned>(NFS_AT(data_0090DA8C)) - 1u;
        void* const pool = WorldAnimInstanceDirectory::Shared().pools[3];
        CodeAt<PoolFree>(0x00463ca0u)(pool, current);
    }
    controller = nullptr;
}
void CWorldAnimEntity::Cleanup() {
    CWorldAnimCtrl* const held = controller;
    if (held != nullptr) ReleaseController(held);
    WorldEntityModel* const heldModel = model;
    if (heldModel != nullptr) {
        CodeAt<ModelDestroy>(0x00753650u)(heldModel);
        void* const pool = Global<void*>(NFS_AT(worldModelPool));
        CodeAt<PoolFree>(0x00463ca0u)(pool, heldModel);
        model = nullptr;
    }
    WorldEntitySpace* const heldSpace = spaceNode;
    if (heldSpace != nullptr) CodeAt<Release>(0x007514e0u)(heldSpace);
}
CWorldAnimEntity* CWorldAnimEntity::Delete(unsigned value) { return DeleteArgument(value); }
CWorldAnimEntity* CWorldAnimEntity::DeleteArgument(const volatile unsigned& value) {
    Destroy();
    const unsigned char flagsByte = *reinterpret_cast<const volatile unsigned char*>(&value);
    if ((flagsByte & 1u) != 0) {
        Global<unsigned>(NFS_AT(data_0090D9F0)) = Global<unsigned>(NFS_AT(data_0090D9F0)) - 1u;
        void* const pool = WorldAnimInstanceDirectory::Shared().pools[0];
        CodeAt<PoolFree>(0x00463ca0u)(pool, this);
    }
    return this;
}
}  // namespace nfs::anim

NFS_BIND_CODE(0x004463a0, nfs::anim::RestoreSceneEntityBase);
NFS_DIAGNOSTIC_CODE(0x004463a0, nfs::anim::RestoreSceneEntityBase);
NFS_BIND_CODE(0x004463d0, nfs::anim::DeleteSceneEntityBase);
NFS_DIAGNOSTIC_CODE(0x004463d0, nfs::anim::DeleteSceneEntityBase);
NFS_BIND_CODE(0x00446a70, nfs::anim::DeleteWorldEntityBase);
NFS_DIAGNOSTIC_CODE(0x00446a70, nfs::anim::DeleteWorldEntityBase);

NFS_BIND_CODE(0x004463c0, nfs::anim::SceneEntityDefaultSlot8);
NFS_DIAGNOSTIC_CODE(0x004463c0, nfs::anim::SceneEntityDefaultSlot8);
