#include "game/sim/interface_registry.h"
#include "game/sim/interface_registry_storage.h"

#include "core/original.h"
#include "game/memory/pools/fast_memory.h"
#include "game/stl/legacy/xlen.h"
#include "platform/runtime_cleanup.h"

namespace nfs::sim {
namespace {
unsigned ReadCapacity(const unsigned& capacity) {
    return *static_cast<const volatile unsigned*>(&capacity);
}
unsigned Distance(const InterfaceRecord* first, const InterfaceRecord* last) {
    return static_cast<unsigned>(static_cast<int>(
        reinterpret_cast<unsigned>(last) - reinterpret_cast<unsigned>(first)) >> 3);
}
InterfaceRecord* Advance(InterfaceRecord* first, unsigned count) {
    return reinterpret_cast<InterfaceRecord*>(
        reinterpret_cast<unsigned>(first) + (count << 3));
}
void CopyRecords(const InterfaceRecord* first, const InterfaceRecord* last,
                 InterfaceRecord* destination) {
    unsigned source = reinterpret_cast<unsigned>(first);
    const unsigned end = reinterpret_cast<unsigned>(last);
    unsigned output = reinterpret_cast<unsigned>(destination);
    while (source != end) {
        // Preserve the per-record null test and ordered word transfers.
        if (output != 0u) {
            const auto& input = *reinterpret_cast<const volatile InterfaceRecord*>(source);
            auto& target = *reinterpret_cast<volatile InterfaceRecord*>(output);
            target.key = input.key;
            target.value = input.value;
        }
        source += sizeof(InterfaceRecord);
        output += sizeof(InterfaceRecord);
    }
}
}  // namespace

struct InterfaceRegistry::Construction {
    InterfaceRegistry* registry;
    const unsigned& capacity;
    volatile bool armed = false;
};
void InterfaceRegistry::ConstructStorage(void* payload) {
    auto& operation = *static_cast<Construction*>(payload);
    InterfaceRegistry* const registry = operation.registry;
    registry->first = nullptr;
    registry->last = nullptr;
    registry->end = nullptr;
    operation.armed = true;
    const unsigned capacity = ReadCapacity(operation.capacity);
    registry->Reserve(capacity);
    operation.armed = false;
}
void InterfaceRegistry::ReleaseConstruction(void* payload) {
    auto& operation = *static_cast<Construction*>(payload);
    if (operation.armed) {
        operation.armed = false;
        operation.registry->Release();
    }
}
InterfaceRegistry* InterfaceRegistry::Initialize(void* storage, unsigned capacity) {
    return InitializeArgument(storage, capacity);
}
InterfaceRegistry* InterfaceRegistry::InitializeArgument(
    void* storage, const unsigned& capacity) {
    Construction operation{static_cast<InterfaceRegistry*>(storage), capacity};
    platform::RunWithRuntimeCleanup(ConstructStorage, ReleaseConstruction, &operation);
    return operation.registry;
}

struct InterfaceRegistry::Reservation {
    InterfaceRegistry* registry;
    const unsigned& capacity;
    InterfaceRecord* volatile buffer = nullptr;
    volatile bool armed = false;
};
void InterfaceRegistry::ReserveStorage(void* payload) {
    auto& operation = *static_cast<Reservation*>(payload);
    InterfaceRegistry* const registry = operation.registry;
    const unsigned wanted = ReadCapacity(operation.capacity);
    if (wanted > 0x1fffffffu) stl::ThrowVectorTooLong();
    InterfaceRecord* const initialFirst = registry->first;
    const unsigned room = initialFirst != nullptr
        ? Distance(initialFirst, registry->end) : 0u;
    if (room >= wanted) return;

    InterfaceRecord* const buffer = wanted != 0u
        ? static_cast<InterfaceRecord*>(
              memory::FastMem::Global().Allocate(wanted << 3, nullptr))
        : nullptr;
    // This read precedes the source snapshot even though the copy does not
    // consume a capacity. The physical reserve's argument can alias storage.
    (void)ReadCapacity(operation.capacity);
    InterfaceRecord* const copyLast = registry->last;
    InterfaceRecord* const copyFirst = registry->first;
    operation.buffer = buffer;
    operation.armed = true;
    CopyRecords(copyFirst, copyLast, buffer);
    InterfaceRecord* const oldFirst = registry->first;
    operation.armed = false;
    unsigned size = 0u;
    if (oldFirst != nullptr) {
        size = Distance(oldFirst, registry->last);
        const unsigned oldRoom = Distance(oldFirst, registry->end);
        detail::ReleaseInterfaceRecords(oldFirst, oldRoom);
    }
    const unsigned finalCapacity = ReadCapacity(operation.capacity);
    InterfaceRecord* const newEnd = Advance(buffer, finalCapacity);
    InterfaceRecord* const newLast = Advance(buffer, size);
    registry->end = newEnd;
    registry->last = newLast;
    registry->first = buffer;
}
void InterfaceRegistry::ReleaseReservation(void* payload) {
    auto& operation = *static_cast<Reservation*>(payload);
    if (operation.armed) {
        operation.armed = false;
        const unsigned capacity = ReadCapacity(operation.capacity);
        InterfaceRecord* const buffer = operation.buffer;
        detail::ReleaseInterfaceRecords(buffer, capacity);
    }
}
void InterfaceRegistry::Reserve(unsigned capacity) { ReserveArgument(capacity); }
void InterfaceRegistry::ReserveArgument(const unsigned& capacity) {
    Reservation operation{this, capacity};
    platform::RunWithRuntimeCleanup(ReserveStorage, ReleaseReservation, &operation);
}
}  // namespace nfs::sim
