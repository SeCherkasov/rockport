#include "game/render/geometry/render_pools.h"
#include "game/race/original_data/owned_record_names.h"
#include "game/render/particles/emittergroup.h"
#include "game/world/collision/collision_world_publication.h"
#include "game/race/placements/gameplay_trigger.h"

#include "core/original.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/memory/pools/fast_memory.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

namespace nfs::render {
void NFS_THISCALL Destroy_5094c0(void*);
}
namespace nfs::sweep04 { void NFS_THISCALL ReleaseAndUnregister_782ee0(void*); }

namespace nfs::race {
namespace {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

void ReleaseGroup(void* group) {
    render::Destroy_5094c0(group);
    using Free = void(void*, void*);
    CodeAt<Free>(0x00463ca0)(Global<void*>(::nfs::render::kEmitterGroupPool.Address()), group);
}
}

void GameplayTrigger::ReleaseReferences(unsigned* first) {
    auto& storage = *static_cast<volatile stl::Vector*>(&references);
    if (first != nullptr) {
        const unsigned bytes = (reinterpret_cast<unsigned>(storage.end) -
                                reinterpret_cast<unsigned>(first)) & ~3u;
        memory::FastMem::Global().Free(first, bytes, nullptr);
    }
    storage.first = nullptr;
    storage.last = nullptr;
    storage.end = nullptr;
}

void GameplayTrigger::ReleaseNextMember(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    const int stage = lifetime.stage;
    lifetime.stage = stage - 1;
    GameplayTrigger* const trigger = lifetime.trigger;
    switch (stage) {
    case 2:
        trigger->ReleaseReferences(static_cast<volatile stl::Vector*>(&trigger->references)->first);
        break;
    case 1:
        sweep04::ReleaseAndUnregister_782ee0(&trigger->placement);
        break;
    case 0:
        trigger->object.Destroy();
        break;
    }
}

void GameplayTrigger::UnwindMembers(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    while (lifetime.stage >= 0) {
        platform::RunWithRuntimeCleanup(ReleaseNextMember, UnwindMembers, payload);
    }
}

void GameplayTrigger::ReleaseEmitters() {
    auto& storage = *static_cast<volatile GameplayTrigger*>(this);
    for (unsigned index = 0; index < 2; ++index) {
        void* const first = storage.emitterGroups[index];
        if (first != nullptr) {
            reinterpret_cast<::nfs::render::EmitterGroup*>(first)->ClearCompletionCallback();
            void* const again = storage.emitterGroups[index];
            if (again != nullptr) {
                ReleaseGroup(again);
            }
        }
    }
    storage.emitterGroups[0] = nullptr;
    storage.emitterGroups[1] = nullptr;
}

void GameplayTrigger::DestroyMembers(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    auto* const trigger = lifetime.trigger;
    auto& storage = *static_cast<volatile GameplayTrigger*>(trigger);
    storage.object.vtable = NFS_AT(gameplayTriggerBaseTable);
    const unsigned registered = storage.placement.unk_4c;
    lifetime.stage = 2;
    if (registered != 0) {
        using Remove = void NFS_THISCALL(void*, void*);
        CodeAt<Remove>(0x00785430)(::nfs::world::CollisionWorld().root, &trigger->placement);
        storage.placement.unk_4c = 0;
    }
    storage.placement.flags &= ~0x100u;
    trigger->ReleaseEmitters();
    storage.active = 0;
    // This second native loop does not clear the slots. Keep its fresh reads
    // separate from ReleaseEmitters, which has its own two final stores.
    for (unsigned index = 0; index < 2; ++index) {
        void* const first = storage.emitterGroups[index];
        if (first != nullptr) {
            reinterpret_cast<::nfs::render::EmitterGroup*>(first)->ClearCompletionCallback();
            void* const again = storage.emitterGroups[index];
            if (again != nullptr) {
                ReleaseGroup(again);
            }
        }
    }
    WorldIcon* const icon = storage.icon;
    if (icon != nullptr) {
        auto* const manager = attrib::GameplayManager::Current();
        const unsigned count = manager->field_2bc;
        if (count != 0) {
            void* const* const entries = manager->field_2c4;
            for (unsigned index = 0; index < count; ++index) {
                if (entries[index] == icon) {
                    manager->RemoveIcon(index);
                    break;
                }
            }
        }
        storage.icon = nullptr;
    }
    // Lower the stage before each explicit member destructor, just as the
    // native unwind map does when a destructor itself throws.
    unsigned* const first = storage.references.first;
    lifetime.stage = 1;
    trigger->ReleaseReferences(first);
    lifetime.stage = 0;
    sweep04::ReleaseAndUnregister_782ee0(&trigger->placement);
    lifetime.stage = -1;
    trigger->object.Destroy();
}

void GameplayTrigger::Destroy() {
    Lifetime lifetime{this, nullptr, -1};
    platform::RunWithRuntimeCleanup(DestroyMembers, UnwindMembers, &lifetime);
}

}  // namespace nfs::race
