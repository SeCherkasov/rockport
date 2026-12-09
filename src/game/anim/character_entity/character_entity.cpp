#include "game/world/original_data/world_object_slots.h"
#include "game/anim/resources/animation_library_allocators.h"
#include "game/memory/runtime_memory.h"
#include "game/anim/character_entity/character_entity.h"
#include "game/anim/controllers/character_controller.h"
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
struct Destruction { CBasicCharacterAnimEntity* entity; volatile int stage; };
void PublishBase(void* payload) {
    auto& state = *static_cast<Destruction*>(payload);
    if (state.stage >= 0) {
        state.stage = -1;
        state.entity->table = reinterpret_cast<void**>(NFS_AT(rdata_008934E4));
    }
}
void DestroyMembers(void* payload) {
    auto& state = *static_cast<Destruction*>(payload);
    state.entity->table = reinterpret_cast<void**>(NFS_AT(rdata_00893518));
    state.stage = 0;
    state.entity->Cleanup();
    state.entity->table = reinterpret_cast<void**>(NFS_AT(rdata_008934E4));
    state.stage = -1;
}
}
CBasicCharacterAnimEntity* CBasicCharacterAnimEntity::Initialize() {
    groundSnapEnabled = 1;
    unknown1a = 1;
    table = reinterpret_cast<void**>(NFS_AT(rdata_00893518));
    key = 0;
    flags = 0;
    spaceNode = nullptr;
    model = nullptr;
    controller = nullptr;
    groundHeightKnown = 0;
    attachmentKind = -1;
    unknown24 = 0;
    unknown28 = 0;
    unknown2c = ~0u;
    return this;
}
void CBasicCharacterAnimEntity::Destroy() {
    Destruction state{this, -1};
    platform::RunWithRuntimeCleanup(DestroyMembers, PublishBase, &state);
}
void CBasicCharacterAnimEntity::Cleanup() {
    CAnimCtrl* const held = controller;
    if (held != nullptr) {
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
        CAnimCtrl* const current = controller;
        if (current != nullptr) {
            current->Destroy();
            void* const pool = Global<void*>(NFS_AT(data_0090D9DC));
            CodeAt<PoolFree>(0x00463ca0u)(pool, current);
        }
        controller = nullptr;
    }
    void* const heldModel = model;
    if (heldModel != nullptr) {
        CodeAt<ModelDestroy>(0x00753650u)(heldModel);
        void* const pool = Global<void*>(NFS_AT(worldModelPool));
        CodeAt<PoolFree>(0x00463ca0u)(pool, heldModel);
        model = nullptr;
    }
    CharacterEntitySpace* const heldSpace = spaceNode;
    if (heldSpace != nullptr) CodeAt<Release>(0x007514e0u)(heldSpace);
}
CBasicCharacterAnimEntity* CBasicCharacterAnimEntity::Delete(unsigned value) { return DeleteArgument(value); }
CBasicCharacterAnimEntity* CBasicCharacterAnimEntity::DeleteArgument(const volatile unsigned& value) {
    Destroy();
    const unsigned char flagsByte = *reinterpret_cast<const volatile unsigned char*>(&value);
    if ((flagsByte & 1u) != 0) ::nfs::memory::runtime::Release(this);
    return this;
}
void** CBasicCharacterAnimEntity::PrepareRestart() {
    CAnimCtrl* const held = controller;
    if (held != nullptr) held->cursorWord = 0;
    return table;
}
void CBasicCharacterAnimEntity::Restart(unsigned elapsedWord) {
    using Advance = void NFS_THISCALL(void*, unsigned);
    void** const captured = PrepareRestart();
    (*reinterpret_cast<Advance* volatile*>(reinterpret_cast<unsigned>(captured) + 0x18u))(this, elapsedWord);
}
}  // namespace nfs::anim
