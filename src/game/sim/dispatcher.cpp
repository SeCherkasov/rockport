#include "game/sim/dispatcher.h"
#include "game/memory/legacy/memory.h"
#include "core/hook.h"
#include "game/sim/interface_registry.h"
#include "game/memory/byte_memory.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sim {
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
using Word = unsigned __attribute__((may_alias));
struct __attribute__((may_alias)) Listener {
    using Hear = void NFS_THISCALL(void*, void*);
    Hear** table;
};
struct __attribute__((may_alias)) EventView {
    unsigned char unknown_00[0x1c];
    unsigned flags;
    unsigned char unknown_20[0x1c];
    unsigned source;
    unsigned char unknown_40[0xc];
    unsigned secondSource;
};
static_assert(offsetof(EventView, source) == 0x3c);
static_assert(offsetof(EventView, secondSource) == 0x4c);
}

struct SimulationDispatcher::Operation {
    SimulationDispatcher* dispatcher;
    volatile int stage;
};
SimulationDispatcher* SimulationDispatcher::Current() {
    return static_cast<SimulationDispatcher*>(NFS_OBJ(bss_00988ECC));
}
// 0x006EB920: the native unwind table also clears the published dispatcher.
void SimulationDispatcher::ClearCurrent() { NFS_OBJ(bss_00988ECC) = nullptr; }

void SimulationDispatcher::ReleaseCredit(void* payload) {
    auto& operation = *static_cast<Operation*>(payload);
    const int stage = operation.stage;
    operation.stage = stage - 1;
    if (stage == 2) operation.dispatcher->records.Release(4, nullptr);
    else if (stage == 1) operation.dispatcher->keys.Release(2, nullptr);
    else ClearCurrent();
}
void SimulationDispatcher::ReleaseRemaining(void* payload) {
    if (static_cast<Operation*>(payload)->stage >= 0)
        platform::RunWithRuntimeCleanup(ReleaseCredit, ReleaseRemaining, payload);
}
void SimulationDispatcher::InitializeStorage(void* payload) {
    auto& operation = *static_cast<Operation*>(payload);
    auto* const dispatcher = operation.dispatcher;
    NFS_OBJ(bss_00988ECC) = dispatcher;
    operation.stage = 0;
    auto& keys = static_cast<volatile SimulationDispatcher*>(dispatcher)->keys;
    keys.first = nullptr;
    keys.last = nullptr;
    keys.end = nullptr;
    auto& records = static_cast<volatile SimulationDispatcher*>(dispatcher)->records;
    records.first = nullptr;
    records.last = nullptr;
    records.end = nullptr;
    // Native state2 owns records, then keys, then the published reference.
    operation.stage = 2;
    dispatcher->sourceKeys.Reserve(0xa0u);
    dispatcher->listeners.Reserve(0x100u);
    operation.stage = -1;
}
SimulationDispatcher* SimulationDispatcher::Initialize(void* storage) {
    Operation operation{static_cast<SimulationDispatcher*>(storage), -1};
    platform::RunWithRuntimeCleanup(InitializeStorage, ReleaseRemaining, &operation);
    return operation.dispatcher;
}
void SimulationDispatcher::DestroyStorage(void* payload) {
    auto& operation = *static_cast<Operation*>(payload);
    auto* const dispatcher = operation.dispatcher;
    // On a records-release failure only keys and the reference remain owned.
    operation.stage = 1;
    dispatcher->records.Release(4, nullptr);
    operation.stage = 0;
    dispatcher->keys.Release(2, nullptr);
    operation.stage = -1;
    ClearCurrent();
}
void SimulationDispatcher::Destroy() {
    Operation operation{this, -1};
    platform::RunWithRuntimeCleanup(DestroyStorage, ReleaseRemaining, &operation);
}
void SimulationDispatcher::AddListenerArguments(const ListenerArguments& arguments) {
    const auto& incoming = static_cast<const volatile ListenerArguments&>(arguments);
    const unsigned listener = incoming.listener;
    const unsigned source = incoming.source;
    void* const last = static_cast<volatile SimulationDispatcher*>(this)->records.last;
    void* const first = static_cast<volatile SimulationDispatcher*>(this)->records.first;
    const ListenerRecordRange range(static_cast<ListenerRecord*>(first),
                                     static_cast<ListenerRecord*>(last));
    if (range.Find(source, listener) != last) return;
    const ListenerRecord record{source, reinterpret_cast<void*>(incoming.listener),
                                 incoming.name, 0u};
    void* const where = range.UpperSource(record.source);
    listeners.Insert(static_cast<ListenerRecord*>(where), 1u, record);
}
void SimulationDispatcher::AddListener(unsigned listener, unsigned source, unsigned name) {
    const ListenerArguments arguments{listener, source, name};
    AddListenerArguments(arguments);
}
void SimulationDispatcher::RemoveRecords(unsigned source, unsigned listener) {
    auto& storage = static_cast<volatile SimulationDispatcher*>(this)->records;
    void* const end = storage.last;
    void* const first = storage.first;
    RemoveRecordsRange(source, listener, first, end);
}
void SimulationDispatcher::RemoveRecordsRange(unsigned source, unsigned listener,
                                              void* first, void* end) {
    auto& storage = static_cast<volatile SimulationDispatcher*>(this)->records;
    const ListenerRecordRange range(static_cast<ListenerRecord*>(first),
                                     static_cast<ListenerRecord*>(end));
    ListenerRecord* const kept = range.Remove(source, listener);
    void* const last = storage.last;
    if (kept != last) {
        // Erasing the tail copies an empty range; the kept end is the result.
        storage.last = kept;
    }
}
void SimulationDispatcher::RemoveListener(unsigned listener, unsigned source) {
    RemoveRecords(source, listener);
}
void SimulationDispatcher::ForgetSourceArgument(const unsigned& source) {
    auto& storage = static_cast<volatile SimulationDispatcher*>(this)->keys;
    void* const end = storage.last;
    void* const found = ListenerRecordRange::LowerKey(
        static_cast<unsigned*>(storage.first), static_cast<unsigned*>(end), source);
    const unsigned next = reinterpret_cast<unsigned>(found) + 4u;
    const unsigned bytes = (reinterpret_cast<unsigned>(end) - next) & ~3u;
    memory::Copy(found, reinterpret_cast<void*>(next), bytes);
    // Capture the key and record range before publishing the shortened keys.
    const unsigned capturedSource = *static_cast<const volatile unsigned*>(&source);
    auto& recordStorage = static_cast<volatile SimulationDispatcher*>(this)->records;
    void* const recordEnd = recordStorage.last;
    void* const recordFirst = recordStorage.first;
    storage.last = reinterpret_cast<void*>(reinterpret_cast<unsigned>(storage.last) - 4u);
    RemoveRecordsRange(capturedSource, 0u, recordFirst, recordEnd);
}
void SimulationDispatcher::ForgetSource(unsigned source) { ForgetSourceArgument(source); }
void SimulationDispatcher::NotifyArguments(const NotificationArguments& arguments) {
    const auto& incoming = static_cast<const volatile NotificationArguments&>(arguments);
    auto& storage = static_cast<volatile SimulationDispatcher*>(this)->records;
    const unsigned source = incoming.source;
    void* const end = storage.last;
    void* const first = storage.first;
    void* const found = ListenerRecordRange(static_cast<ListenerRecord*>(first),
                                            static_cast<ListenerRecord*>(end))
                            .LowerSource(source);
    if (found == end) return;
    auto* record = static_cast<volatile ListenerRecord*>(found);
    void* const event = incoming.event;
    while (record->source == source) {
        auto* const listener = static_cast<Listener*>(record->listener);
        listener->table[0](listener, event);
        record = reinterpret_cast<volatile ListenerRecord*>(
            reinterpret_cast<unsigned>(record) + sizeof(ListenerRecord));
        if (record == storage.last) return;
    }
}
void SimulationDispatcher::Notify(unsigned source, void* event) {
    const NotificationArguments arguments{source, event};
    NotifyArguments(arguments);
}
void SimulationDispatcher::RemoveObjectListener(unsigned listener, void* object) {
    RemoveObjectListenerArgument(listener, object);
}
void SimulationDispatcher::RemoveObjectListenerArgument(const unsigned& listener,
                                                       void* object) {
    void* const registry = reinterpret_cast<void**>(object)[1];
    auto* const face = static_cast<Word*>(
        static_cast<InterfaceRegistry*>(registry)->Find(CodeAddress(0x00402830u)));
    const unsigned source = *static_cast<const volatile Word*>(&face[2]);
    const unsigned capturedListener = *static_cast<const volatile unsigned*>(&listener);
    Current()->RemoveListener(capturedListener, source);
}
void SimulationDispatcher::Publish(void* event) {
    auto* const dispatcher = Current();
    if (dispatcher == nullptr) return;
    const auto* const view = static_cast<const volatile EventView*>(event);
    dispatcher->Notify(view->source, event);
    if ((view->flags & 7u) != 1u) return;
    const unsigned second = view->secondSource;
    if (second != 0u) dispatcher->Notify(second, event);
}
}  // namespace nfs::sim

namespace nfs::sim { void NFS_THISCALL Destroy_6f8ce0(void*); }

namespace nfs::sim {
// 0x006F8D80: native4; flags remain by value across destruction.
__attribute__((force_align_arg_pointer))
void* NFS_THISCALL SimulationDispatcher::Delete(void* storage, unsigned flags) {
    ::nfs::sim::Destroy_6f8ce0(storage);
    if ((flags & 1) != 0 && storage != nullptr) {
        memory::FastMemFree(memory::kFastMem, storage, 0x20, nullptr);
    }
    return storage;
}
} // namespace nfs::sim

NFS_BIND_CODE(0x006f8d80, nfs::sim::SimulationDispatcher::Delete);
NFS_DIAGNOSTIC_CODE(0x006f8d80, nfs::sim::SimulationDispatcher::Delete);

NFS_BIND_CODE(0x006eb920, nfs::sim::SimulationDispatcher::ClearCurrent);
NFS_DIAGNOSTIC_CODE(0x006eb920, nfs::sim::SimulationDispatcher::ClearCurrent);
