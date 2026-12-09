#include "game/containers/ordered_tree_sentinels.h"
#include "game/lua/bindings/registry_lifecycle.h"
#include "game/lua/bindings/binding_value_tree.h"

#include "game/memory/legacy/memory.h"
#include "game/message/observer_slots.h"
#include "game/message/queues/actionqueue.h"
#include "platform/runtime_cleanup.h"

namespace nfs::stl {
void** NFS_THISCALL EraseRange_61cc70(void*, void**, void*, void*);
}

namespace nfs::lua {
namespace {
unsigned WordCount(unsigned* end, unsigned* begin) {
    // Native SUB/SAR: preserve wrapping address subtraction and signed shift.
    return static_cast<unsigned>(static_cast<int>(
        reinterpret_cast<unsigned>(end) - reinterpret_cast<unsigned>(begin)) >> 2);
}
void Credit(volatile int& stage, int value) {
    stage = value;
    __asm__ volatile("" ::: "memory");
}
}

struct SubscriptionRegistry::Lifetime {
    SubscriptionRegistry* registry;
    volatile int stage;
};

void SubscriptionRegistry::FreeHandlers() {
    volatile stl::Vector& live = handlers;
    FreeHandlers(live.first);
}

void SubscriptionRegistry::FreeHandlers(unsigned* begin) {
    volatile stl::Vector& live = handlers;
    if (begin != nullptr) {
        const unsigned words = WordCount(live.end, begin);
        memory::PoolFree(begin, words * 4u, nullptr);
    }
    live.first = nullptr;
    live.last = nullptr;
    live.end = nullptr;
}

void SubscriptionRegistry::UnsubscribeHandlers() {
    volatile stl::Vector& live = handlers;
    for (unsigned index = 0;; ++index) {
        unsigned* const begin = live.first;
        if (begin == nullptr || index >= WordCount(live.last, begin)) return;
        message::Unsubscribe(*reinterpret_cast<volatile unsigned*>(begin + index));
    }
}

void SubscriptionRegistry::ClearRecords() {
    BindingValueTree::Clear(records);
}

void SubscriptionRegistry::ReleaseRecords() {
    auto* const head = records.head;
    auto* const first = head->left;
    ReleaseRecords(head, first);
}

void SubscriptionRegistry::ReleaseRecords(containers::OrderedTreeLinks* head,
                                           containers::OrderedTreeLinks* first) {
    void* where;
    stl::EraseRange_61cc70(&records, &where, first, head);
    void* const current = records.head;
    if (current != nullptr) memory::PoolFree(current, 0x24, nullptr);
    records.head = nullptr;
    records.size = 0;
}

void SubscriptionRegistry::ReleasePart(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    const int part = lifetime.stage;
    Credit(lifetime.stage, part - 1);
    if (part == 1) lifetime.registry->FreeHandlers();
    else lifetime.registry->ReleaseRecords();
}

void SubscriptionRegistry::UnwindParts(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    if (lifetime.stage >= 0)
        platform::RunWithRuntimeCleanup(ReleasePart, UnwindParts, payload);
}

void SubscriptionRegistry::ConstructParts(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    auto& registry = *lifetime.registry;
    auto* const allocated = static_cast<containers::OrderedTreeLinks*>(::nfs::containers::AllocateSentinel_60cc50());
    registry.records.head = allocated;
    // The native 0x24-byte sentinel stores its nil flag at +0x21.
    struct Sentinel {
        containers::OrderedTreeLinks links;
        unsigned char payload[0x14];
        unsigned char color;
        unsigned char volatile nil;
        unsigned char padding[2];
    };
    static_assert(sizeof(Sentinel) == 0x24);
    static_assert(offsetof(Sentinel, nil) == 0x21);
    reinterpret_cast<Sentinel*>(allocated)->nil = 1;
    auto* head = registry.records.head;
    head->parent = head;
    head = registry.records.head;
    head->left = head;
    head = registry.records.head;
    head->right = head;
    registry.records.size = 0;
    Credit(lifetime.stage, 0);
    volatile stl::Vector& live = registry.handlers;
    live.first = nullptr;
    live.last = nullptr;
    live.end = nullptr;
    Credit(lifetime.stage, 1);
    message::RegisterActionQueueCallbacks(registry.handlers);
    for (unsigned index = 0;; ++index) {
        unsigned* const begin = live.first;
        if (begin == nullptr || index >= WordCount(live.last, begin)) break;
        // Native reloads begin after the bounds calculation.
        unsigned* const current = live.first;
        const unsigned handler = *reinterpret_cast<volatile unsigned*>(current + index);
        message::SetObserverHandlerValue(handler, 0);
    }
    Credit(lifetime.stage, -1);
}

void SubscriptionRegistry::DestroyParts(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    auto& registry = *lifetime.registry;
    registry.UnsubscribeHandlers();
    registry.FreeHandlers();
    registry.ClearRecords();
    // Keep the second vector release: tree callbacks can repopulate it.
    volatile stl::Vector& live = registry.handlers;
    unsigned* const begin = live.first;
    Credit(lifetime.stage, 0);
    registry.FreeHandlers(begin);
    auto* const head = registry.records.head;
    auto* const first = head->left;
    Credit(lifetime.stage, -1);
    registry.ReleaseRecords(head, first);
}

SubscriptionRegistry* SubscriptionRegistry::Initialize() {
    Lifetime lifetime{this, -1};
    platform::RunWithRuntimeCleanup(ConstructParts, UnwindParts, &lifetime);
    return this;
}

void SubscriptionRegistry::Destroy() {
    Lifetime lifetime{this, 1};
    platform::RunWithRuntimeCleanup(DestroyParts, UnwindParts, &lifetime);
}

}  // namespace nfs::lua
