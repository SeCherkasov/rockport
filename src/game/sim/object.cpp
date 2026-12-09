#include "core/original_data/shared/simulation_dispatch_tables.h"
#include "game/sim/object.h"
#include "game/stl/vectors/releasevectorstorage.h"
#include "core/hook.h"
#include "game/memory/legacy/memory.h"
#include "game/sim/registered_interface.h"
#include "core/opaque.h"

#include "game/sim/system.h"
#include "game/sim/tasks/task_queue.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"
#include "game/sim/original_data/objects.h"

namespace nfs::sim {
namespace {
unsigned volatile& InstanceCount() {
    return *reinterpret_cast<unsigned volatile*>(NFS_AT(bss_00988EC8));
}
InterfaceRegistry* Registry(SimObject* object) {
    return reinterpret_cast<InterfaceRegistry*>(
        reinterpret_cast<unsigned>(object) + offsetof(SimObject, interfaceRegistry));
}
struct Lifetime {
    SimObject* object;
    unsigned kind;
    bool constructing;
    volatile int stage = -1;
    void* volatile result = nullptr;
};
void ReleaseRemaining(void*);
void ReleaseCredit(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    if (state.stage >= 1) {
        state.stage = 0;
        reinterpret_cast<RegisteredInterface*>(state.object)->Release();
    } else if (state.stage >= 0) {
        state.stage = -1;
        void* const registry = state.constructing || state.object != nullptr
            ? Registry(state.object) : nullptr;
        static_cast<InterfaceRegistry*>(registry)->Release();
    }
}
void ReleaseRemaining(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    // RuntimeCleanup also invokes its cleanup on normal completion, so each
    // successful action continues the descending native credit ladder.
    if (state.stage >= 0) {
        platform::RunWithRuntimeCleanup(ReleaseCredit, ReleaseRemaining, payload);
    }
}
void ConstructObject(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    SimObject* const object = state.object;
    void* const registry = Registry(object);
    InterfaceRegistry::Initialize(registry, state.kind + 2u);
    void* const firstRegistry = object != nullptr ? registry : nullptr;
    state.stage = 0;
    RegisteredInterface::InitializeObject(object, firstRegistry);
    RegisteredInterface* const tasks = &object->taskInterface;
    state.stage = 1;
    RegisteredInterface::InitializeTasks(tasks, registry);
    InstanceCount() = InstanceCount() + 1u;
    tasks->table = NFS_AT(simObjectTaskDispatch);
    object->table = NFS_AT(simObjectDispatch);
    object->taskCount = 0;
    object->serviceCount = 0;
    state.stage = -1;
}
// The empty registry tail leaves incoming EAX untouched. Carry the preceding
// RemoveInterface reply into that physical boundary without interpreting it.
void* DestroyRegistry(void* registry, void* inherited) {
    asm volatile("call %P2"
                 : "+a"(inherited), "+c"(registry)
                 : "i"(&::nfs::stl::ReleaseFastEightByteVectorStorageWithReply)
                 : "edx", "cc", "memory", "st", "st(1)", "st(2)",
                   "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return inherited;
}
void DestroyObject(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    SimObject* const object = state.object;
    RegisteredInterface* const tasks = &object->taskInterface;
    object->table = NFS_AT(simObjectDispatch);
    tasks->table = NFS_AT(simObjectTaskDispatch);
    InstanceCount() = InstanceCount() - 1u;
    void* const taskRegistry = tasks->registry;
    state.stage = 1;
    tasks->table = NFS_AT(sharedUnitAndBaseInterface, 4u);
    static_cast<InterfaceRegistry*>(taskRegistry)->Remove(tasks);
    void* const firstRegistry = object->registrationList;
    state.stage = 0;
    object->table = NFS_AT(sharedUnitAndBaseInterface, 4u);
    state.result = static_cast<InterfaceRegistry*>(firstRegistry)->Remove(object);
    state.stage = -1;
    state.result = DestroyRegistry(Registry(object), state.result);
}
}  // namespace

SimObject* SimObject::Initialize(void* storage, unsigned kind) {
    auto* const object = static_cast<SimObject*>(storage);
    Lifetime state{object, kind, true};
    platform::RunWithRuntimeCleanup(ConstructObject, ReleaseRemaining, &state);
    return object;
}
void SimObject::Destroy() {
    DestroyResult();
}
void* SimObject::DestroyResult() {
    Lifetime state{this, 0, false};
    platform::RunWithRuntimeCleanup(DestroyObject, ReleaseRemaining, &state);
    return state.result;
}
void* SimObject::AddTaskEncoded(const void* key, unsigned levelBits,
                               unsigned rateBits, unsigned flags) {
    const unsigned keyWord = reinterpret_cast<unsigned>(key);
    return AddTaskArguments(keyWord, levelBits, rateBits, flags);
}
void* SimObject::AddTaskArguments(const unsigned& key, const unsigned& level,
                                 const unsigned& rate, const unsigned& flags) {
    const unsigned address = Opaque(reinterpret_cast<unsigned>(this));
    const unsigned receiver = address != 0u ? address + 8u : 0u;
    const unsigned capturedFlags = *reinterpret_cast<const volatile unsigned*>(&flags);
    const unsigned capturedRate = *reinterpret_cast<const volatile unsigned*>(&rate);
    const unsigned capturedKey = *reinterpret_cast<const volatile unsigned*>(&key);
    const unsigned capturedLevel = *reinterpret_cast<const volatile unsigned*>(&level);
    SimSystem* const system =
        *reinterpret_cast<SimSystem* const volatile*>(NFS_AT(bss_009885E0));
    const unsigned token = system->AddTaskEncoded(
        reinterpret_cast<const unsigned*>(capturedKey), capturedLevel,
        receiver, capturedRate, capturedFlags);
    if (token != 0) taskCount = taskCount + 1u;
    return reinterpret_cast<void*>(token);
}
void SimObject::RemoveTask(const void* token) {
    if (token == nullptr) return;
    taskCount = taskCount - 1u;
    TaskQueue::CancelToken(reinterpret_cast<unsigned>(token));
}
void SimObject::CloseService(void* service) {
    auto* const current = static_cast<ObjectService*>(service);
    if (current == nullptr) return;
    serviceCount = serviceCount - 1u;
    if (current->closed != 1u) {
        ObjectServiceTable* const table = current->table;
        current->closed = 1;
        table->close(current);
    }
}

// 0x006F24E0: native callers supply four-byte stack alignment.
__attribute__((force_align_arg_pointer))
void* NFS_THISCALL SimObject::Delete(void* storage, unsigned flags) {
    static_cast<SimObject*>(storage)->Destroy();
    if ((flags & 1) != 0 && storage != nullptr) {
        memory::FastMemFree(memory::kFastMem, storage, 0x2c, nullptr);
    }
    return storage;
}
}  // namespace nfs::sim

NFS_BIND_CODE(0x006f24e0, nfs::sim::SimObject::Delete);
NFS_DIAGNOSTIC_CODE(0x006f24e0, nfs::sim::SimObject::Delete);
