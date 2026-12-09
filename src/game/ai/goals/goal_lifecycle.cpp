#include "game/ai/goals/goal.h"
#include "game/memory/legacy/memory.h"
#include "platform/runtime_cleanup.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::ai {
namespace {
using DeleteAction = void NFS_THISCALL(void*, unsigned);
struct __attribute__((may_alias)) ActionLifetime { DeleteAction* volatile destroy; };
struct __attribute__((may_alias)) DeletableAction { ActionLifetime* volatile table; };
struct Destruction { Goal* goal; volatile int stage; };
void FreeNode(GoalActionNode* node) {
    ::nfs::memory::FastMemFree(::nfs::memory::kFastMem, node, 12u, nullptr);
}
void ClearNodes(Goal* goal, volatile int* disarm) {
    GoalActionNode* head = goal->actions.head;
    GoalActionNode* node = head->next;
    head->next = head;
    head = goal->actions.head;
    head->previous = head;
    GoalActionNode* end = goal->actions.head;
    if (disarm != nullptr) *disarm = -1;
    goal->actions.size = 0;
    while (node != end) {
        GoalActionNode* const next = node->next;
        FreeNode(node);
        node = next;
        end = goal->actions.head;
    }
}
void ReleaseList(void* payload) {
    auto& state = *static_cast<Destruction*>(payload);
    if (state.stage >= 0) {
        state.stage = -1;
        using Release = void NFS_THISCALL(GoalActionList*);
        CodeAt<Release>(0x00433710u)(&state.goal->actions);
    }
}
void DestroyGoal(void* payload) {
    auto& state = *static_cast<Destruction*>(payload);
    Goal* const goal = state.goal;
    goal->vtable = NFS_AT(rdata_0089293C, 0x1e4);
    GoalActionNode* const head = goal->actions.head;
    GoalActionNode* node = head->next;
    GoalActionNode* end = head;
    state.stage = 0;
    while (node != end) {
        auto* const action = reinterpret_cast<DeletableAction*>(node->action);
        if (action != nullptr) action->table->destroy(action, 1u);
        node = node->next;
        end = goal->actions.head;
    }
    ClearNodes(goal, nullptr);
    goal->installed = nullptr;
    ClearNodes(goal, &state.stage);
    GoalActionNode* const finalHead = goal->actions.head;
    if (finalHead != nullptr) FreeNode(finalHead);
    goal->actions.head = nullptr;
}
}  // namespace
void Goal::Destroy() {
    Destruction state{this, -1};
    platform::RunWithRuntimeCleanup(DestroyGoal, ReleaseList, &state);
}
}  // namespace nfs::ai
