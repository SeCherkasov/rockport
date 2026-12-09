#include "game/runtime/diagnostics/report_hooks.h"
#include "game/runtime/thread_errors.h"
#include "game/thread/runtime_locks.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/runtime/original_data/objects.h"

namespace nfs::runtime {
namespace {
struct __attribute__((may_alias)) ReportHookNode {
    ReportHookNode* volatile previous;
    ReportHookNode* volatile next;
    volatile unsigned registrations;
    void* volatile hook;
};
static_assert(sizeof(ReportHookNode) == 16);
static_assert(offsetof(ReportHookNode, next) == 4);
static_assert(offsetof(ReportHookNode, registrations) == 8);
static_assert(offsetof(ReportHookNode, hook) == 12);
ReportHookNode* volatile& Head() {
    return *OpaqueAt<ReportHookNode* volatile>(NFS_AT(bss_009C530C));
}
struct Change {
    const volatile ReportHookArguments& input;
    ReportHookNode* volatile node = nullptr;
    unsigned reply = 0;
};
void FindExisting(Change& change) {
    change.node = Head();
    while (change.node != nullptr) {
        void* const hook = change.node->hook;
        if (hook == change.input.hook)
            return;
        change.node = change.node->next;
    }
}
void RemoveRegistration(Change& change) {
    if (change.node == nullptr) {
        change.reply = ~0u;
        ThreadErrors::Number() = 22;
        return;
    }
    change.node->registrations = change.node->registrations - 1u;
    change.reply = change.node->registrations;
    if (change.reply != 0u)
        return;
    if (change.node->next != nullptr) {
        ReportHookNode* const next = change.node->next;
        ReportHookNode* const previous = change.node->previous;
        next->previous = previous;
    }
    if (change.node->previous != nullptr) {
        ReportHookNode* const previous = change.node->previous;
        ReportHookNode* const next = change.node->next;
        previous->next = next;
    } else {
        Head() = change.node->next;
    }
    memory::runtime::Release(change.node);
}
void PromoteExisting(Change& change) {
    change.node->registrations = change.node->registrations + 1u;
    change.reply = change.node->registrations;
    if (change.node == Head())
        return;
    if (change.node->next != nullptr) {
        ReportHookNode* const next = change.node->next;
        ReportHookNode* const previous = change.node->previous;
        next->previous = previous;
    }
    ReportHookNode* const previous = change.node->previous;
    ReportHookNode* const next = change.node->next;
    previous->next = next;
    change.node->previous = nullptr;
    change.node->next = Head();
    Head()->previous = change.node;
    Head() = change.node;
}
void AddRegistration(Change& change) {
    if (change.node != nullptr) {
        PromoteExisting(change);
        return;
    }
    change.node = static_cast<ReportHookNode*>(memory::runtime::Allocate(16));
    if (change.node == nullptr) {
        change.reply = ~0u;
        ThreadErrors::Number() = 12;
        return;
    }
    change.node->previous = nullptr;
    change.node->next = Head();
    if (Head() != nullptr)
        Head()->previous = change.node;
    change.node->registrations = 1u;
    change.reply = 1u;
    change.node->hook = change.input.hook;
    Head() = change.node;
}
void ChangeLocked(void* payload) {
    auto& change = *static_cast<Change*>(payload);
    FindExisting(change);
    // Native rereads mode after traversal; it is not the validated snapshot.
    if (change.input.mode == 1)
        RemoveRegistration(change);
    else
        AddRegistration(change);
}
void Unlock(void*) { thread::ThreadRuntimeLocks::Unlock(15); }
}  // namespace

int ReportHooks::SetIncoming(const volatile ReportHookArguments* input) {
    if ((input->mode != 0 && input->mode != 1) || input->hook == nullptr) {
        ThreadErrors::Number() = 22;
        return -1;
    }
    if (thread::ThreadRuntimeLocks::Ensure(15) == 0)
        return -1;
    thread::ThreadRuntimeLocks::Lock(15);
    Change change{*input};
    // Native EH3 state 0 is armed after Lock returns. Its sole finally unlocks
    // on normal return and unwind; allocation/removal adds no separate credit.
    platform::RunWithRuntimeCleanup(ChangeLocked, Unlock, &change);
    return static_cast<int>(change.reply);
}
}  // namespace nfs::runtime
