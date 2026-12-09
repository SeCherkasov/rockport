#include "game/race/activities/gameplay_activity.h"
#include "game/race/original_data/owned_record_names.h"

#include "core/original.h"
#include "game/memory/pools/fast_memory.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib { void* DefaultValuePtr(unsigned width); }
namespace nfs::file { void NFS_THISCALL PublishNamedRecord_5f6ba0(void* self, int finish); }
namespace nfs::stl {
void** NFS_THISCALL EraseRange_5f3c20(void* tree, void** result, void* first, void* last);
}

namespace nfs::race {

void GameplayActivity::ReleaseHandlerGroups() {
    // This range provider also destroys the vectors held by the nodes.
    auto& tree = static_cast<volatile HandlerTree&>(handlerGroups);
    auto* head = tree.head;
    void* ignored = nullptr;
    stl::EraseRange_5f3c20(&handlerGroups, &ignored, head->left, head);
    head = tree.head;
    if (head != nullptr) {
        memory::FastMem::Global().Free(head, 0x24, nullptr);
    }
    tree.head = nullptr;
    tree.size = 0;
}

void GameplayActivity::ReleaseNextMember(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    const int stage = lifetime.stage;
    lifetime.stage = stage - 1;
    if (stage == 1) {
        lifetime.activity->ReleaseHandlerGroups();
    } else {
        lifetime.activity->object.Destroy();
    }
}

void GameplayActivity::UnwindMembers(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    if (lifetime.stage >= 0) {
        // The cleanup also runs normally; nesting keeps the base cleanup live
        // if releasing the tree throws, and continues after a successful release.
        platform::RunWithRuntimeCleanup(ReleaseNextMember, UnwindMembers, payload);
    }
}

void GameplayActivity::DestroyMembers(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    GameplayActivity* const activity = lifetime.activity;
    void* persistent = activity->object.attributes.ValuePointer(0xe4542e9bu, 0);
    if (persistent == nullptr) {
        persistent = attrib::DefaultValuePtr(1);
    }
    if (*static_cast<const unsigned char*>(persistent) != 0) {
        file::PublishNamedRecord_5f6ba0(activity, 1);
    }
    activity->Flush();
    activity->ClearHandlerGroups();
    // 5f7ca4 changes state1 to state0 before the range/sentinel release.
    lifetime.stage = 0;
    activity->ReleaseHandlerGroups();
    // 5f7cca disarms the base before its explicit destruction.
    lifetime.stage = -1;
    activity->object.Destroy();
}

void GameplayActivity::Destroy() {
    object.vtable = NFS_AT(gameplayActivityBaseTable);
    Lifetime lifetime{this, 1};
    platform::RunWithRuntimeCleanup(DestroyMembers, UnwindMembers, &lifetime);
}

}  // namespace nfs::race
