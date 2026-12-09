#include "game/race/activities/gameplay_activity.h"
#include "game/race/original_data/owned_record_names.h"

#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

namespace nfs::race {

void GameplayActivity::ConstructMembers(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    GameplayActivity* const activity = lifetime.activity;
    activity->object.vtable = NFS_AT(gameplayActivityBaseTable);
    activity->dispatchKey = 0;
    activity->activeHandlerKey = 0;

    using Node = stl::TreeNode<stl::Node24Vector::Value>;
    Node* head = HandlerTree::AllocateSentinel<stl::Node24Vector>();
    auto& tree = static_cast<volatile HandlerTree&>(activity->handlerGroups);
    tree.head = head;
    static_cast<volatile Node*>(head)->is_nil = 1;
    head = tree.head;
    static_cast<volatile Node*>(head)->parent = head;
    head = tree.head;
    static_cast<volatile Node*>(head)->left = head;
    head = tree.head;
    static_cast<volatile Node*>(head)->right = head;
    tree.size = 0;
    // 5f9c02/5f9c92 arm the completed tree before the flag stores and Activate.
    lifetime.stage = 1;
    activity->running = 0;
    activity->luaRegistered = 0;
    activity->Activate();
    lifetime.stage = -1;
}

GameplayActivity* GameplayActivity::Initialize(const unsigned* description) {
    object.Initialize(description, 0);
    // State0 starts only after the base constructor has returned.
    Lifetime lifetime{this, 0};
    platform::RunWithRuntimeCleanup(ConstructMembers, UnwindMembers, &lifetime);
    return this;
}

GameplayActivity* GameplayActivity::InitializeCopy(attrib::CollectionHandle* source) {
    object.InitializeCopy(source, 0);
    Lifetime lifetime{this, 0};
    platform::RunWithRuntimeCleanup(ConstructMembers, UnwindMembers, &lifetime);
    return this;
}

}  // namespace nfs::race
