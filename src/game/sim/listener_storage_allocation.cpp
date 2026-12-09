#include "game/sim/listener_storage.h"

#include "game/memory/pools/fast_memory.h"
#include "game/stl/legacy/xlen.h"
#include "platform/runtime_cleanup.h"

namespace nfs::sim {
namespace {
using Word = unsigned __attribute__((may_alias));
unsigned Capacity(const unsigned& cell) {
    return *static_cast<const volatile unsigned*>(&cell);
}
unsigned Count(const void* first, const void* last, unsigned shift) {
    return static_cast<unsigned>(static_cast<int>(
        reinterpret_cast<unsigned>(last) - reinterpret_cast<unsigned>(first)) >> shift);
}
template<class Record> Record* Advance(Record* first, unsigned bytes) {
    return reinterpret_cast<Record*>(reinterpret_cast<unsigned>(first) + bytes);
}
void CopyKeys(const unsigned* first, const unsigned* last, unsigned* destination) {
    unsigned source = reinterpret_cast<unsigned>(first);
    const unsigned stop = reinterpret_cast<unsigned>(last);
    unsigned output = reinterpret_cast<unsigned>(destination);
    while (source != stop) {
        if (output != 0u)
            *reinterpret_cast<volatile Word*>(output) =
                *reinterpret_cast<const volatile Word*>(source);
        source += sizeof(unsigned);
        output += sizeof(unsigned);
    }
}
void CopyListeners(const ListenerRecord* first, const ListenerRecord* last,
                   ListenerRecord* destination) {
    unsigned source = reinterpret_cast<unsigned>(first);
    const unsigned stop = reinterpret_cast<unsigned>(last);
    unsigned output = reinterpret_cast<unsigned>(destination);
    while (source != stop) {
        if (output != 0u) {
            const auto& input = *reinterpret_cast<const volatile ListenerRecord*>(source);
            auto& target = *reinterpret_cast<volatile ListenerRecord*>(output);
            target.source = input.source;
            target.listener = input.listener;
            target.name = input.name;
            target.unknown0c = input.unknown0c;
        }
        source += sizeof(ListenerRecord);
        output += sizeof(ListenerRecord);
    }
}

// Each reservation owns only its fresh buffer while the forward copy runs.
// The allocator word preceding the storage is neither read nor initialized.
template<class Storage, class Record, unsigned Shift>
struct Reservation {
    Storage& storage;
    const unsigned& capacity;
    Record* volatile buffer = nullptr;
    volatile bool armed = false;

    static void Run(void* payload) {
        auto& operation = *static_cast<Reservation*>(payload);
        auto& storage = operation.storage;
        const unsigned wanted = Capacity(operation.capacity);
        if (wanted > (0xffffffffu >> Shift)) stl::ThrowVectorTooLong();
        Record* const initialFirst = storage.first;
        const unsigned room = initialFirst != nullptr
            ? Count(initialFirst, storage.end, Shift) : 0u;
        if (room >= wanted) return;

        Record* const buffer = wanted != 0u
            ? static_cast<Record*>(memory::FastMem::Global().Allocate(wanted << Shift, nullptr))
            : nullptr;
        // The original fifth copy word is read even though the copy ignores it.
        (void)Capacity(operation.capacity);
        Record* const copyLast = storage.last;
        Record* const copyFirst = storage.first;
        operation.buffer = buffer;
        operation.armed = true;
        if constexpr (Shift == 2) CopyKeys(copyFirst, copyLast, buffer);
        else CopyListeners(copyFirst, copyLast, buffer);
        Record* const oldFirst = storage.first;
        operation.armed = false;
        unsigned size = 0u;
        if (oldFirst != nullptr) {
            size = Count(oldFirst, storage.last, Shift);
            const unsigned oldCapacity = Count(oldFirst, storage.end, Shift);
            memory::FastMem::Global().Free(oldFirst, oldCapacity << Shift, nullptr);
        }
        const unsigned capacity = Capacity(operation.capacity);
        Record* const end = Advance(buffer, capacity << Shift);
        Record* const last = Advance(buffer, size << Shift);
        storage.end = end;
        storage.last = last;
        storage.first = buffer;
    }
    static void Cleanup(void* payload) {
        auto& operation = *static_cast<Reservation*>(payload);
        if (operation.armed) {
            operation.armed = false;
            const unsigned capacity = Capacity(operation.capacity);
            Record* const buffer = operation.buffer;
            if (buffer != nullptr)
                memory::FastMem::Global().Free(buffer, capacity << Shift, nullptr);
        }
    }
};
}
void SourceKeyStorage::Reserve(unsigned capacity) { ReserveArgument(capacity); }
void SourceKeyStorage::ReserveArgument(const unsigned& capacity) {
    using Operation = Reservation<SourceKeyStorage, unsigned, 2>;
    Operation operation{*this, capacity};
    platform::RunWithRuntimeCleanup(Operation::Run, Operation::Cleanup, &operation);
}
void ListenerStorage::Reserve(unsigned capacity) { ReserveArgument(capacity); }
void ListenerStorage::ReserveArgument(const unsigned& capacity) {
    using Operation = Reservation<ListenerStorage, ListenerRecord, 4>;
    Operation operation{*this, capacity};
    platform::RunWithRuntimeCleanup(Operation::Run, Operation::Cleanup, &operation);
}
}  // namespace nfs::sim
