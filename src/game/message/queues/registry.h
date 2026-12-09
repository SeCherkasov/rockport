#pragma once
#include <cstddef>
namespace nfs::message {
struct ActionQueue;
// Shared registration storage. Iteration boundaries are read on demand because
// input callbacks may add queues or relocate the backing allocation.
struct ActionQueueRegistry {
    static ActionQueueRegistry& Current();
    ActionQueue** Begin() const;
    static constexpr unsigned kInlineCapacity = 20;
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    void ReleaseOverflow();
#endif
    unsigned Count() const;
    void Register(ActionQueue* queue);
    void Remove(ActionQueue* queue);
    unsigned NextIdentifier() const;
    unsigned NextIdentifierExcluding(const ActionQueue* constructing) const;
    ActionQueue* Find(unsigned configuration, unsigned port) const;
    ActionQueue* FindIdentifier(unsigned identifier) const;

    void** vtable;
    ActionQueue** entries;
    unsigned capacity;
    unsigned count;
};
static_assert(sizeof(ActionQueueRegistry) == 16);
static_assert(offsetof(ActionQueueRegistry, entries) == 4);
static_assert(offsetof(ActionQueueRegistry, capacity) == 8);
static_assert(offsetof(ActionQueueRegistry, count) == 12);
}
