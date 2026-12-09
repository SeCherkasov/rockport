#include "game/world/original_data/world_object_slots.h"
#include "game/memory/runtime_memory.h"
#include "game/world/spatial/spacenode.h"
#include "game/memory/pools/slotpool.h"
#include "game/anim/world_scene/basic_world_entity.h"
#include "game/anim/world_scene/animation_space.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/anim/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::anim {
namespace {
using Release = void(void*);
using PoolFree = void(void*, void*);
using DestroyModel = void NFS_THISCALL(void*);
using Reset = void NFS_THISCALL(void*);
using AllocateModel = void*(void*);
using ConstructModel = void* NFS_THISCALL(void*, void*, const unsigned*, unsigned);
void* ModelPool() { return *reinterpret_cast<void* volatile*>(NFS_AT(worldModelPool)); }
}

struct CBasicWorldAnimEntity::Destruction {
    CBasicWorldAnimEntity* entity;
    volatile int stage;
    static void Destroy(void* payload) {
        auto& state = *static_cast<Destruction*>(payload);
        state.entity->table = reinterpret_cast<void**>(NFS_AT(rdata_00893544));
        void* const held = state.entity->model;
        state.stage = 0;
        state.entity->ReleaseModel(held);
        state.entity->table = reinterpret_cast<void**>(NFS_AT(rdata_008934E4));
        state.stage = -1;
    }
    static void Unwind(void* payload) {
        auto& state = *static_cast<Destruction*>(payload);
        if (state.stage >= 0) {
            state.stage = -1;
            state.entity->table = reinterpret_cast<void**>(NFS_AT(rdata_008934E4));
        }
    }
};

struct CBasicWorldAnimEntity::Configuration {
    CBasicWorldAnimEntity* entity;
    BasicWorldEntityDefinition* description;
    volatile unsigned* words;
    volatile int stage;
    static void Construct(void* payload) {
        auto& state = *static_cast<Configuration*>(payload);
        void* const allocation = reinterpret_cast<::nfs::memory::SlotPool*>(ModelPool())->Allocate();
        state.words[0] = reinterpret_cast<unsigned>(allocation);
        state.stage = 0;
        void* result = nullptr;
        if (allocation != nullptr) {
            void* const space = state.entity->spaceNode;
            result = CodeAt<ConstructModel>(0x0075a400u)(allocation, space, state.description->modelNames, 1u);
        }
        state.entity->model = result;
        state.stage = -1;
    }
    static void Unwind(void* payload) {
        auto& state = *static_cast<Configuration*>(payload);
        if (state.stage >= 0) {
            state.stage = -1;
            CodeAt<Release>(0x00446570u)(reinterpret_cast<void*>(state.words[0]));
        }
    }
};

CBasicWorldAnimEntity* CBasicWorldAnimEntity::Initialize() {
    table = reinterpret_cast<void**>(NFS_AT(rdata_00893544));
    key = 0;
    flags = 0;
    spaceNode = nullptr;
    model = nullptr;
    placementEnabled = 1;
    return this;
}

void CBasicWorldAnimEntity::ReleaseModel(void* held) {
    if (held != nullptr) {
        CodeAt<DestroyModel>(0x00753650u)(held);
        CodeAt<PoolFree>(0x00463ca0u)(ModelPool(), held);
        model = nullptr;
    }
    void* const space = spaceNode;
    if (space != nullptr) CodeAt<Release>(0x007514e0u)(space);
}
void CBasicWorldAnimEntity::Cleanup() { ReleaseModel(model); }
void CBasicWorldAnimEntity::Destroy() {
    Destruction state{this, -1};
    platform::RunWithRuntimeCleanup(Destruction::Destroy, Destruction::Unwind, &state);
}
bool CBasicWorldAnimEntity::Configure(BasicWorldEntityDefinition* description, void* parent) {
    volatile unsigned words[2] = {reinterpret_cast<unsigned>(description), reinterpret_cast<unsigned>(parent)};
    return ConfigureArguments(words);
}
bool CBasicWorldAnimEntity::ConfigureArguments(volatile unsigned* words) {
    void** const captured = table;
    auto* const reset = *reinterpret_cast<Reset* volatile*>(reinterpret_cast<unsigned>(captured) + 8u);
    reset(this);
    auto* const description = reinterpret_cast<BasicWorldEntityDefinition*>(words[0]);
    key = description->key;
    flags = description->flags;
    [[maybe_unused]] const unsigned unused = description->unknown08;
    AnimationSpace* const created = reinterpret_cast<AnimationSpace*>(world::SpaceNode::Create(nullptr));
    void* const parent = reinterpret_cast<void*>(words[1]);
    spaceNode = created;
    ::nfs::world::SpaceNode::SetParent(
        reinterpret_cast<::nfs::world::SpaceNode*>(created), parent);
    const unsigned currentFlags = flags;
    static_cast<AnimationSpace*>(spaceNode)->flags = currentFlags;
    auto* const held = static_cast<AnimationSpace*>(spaceNode);
    held->SetTransform(description->transform);
    Configuration state{this, description, words, -1};
    platform::RunWithRuntimeCleanup(Configuration::Construct, Configuration::Unwind, &state);
    return true;
}
CBasicWorldAnimEntity* CBasicWorldAnimEntity::Delete(unsigned flags) { return DeleteArgument(flags); }
CBasicWorldAnimEntity* CBasicWorldAnimEntity::DeleteArgument(const volatile unsigned& flags) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0) {
        ::nfs::memory::runtime::Release(this);
    }
    return this;
}
}  // namespace nfs::anim
