#include "game/car/physics/simple_body_interfaces.h"
#include "game/car/physics/simple_body_contact_table.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/car/original_data/objects.h"

namespace nfs::car {
namespace {
using Query = void* NFS_THISCALL(void*);
struct __attribute__((may_alias)) QueryTable {
    unsigned unknown_00;
    Query* query;
};
static_assert(offsetof(QueryTable, query) == 4);
}

const volatile SimpleBodyState* SimpleBodyStatusInterface::CurrentRecord() const {
    SimpleBodyState** const holder =
        static_cast<const volatile SimpleBodyStatusInterface*>(this)->recordHolder;
    return *static_cast<SimpleBodyState* const volatile*>(holder);
}

unsigned SimpleBodyStatusInterface::IsFlag0Clear() const {
    const unsigned flags = CurrentRecord()->flags;
    return ~flags & 1u;
}

unsigned SimpleBodyStatusInterface::IsFlag1Clear() const {
    const volatile SimpleBodyState* const record = CurrentRecord();
    const unsigned flags = *reinterpret_cast<const volatile unsigned char*>(&record->flags);
    return ~(flags >> 1) & 1u;
}

unsigned SimpleBodyStatusInterface::IsFlag8Set() const {
    const unsigned flags = CurrentRecord()->flags;
    return (flags >> 8) & 1u;
}

void* SimpleBodyStatusInterface::ParallelEntry() const {
    const unsigned index = CurrentRecord()->slotIndex;
    return SimpleBodyContactTable::Row(index);
}

void* SimpleBodyMotionInterface::ForwardedInterface() {
    const auto* const ownTable = static_cast<const volatile QueryTable*>(
        static_cast<const volatile SimpleBodyMotionInterface*>(this)->table);
    void* const inner = ownTable->query(this);
    const auto* const innerTable =
        *static_cast<const volatile QueryTable* const volatile*>(inner);
    return innerTable->query(inner);
}

__attribute__((naked, noipa)) unsigned char NFS_THISCALL SimpleMotionDefaultSlot2(const SimpleBodyMotionInterface*) {
    asm volatile("movb $1, %%al\n\tret" ::: "eax");
}

// The motion face has no default answer in slot 21 (full EAX).
__attribute__((naked, noipa)) unsigned NFS_THISCALL SimpleMotionDefaultSlot21(
    const SimpleBodyMotionInterface*) {
    asm volatile("xorl %%eax, %%eax\n\tret" ::: "eax", "cc");
}

SimpleBodyState* NFS_THISCALL ReadSimpleBodyOrientationStorage(const SimpleBodyMotionInterface* face) {
    return *face->recordHolder;
}

unsigned SimpleBodyMotionInterface::SlotIndex() const {
    SimpleBodyState** const holder =
        static_cast<const volatile SimpleBodyMotionInterface*>(this)->recordHolder;
    const volatile SimpleBodyState* const record =
        *static_cast<SimpleBodyState* const volatile*>(holder);
    return record->slotIndex;
}
}  // namespace nfs::car

NFS_BIND_CODE(0x006b64e0, nfs::car::ReadSimpleBodyOrientationStorage);
NFS_DIAGNOSTIC_CODE(0x006b64e0, nfs::car::ReadSimpleBodyOrientationStorage);

NFS_BIND_CODE(0x006b61d0, nfs::car::SimpleMotionDefaultSlot2);
NFS_DIAGNOSTIC_CODE(0x006b61d0, nfs::car::SimpleMotionDefaultSlot2);

NFS_BIND_CODE(0x006b61f0, nfs::car::SimpleMotionDefaultSlot21);
NFS_DIAGNOSTIC_CODE(0x006b61f0, nfs::car::SimpleMotionDefaultSlot21);
