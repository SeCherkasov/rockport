#include "game/world/scenery/visible_section_user_info.h"

#include "core/hook.h"
#include "game/world/legacy/visiblesectionmanager.h"
#include <cstddef>

namespace nfs::world {
namespace {
struct __attribute__((may_alias)) FreeUserInfoLinks {
    FreeUserInfoLinks* next;
    FreeUserInfoLinks* previous;
};
struct __attribute__((may_alias)) UserInfoPoolFields {
    unsigned char unk_00[0x2c20];
    unsigned activeSlotCount;
    unsigned char unk_2c24[0x3800];
    FreeUserInfoLinks freeRecords;
};
static_assert(sizeof(VisibleSectionUserInfo) == 0x1c);
static_assert(offsetof(VisibleSectionUserInfo, sceneryHeader) == 4);
static_assert(offsetof(VisibleSectionUserInfo, entryList) == 8);
static_assert(offsetof(VisibleSectionUserInfo, table) == 0x0c);
static_assert(offsetof(VisibleSectionUserInfo, eventManager) == 0x18);
static_assert(offsetof(UserInfoPoolFields, activeSlotCount) == 0x2c20);
static_assert(offsetof(UserInfoPoolFields, freeRecords) == 0x6424);

volatile UserInfoPoolFields& Fields(VisibleSectionManager& owner) {
    return *reinterpret_cast<volatile UserInfoPoolFields*>(&owner);
}
volatile FreeUserInfoLinks& Links(FreeUserInfoLinks* node) {
    return *reinterpret_cast<volatile FreeUserInfoLinks*>(node);
}
unsigned HoldIndex(int index) {
    unsigned bits = static_cast<unsigned>(index);
    __asm__ volatile("" : "+r"(bits) : : "memory");
    return bits;
}
} // namespace

VisibleSectionUserInfo* volatile& VisibleSectionUserInfoPool::Slot(unsigned index) {
    // The native index is unchecked, with modulo-32 address arithmetic. The
    // observed counter offset does not establish a new table capacity.
    const unsigned address = owner_.SectionSlotAddress(index);
    return *reinterpret_cast<VisibleSectionUserInfo* volatile*>(address);
}

void VisibleSectionUserInfoPool::ClearRecord(VisibleSectionUserInfo& record) {
    auto& fields = *reinterpret_cast<volatile VisibleSectionUserInfo*>(&record);
    fields.references = 0;
    fields.sceneryHeader = nullptr;
    fields.entryList = nullptr;
    fields.table = nullptr;
    fields.unk_10 = 0;
    fields.unk_14 = 0;
    fields.eventManager = nullptr;
}

VisibleSectionUserInfo* VisibleSectionUserInfoPool::Acquire(int index) {
    const unsigned heldIndex = HoldIndex(index);
    auto& fields = Fields(owner_);
    VisibleSectionUserInfo* record = Slot(heldIndex);
    if (!record) {
        const unsigned active = fields.activeSlotCount;
        auto* free = fields.freeRecords.next;
        fields.activeSlotCount = active + 1u;
        auto* next = Links(free).next;
        auto* previous = Links(free).previous;
        Links(previous).next = next;
        Links(next).previous = previous;
        record = reinterpret_cast<VisibleSectionUserInfo*>(free);
        ClearRecord(*record);
        Slot(heldIndex) = record;
    }
    auto& live = *reinterpret_cast<volatile VisibleSectionUserInfo*>(record);
    // Read after slot publication: the raw store may alias the record itself.
    live.references = live.references + 1u;
    return record;
}

VisibleSectionUserInfo* VisibleSectionUserInfoPool::Release(int index) {
    const unsigned heldIndex = HoldIndex(index);
    VisibleSectionUserInfo* record = Slot(heldIndex);
    if (!record) return nullptr;
    auto& live = *reinterpret_cast<volatile VisibleSectionUserInfo*>(record);
    const unsigned remaining = live.references - 1u;
    live.references = remaining;
    if (remaining) return record;

    auto& fields = Fields(owner_);
    fields.activeSlotCount = fields.activeSlotCount - 1u;
    auto* head = const_cast<FreeUserInfoLinks*>(&fields.freeRecords);
    auto* tail = Links(head).previous;
    auto* node = reinterpret_cast<FreeUserInfoLinks*>(record);
    Links(tail).next = node;
    Links(head).previous = node;
    Links(node).previous = tail;
    Links(node).next = head;
    Slot(heldIndex) = nullptr;
    return record;
}

VisibleSectionUserInfo* NFS_THISCALL AcquireVisibleSectionUserInfo(
    VisibleSectionManager* owner, int index) {
    return VisibleSectionUserInfoPool(*owner).Acquire(index);
}
VisibleSectionUserInfo* NFS_THISCALL ReleaseVisibleSectionUserInfo(
    VisibleSectionManager* owner, int index) {
    return VisibleSectionUserInfoPool(*owner).Release(index);
}
} // namespace nfs::world

NFS_BIND_CODE(0x007299e0, nfs::world::AcquireVisibleSectionUserInfo);
NFS_DIAGNOSTIC_CODE(0x007299e0, nfs::world::AcquireVisibleSectionUserInfo);
NFS_BIND_CODE(0x00729a30, nfs::world::ReleaseVisibleSectionUserInfo);
NFS_DIAGNOSTIC_CODE(0x00729a30, nfs::world::ReleaseVisibleSectionUserInfo);
