#include "game/message/queues/registry.h"
#include "game/message/queues/actionqueue.h"
#include "game/array/erase.h"
#include "core/hook.h"
#include "core/original.h"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <limits>

namespace nfs::message {
namespace {
struct RegistryStorage {
    ActionQueueRegistry registry;
    ActionQueue* inlineEntries[ActionQueueRegistry::kInlineCapacity];
};
static_assert(offsetof(RegistryStorage, inlineEntries) == 0x10);
static_assert(sizeof(RegistryStorage) == 0x60);
constinit RegistryStorage storage{};

void Grow(ActionQueueRegistry& registry) {
    constexpr unsigned maxCapacity =
        std::numeric_limits<std::ptrdiff_t>::max() / sizeof(ActionQueue*);
    if (registry.entries == nullptr || registry.count != registry.capacity ||
        registry.capacity == 0 || registry.count >= maxCapacity) {
        std::abort();
    }
    const unsigned capacity = std::min(maxCapacity,
        std::max(registry.count + 1u, registry.capacity + registry.capacity / 2u));
    const auto bytes = capacity * sizeof(ActionQueue*);
    ActionQueue** grown;
    if (registry.entries == storage.inlineEntries) {
        grown = static_cast<ActionQueue**>(std::malloc(bytes));
        if (grown != nullptr) {
            std::memcpy(grown, storage.inlineEntries, registry.count * sizeof(ActionQueue*));
        }
    } else {
        grown = static_cast<ActionQueue**>(std::realloc(registry.entries, bytes));
    }
    if (grown == nullptr) std::abort();
    registry.entries = grown;
    registry.capacity = capacity;
}
}  // namespace

ActionQueueRegistry& ActionQueueRegistry::Current() {
    return storage.registry;
}
ActionQueue** ActionQueueRegistry::Begin() const { return entries; }
unsigned ActionQueueRegistry::Count() const { return count; }
void ActionQueueRegistry::ReleaseOverflow() {
    if (entries != nullptr && entries != storage.inlineEntries) {
        std::free(entries);
        entries = storage.inlineEntries;
    }
}
void ActionQueueRegistry::Register(ActionQueue* queue) {
    if (count >= capacity) Grow(*this);
    entries[count] = queue;
    ++count;
}
void ActionQueueRegistry::Remove(ActionQueue* queue) {
    if (count == 0) return;
    count = static_cast<unsigned>(std::remove(entries, entries + count, queue) - entries);
}
unsigned ActionQueueRegistry::NextIdentifier() const {
    const unsigned held = count;
    ActionQueue** const first = entries;
    ActionQueue** const last = first + held;
    unsigned candidate = 0;
    for (;;) {
        ActionQueue** cursor = first;
        while (cursor != last && (*cursor)->identifier != candidate) ++cursor;
        if (cursor == last) return candidate;
        ++candidate;
    }
}
// BJV3 construction only: never inspect the new object's prior storage.
unsigned ActionQueueRegistry::NextIdentifierExcluding(const ActionQueue* constructing) const {
    const unsigned held = count;
    ActionQueue** const first = entries;
    ActionQueue** const last = first + held;
    unsigned candidate = 0;
    for (;;) {
        ActionQueue** cursor = first;
        while (cursor != last && (*cursor == constructing || (*cursor)->identifier != candidate)) ++cursor;
        if (cursor == last) return candidate;
        ++candidate;
    }
}
ActionQueue* ActionQueueRegistry::Find(unsigned configuration, unsigned port) const {
    ActionQueue** cursor = entries;
    ActionQueue** const last = cursor + count;
    for (; cursor != last; ++cursor) {
        ActionQueue* const queue = *cursor;
        if (queue->configurationKey == configuration && static_cast<unsigned>(queue->port) == port) return queue;
    }
    return nullptr;
}
ActionQueue* ActionQueueRegistry::FindIdentifier(unsigned identifier) const {
    ActionQueue** cursor = entries;
    ActionQueue** const last = cursor + count;
    for (; cursor != last; ++cursor) if ((*cursor)->identifier == identifier) return *cursor;
    return nullptr;
}
}
namespace nfs::init {
void* NFS_THISCALL Enlist_635650(void* self) {
    message::ActionQueueRegistry::Current().Register(static_cast<message::ActionQueue*>(self));
    return self;
}
}
namespace nfs::sweep23 {
unsigned ActionQueue_AssignUniqueID() { return message::ActionQueueRegistry::Current().NextIdentifier(); }
void* FindInWorldList_633c90(unsigned configuration, unsigned port) {
    return message::ActionQueueRegistry::Current().Find(configuration, port);
}
}
namespace nfs::dead {
void* FindByOwner_633c50(const void* identifier) {
    return message::ActionQueueRegistry::Current().FindIdentifier(reinterpret_cast<unsigned>(identifier));
}
}
namespace nfs::message {
void NFS_THISCALL UnregisterActionQueue(ActionQueue* queue) {
    ActionQueueRegistry::Current().Remove(queue);
}
}
NFS_BIND_CODE(0x00635650, nfs::init::Enlist_635650);
NFS_DIAGNOSTIC_CODE(0x00635650, nfs::init::Enlist_635650);
NFS_BIND_CODE(0x00633cd0, nfs::sweep23::ActionQueue_AssignUniqueID);
NFS_DIAGNOSTIC_CODE(0x00633cd0, nfs::sweep23::ActionQueue_AssignUniqueID);
NFS_BIND_CODE(0x00633c90, nfs::sweep23::FindInWorldList_633c90);
NFS_DIAGNOSTIC_CODE(0x00633c90, nfs::sweep23::FindInWorldList_633c90);
NFS_BIND_CODE(0x00633c50, nfs::dead::FindByOwner_633c50);
NFS_DIAGNOSTIC_CODE(0x00633c50, nfs::dead::FindByOwner_633c50);
NFS_BIND_CODE(0x0063ffd0, nfs::message::UnregisterActionQueue);
NFS_DIAGNOSTIC_CODE(0x0063ffd0, nfs::message::UnregisterActionQueue);
NFS_BIND_CODE(0x00643870, nfs::message::UnregisterActionQueue);
NFS_DIAGNOSTIC_CODE(0x00643870, nfs::message::UnregisterActionQueue);
