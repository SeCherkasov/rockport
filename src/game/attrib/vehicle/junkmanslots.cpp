#include "game/attrib/collections/collection_handle.h"
#include <bit>
#include "game/attrib/vehicle/junkman_slot_operations.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"
#include "game/attrib/vehicle/junkman_slot_table.h"

namespace nfs::attrib {
bool Physics_Upgrades_SetLevel(CollectionHandle* handle, unsigned slot, int level);
unsigned char BothPositive_66bb80(void* owner);
}
namespace nfs::sweep47 {
int Classify_672f50(void* owner);
}

namespace nfs::attrib {
namespace {
typedef unsigned Word __attribute__((may_alias));
typedef int SignedWord __attribute__((may_alias));

volatile Word& WordAt(unsigned address) {
    return *reinterpret_cast<volatile Word*>(address);
}
CollectionHandle* ArgumentHandle(volatile unsigned* arguments, unsigned index) {
    return reinterpret_cast<CollectionHandle*>(WordAt(
        reinterpret_cast<unsigned>(arguments) + index * 4u));
}
bool TableHasRows() {
    return WordAt(JunkmanFirstPresenceAddress()) != 0u;
}

// Each row carries a slot and separate keys for presence and transferable level.
// Read the next row's sentinel before advancing its integer storage address.
unsigned FindDescriptorInPresentTable(unsigned slot) {
    unsigned row = JunkmanSlotTableAddress();
    for (;;) {
        if (WordAt(row) == slot) return row;
        const unsigned nextPresent = WordAt(row + 0x24u);
        row += 0x1cu;
        if (nextPresent == 0u) return 0u;
    }
}
unsigned FindDescriptor(unsigned slot) {
    return TableHasRows() ? FindDescriptorInPresentTable(slot) : 0u;
}
}  // namespace

struct JunkmanSlotOperations::PartQuery {
    volatile unsigned* arguments;
    CollectionHandle* handle;
    unsigned descriptor;
    CollectionHandle junkman;
    EntryCursor cursor;
    volatile int stage;
    bool answer;
};
struct JunkmanSlotOperations::CappedTransfer {
    volatile unsigned* arguments;
    CollectionHandle work;
    EntryCursor cursor;
    volatile int stage;
    bool answer;
};

bool JunkmanSlotOperations::HasPart(CollectionHandle*, unsigned) {
    __asm__ volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                     "add $4,%%esp\n\tret"
                     : : "i"(&JunkmanSlotOperations::HasPartArguments) : "memory");
}
bool JunkmanSlotOperations::TransferCapped(CollectionHandle*, CollectionHandle*) {
    __asm__ volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                     "add $4,%%esp\n\tret"
                     : : "i"(&JunkmanSlotOperations::TransferArguments) : "memory");
}

bool JunkmanSlotOperations::HasPartArguments(volatile unsigned* arguments) {
    PartQuery query;
    query.arguments = arguments;
    query.stage = -1;
    query.answer = false;
    platform::RunWithRuntimeCleanup(&QueryPart, &ReleasePartResources, &query);
    return query.answer;
}
void JunkmanSlotOperations::QueryPart(void* payload) {
    auto& query = *static_cast<PartQuery*>(payload);
    if (!TableHasRows()) return;
    const unsigned slot = WordAt(reinterpret_cast<unsigned>(query.arguments) + 4u);
    query.descriptor = FindDescriptorInPresentTable(slot);
    if (query.descriptor == 0u || WordAt(query.descriptor + 0x14u) == 0u) return;

    query.handle = ArgumentHandle(query.arguments, 0u);
    if (slot == 5u) {
        if (sweep47::Classify_672f50(query.handle) == 0) return;
    } else if (slot == 6u) {
        if (BothPositive_66bb80(query.handle) == 0u) return;
    }
    query.answer = BindJunkmanPart(query);
    ReleasePartResources(&query);
}
bool JunkmanSlotOperations::BindJunkmanPart(PartQuery& query) {
    void* reference = query.handle->ValuePointer(0x171737e9u, 0u);
    if (reference == nullptr) reference = DefaultValuePtr(12u);
    query.junkman.InitializeFromRef(static_cast<CollectionRef*>(reference),
                      0u, nullptr);
    query.stage = 0;
    CursorInitEmpty(&query.cursor);
    const unsigned key = WordAt(query.descriptor + 0x14u);
    __asm__ volatile("" : : : "memory");
    query.stage = 1;
    return HandleTryFindCursor(&query.junkman, key, &query.cursor) &&
           CursorGetTypeKey(&query.cursor) == 0x51ead18du &&
           CursorGetCount(&query.cursor) != 0u;
}
void JunkmanSlotOperations::ReleasePartResources(void* payload) {
    auto& query = *static_cast<PartQuery*>(payload);
    if (query.stage == 1) {
        query.stage = 0;
        __asm__ volatile("" : : : "memory");
        CursorRelease(&query.cursor);
    }
    if (query.stage == 0) {
        query.stage = -1;
        __asm__ volatile("" : : : "memory");
        HandleRelease(&query.junkman);
    }
}

bool JunkmanSlotOperations::TransferArguments(volatile unsigned* arguments) {
    CappedTransfer transfer;
    transfer.arguments = arguments;
    transfer.stage = -1;
    transfer.answer = false;
    platform::RunWithRuntimeCleanup(&TransferSlots, &ReleaseTransferResources, &transfer);
    return transfer.answer;
}
void JunkmanSlotOperations::TransferSlots(void* payload) {
    auto& transfer = *static_cast<CappedTransfer*>(payload);
    CollectionHandle* const source = ArgumentHandle(transfer.arguments, 1u);
    if (WordAt(reinterpret_cast<unsigned>(source) + 4u) == 0u) return;
    CollectionHandle* destination = ArgumentHandle(transfer.arguments, 0u);
    if (WordAt(reinterpret_cast<unsigned>(destination) + 4u) == 0u) return;

    CollectionHandle::CopyPhysicsVehicle(&transfer.work, destination);
    const unsigned char ownsData = *reinterpret_cast<volatile unsigned char*>(
        reinterpret_cast<unsigned>(&transfer.work) + 0x10u) & kHandleFlagOwnsData;
    __asm__ volatile("" : : : "memory");
    transfer.stage = 0;
    if (ownsData != 0u) HandleStepToParent(&transfer.work);

    for (unsigned slot = 0u; slot < 7u; ++slot) {
        if (slot != 0u) destination = ArgumentHandle(transfer.arguments, 0u);
        const unsigned descriptor = FindDescriptor(slot);
        if (descriptor == 0u) continue;
        const int cap = JunkmanSlotOperations::ReadMaxLevel(destination, std::bit_cast<int>(slot));
        if (cap <= 0) continue;
        if (!CarrySlot(transfer, descriptor, slot, cap)) {
            ReleaseTransferResources(&transfer);
            return;
        }
    }

    destination = ArgumentHandle(transfer.arguments, 0u);
    HandleAssign(destination, &transfer.work);
    ReleaseTransferResources(&transfer);
    transfer.answer = true;
}
bool JunkmanSlotOperations::CarrySlot(CappedTransfer& transfer,
                                      unsigned descriptor, unsigned slot, int cap) {
    CursorInitEmpty(&transfer.cursor);
    const unsigned key = WordAt(descriptor + 0x18u);
    CollectionHandle* const source = ArgumentHandle(transfer.arguments, 1u);
    __asm__ volatile("" : : : "memory");
    transfer.stage = 1;
    bool carried = true;
    if (HandleTryFindCursor(source, key, &transfer.cursor) &&
        CursorHasEntry(&transfer.cursor)) {
        void* value = reinterpret_cast<void*>(WordAt(
            reinterpret_cast<unsigned>(&transfer.cursor) + 0x0cu));
        if (value == nullptr) value = CursorGetValuePtr(&transfer.cursor, 0u);
        if (value != nullptr) {
            int level = *reinterpret_cast<volatile SignedWord*>(value);
            if (level >= cap) level = cap;
            carried = Physics_Upgrades_SetLevel(&transfer.work, slot, level);
        }
    }
    transfer.stage = 0;
    __asm__ volatile("" : : : "memory");
    CursorRelease(&transfer.cursor);
    return carried;
}
void JunkmanSlotOperations::ReleaseTransferResources(void* payload) {
    auto& transfer = *static_cast<CappedTransfer*>(payload);
    if (transfer.stage == 1) {
        transfer.stage = 0;
        __asm__ volatile("" : : : "memory");
        CursorRelease(&transfer.cursor);
    }
    if (transfer.stage == 0) {
        transfer.stage = -1;
        __asm__ volatile("" : : : "memory");
        HandleRelease(&transfer.work);
    }
}
}  // namespace nfs::attrib

NFS_BIND_CODE(0x00677fe0, nfs::attrib::JunkmanSlotOperations::HasPart);
NFS_DIAGNOSTIC_CODE(0x00677fe0, nfs::attrib::JunkmanSlotOperations::HasPart);
NFS_BIND_CODE(0x0067c080, nfs::attrib::JunkmanSlotOperations::TransferCapped);
NFS_DIAGNOSTIC_CODE(0x0067c080, nfs::attrib::JunkmanSlotOperations::TransferCapped);
