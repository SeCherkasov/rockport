#include "game/sim/listener_storage.h"

#include "game/memory/pools/fast_memory.h"
#include "game/stl/legacy/xlen.h"
#include "platform/runtime_cleanup.h"

namespace nfs::sim {
namespace {
constexpr unsigned kRecordBytes = sizeof(ListenerRecord);
constexpr unsigned kMaxRecords = 0x0fffffffu;
unsigned Address(const void* pointer) { return reinterpret_cast<unsigned>(pointer); }
ListenerRecord* Record(unsigned address) { return reinterpret_cast<ListenerRecord*>(address); }
ListenerRecord* Advance(ListenerRecord* pointer, unsigned bytes) {
    return Record(Address(pointer) + bytes);
}
unsigned Distance(ListenerRecord* first, ListenerRecord* last) {
    return static_cast<unsigned>(static_cast<int>(Address(last) - Address(first)) >> 4);
}
unsigned Size(ListenerRecord* first, ListenerStorage& storage) {
    return first != nullptr ? Distance(first, storage.last) : 0u;
}
void Transfer(ListenerRecord* destination, const ListenerRecord* source) {
    const auto& input = *static_cast<const volatile ListenerRecord*>(source);
    auto& target = *static_cast<volatile ListenerRecord*>(destination);
    target.source = input.source;
    target.listener = input.listener;
    target.name = input.name;
    target.unknown0c = input.unknown0c;
}
ListenerRecord* Copy(ListenerRecord* first, ListenerRecord* last,
                     ListenerRecord* destination) {
    while (first != last) {
        if (destination != nullptr) Transfer(destination, first);
        first = Advance(first, kRecordBytes);
        destination = Advance(destination, kRecordBytes);
    }
    return destination;
}
void FillUninitialized(ListenerRecord* destination, unsigned count,
                       const ListenerRecord& value) {
    while (count != 0u) {
        if (destination != nullptr) Transfer(destination, &value);
        destination = Advance(destination, kRecordBytes);
        --count;
    }
}
void FillAssigned(ListenerRecord* first, ListenerRecord* last,
                  const ListenerRecord& value) {
    while (first != last) {
        Transfer(first, &value);
        first = Advance(first, kRecordBytes);
    }
}
void CopyBackward(ListenerRecord* first, ListenerRecord* last,
                  ListenerRecord* destinationEnd) {
    while (first != last) {
        last = Advance(last, 0u - kRecordBytes);
        destinationEnd = Advance(destinationEnd, 0u - kRecordBytes);
        Transfer(destinationEnd, last);
    }
}
}  // namespace

struct ListenerStorage::Insertion {
    ListenerStorage& storage;
    ListenerInsertArguments& arguments;
    ListenerRecord held;
    volatile int stage = -1;

    Insertion(ListenerStorage& storage, ListenerInsertArguments& arguments)
        : storage(storage), arguments(arguments) {}

    void Grow(ListenerRecord* initialFirst, unsigned capacity, unsigned inserted) {
        auto& cells = static_cast<volatile ListenerInsertArguments&>(arguments);
        const unsigned half = capacity >> 1;
        unsigned wanted = kMaxRecords - half < capacity ? 0u : capacity + half;
        // These publications reuse the original physical count/value words.
        cells.count = wanted;
        if (wanted < Size(initialFirst, storage) + inserted) {
            wanted = Size(initialFirst, storage) + inserted;
            cells.count = wanted;
        }
        ListenerRecord* const allocated = wanted != 0u
            ? static_cast<ListenerRecord*>(
                  memory::FastMem::Global().Allocate(wanted << 4, nullptr))
            : nullptr;
        cells.value = Address(allocated);

        (void)cells.where;
        ListenerRecord* const buffer = Record(cells.value);
        ListenerRecord* const first = storage.first;
        ListenerRecord* const where = Record(cells.where);
        stage = 0;
        ListenerRecord* const hole = Copy(first, where, buffer);
        (void)cells.where;
        FillUninitialized(hole, inserted, held);
        ListenerRecord* const last = storage.last;
        ListenerRecord* const tailDestination = Advance(hole, inserted << 4);
        (void)cells.where;
        ListenerRecord* const tail = Record(cells.where);
        Copy(tail, last, tailDestination);

        ListenerRecord* const oldFirst = storage.first;
        stage = -1;
        const unsigned filled = inserted + Size(oldFirst, storage);
        if (oldFirst != nullptr) {
            const unsigned oldCapacity = Distance(oldFirst, storage.end);
            memory::FastMem::Global().Free(oldFirst, oldCapacity << 4, nullptr);
        }
        // Free may alias the incoming value cell; the original reloads it.
        ListenerRecord* const published = Record(cells.value);
        ListenerRecord* const end = Advance(published, wanted << 4);
        ListenerRecord* const newLast = Advance(published, filled << 4);
        storage.end = end;
        storage.last = newLast;
        storage.first = published;
    }

    void Shift(unsigned inserted) {
        auto& cells = static_cast<volatile ListenerInsertArguments&>(arguments);
        ListenerRecord* const oldLast = storage.last;
        ListenerRecord* const where = Record(cells.where);
        const unsigned tail = Distance(where, oldLast);
        cells.value = Address(oldLast);
        const unsigned bytes = inserted << 4;
        cells.where = bytes;
        if (tail < inserted) {
            (void)cells.where;
            Copy(where, oldLast, Advance(where, bytes));
            ListenerRecord* const fillAt = storage.last;
            const unsigned extra = inserted - Distance(where, fillAt);
            // State2's native catch only rethrows; no storage is released.
            stage = 2;
            FillUninitialized(fillAt, extra, held);
            ListenerRecord* const liveLast = storage.last;
            const unsigned liveBytes = cells.where;
            ListenerRecord* const newLast = Advance(liveLast, liveBytes);
            storage.last = newLast;
            FillAssigned(where, Advance(newLast, 0u - liveBytes), held);
            stage = -1;
            return;
        }
        (void)cells.where;
        ListenerRecord* const tailFirst = Advance(oldLast, 0u - bytes);
        ListenerRecord* const copiedEnd = Copy(tailFirst, oldLast, oldLast);
        ListenerRecord* const backwardEnd = Record(cells.value);
        storage.last = copiedEnd;
        (void)cells.where;
        CopyBackward(where, tailFirst, backwardEnd);
        const unsigned liveBytes = cells.where;
        FillAssigned(where, Advance(where, liveBytes), held);
    }

    static void Run(void* payload) {
        auto& operation = *static_cast<Insertion*>(payload);
        auto& storage = operation.storage;
        auto& cells = static_cast<volatile ListenerInsertArguments&>(operation.arguments);
        const auto* const value = static_cast<const volatile ListenerRecord*>(Record(cells.value));
        operation.held.source = value->source;
        operation.held.listener = value->listener;
        operation.held.name = value->name;
        ListenerRecord* const initialFirst = storage.first;
        operation.held.unknown0c = value->unknown0c;
        const unsigned capacity = initialFirst != nullptr
            ? Distance(initialFirst, storage.end) : 0u;
        const unsigned inserted = cells.count;
        if (inserted == 0u) return;
        if (kMaxRecords - Size(initialFirst, storage) < inserted)
            stl::ThrowVectorTooLong();
        if (capacity < Size(initialFirst, storage) + inserted)
            operation.Grow(initialFirst, capacity, inserted);
        else operation.Shift(inserted);
    }
    static void Cleanup(void* payload) {
        auto& operation = *static_cast<Insertion*>(payload);
        const int stage = operation.stage;
        operation.stage = -1;
        if (stage == 0) {
            auto& cells = static_cast<volatile ListenerInsertArguments&>(operation.arguments);
            const unsigned capacity = cells.count;
            ListenerRecord* const buffer = Record(cells.value);
            if (buffer != nullptr)
                memory::FastMem::Global().Free(buffer, capacity << 4, nullptr);
        }
    }
};
void ListenerStorage::Insert(ListenerRecord* where, unsigned count,
                              const ListenerRecord& value) {
    ListenerInsertArguments arguments{Address(where), count, Address(&value)};
    InsertArguments(arguments);
}
void ListenerStorage::InsertArguments(ListenerInsertArguments& arguments) {
    Insertion operation(*this, arguments);
    platform::RunWithRuntimeCleanup(Insertion::Run, Insertion::Cleanup, &operation);
}
}  // namespace nfs::sim
