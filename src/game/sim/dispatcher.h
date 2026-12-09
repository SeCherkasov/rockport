#pragma once

#include "core/original.h"
#include "game/containers/vector_storage.h"
#include "game/sim/listener_storage.h"
#include <cstddef>

namespace nfs::sim {
struct __attribute__((may_alias)) ListenerArguments {
    unsigned listener;
    unsigned source;
    unsigned name;
};
struct __attribute__((may_alias)) NotificationArguments {
    unsigned source;
    void* event;
};

// The two allocator words belong to the embedding vectors. Initialization
// leaves them intact; storage owns the keys and sixteen-byte listener records.
struct __attribute__((may_alias)) SimulationDispatcher {
    unsigned unknown_allocator00;
    union { containers::VectorStorage keys; SourceKeyStorage sourceKeys; };
    unsigned unknown_allocator10;
    union { containers::VectorStorage records; ListenerStorage listeners; };

    static SimulationDispatcher* Current();
    static void ClearCurrent();
    static SimulationDispatcher* Initialize(void* storage);
    void Destroy();
    static void* NFS_THISCALL Delete(void* storage, unsigned flags);
    void AddListener(unsigned listener, unsigned source, unsigned name);
    void AddListenerArguments(const ListenerArguments& arguments);
    void RemoveListener(unsigned listener, unsigned source);
    void ForgetSource(unsigned source);
    void ForgetSourceArgument(const unsigned& source);
    void Notify(unsigned source, void* event);
    void NotifyArguments(const NotificationArguments& arguments);
    static void RemoveObjectListener(unsigned listener, void* object);
    static void RemoveObjectListenerArgument(const unsigned& listener, void* object);
    static void Publish(void* event);

private:
    struct Operation;
    static void InitializeStorage(void* operation);
    static void DestroyStorage(void* operation);
    static void ReleaseCredit(void* operation);
    static void ReleaseRemaining(void* operation);
    void RemoveRecords(unsigned source, unsigned listener);
    void RemoveRecordsRange(unsigned source, unsigned listener, void* first, void* end);
};
static_assert(sizeof(SimulationDispatcher) == 0x20);
static_assert(offsetof(SimulationDispatcher, keys) == 4);
static_assert(offsetof(SimulationDispatcher, records) == 0x14);
static_assert(offsetof(SimulationDispatcher, sourceKeys) == 4);
static_assert(offsetof(SimulationDispatcher, listeners) == 0x14);
static_assert(sizeof(ListenerArguments) == 12);
static_assert(sizeof(NotificationArguments) == 8);
}  // namespace nfs::sim
