#include "game/ai/legacy/class_008921c4.h"
#include "game/containers/word_vector.h"
#include "core/hook.h"

#include <bit>
#include <cstdint>

namespace nfs::stl {
struct Push_439240;
template <class Operations>
void NFS_THISCALL PushBack(Vector*, const unsigned*);
}

namespace nfs::ai {
namespace {

struct RoadblockFace;
constexpr std::size_t kRoadblockFaceOffset = 0x48;
constexpr std::size_t kRoadblockRecordVectorOffset = 0x60;
constexpr std::size_t kRoadblockWord76 = offsetof(Class_008921C4, field_76);
constexpr std::size_t kRoadblockWord78 = offsetof(Class_008921C4, field_78);
constexpr std::size_t kRoadblockWord7a = offsetof(Class_008921C4, field_7a);

// These table entries receive the AIRoadBlock face, not the complete object.
__attribute__((naked, noipa)) unsigned NFS_THISCALL ReadRoadblockDword(
        const RoadblockFace*) {
    asm volatile("movl %c[displacement](%%ecx), %%eax\n\tret"
        : : [displacement] "i"(offsetof(Class_008921C4, unk_70) - kRoadblockFaceOffset)
        : "eax", "memory");
}

template<std::size_t CompleteOffset>
__attribute__((naked, noipa)) unsigned short NFS_THISCALL ReadRoadblockWord(
        const RoadblockFace*) {
    // The slot writes AX; the caller's upper EAX is left intact.
    asm volatile("movw %c[displacement](%%ecx), %%ax\n\tret"
        : : [displacement] "i"(CompleteOffset - kRoadblockFaceOffset) : "eax", "memory");
}

template<std::size_t CompleteOffset>
__attribute__((naked, noipa)) void NFS_THISCALL IncrementRoadblockWord(RoadblockFace*) {
    asm volatile("incw %c[displacement](%%ecx)\n\tret"
        : : [displacement] "i"(CompleteOffset - kRoadblockFaceOffset) : "cc", "memory");
}

template<std::size_t CompleteOffset, class Region = unsigned char>
__attribute__((naked, noipa)) Region* NFS_THISCALL RoadblockRegionAddress(RoadblockFace*) {
    asm volatile("leal %c[displacement](%%ecx), %%eax\n\tret"
        : : [displacement] "i"(CompleteOffset - kRoadblockFaceOffset) : "eax");
}

template<class Function>
Function* RoadblockSlot(void* object, std::size_t offset) {
    void* table;
    __builtin_memcpy(&table, object, sizeof table);
    Function* slot;
    __builtin_memcpy(&slot, static_cast<const unsigned char*>(table) + offset,
                     sizeof slot);
    return slot;
}

using RoadblockObject = void* NFS_THISCALL(void*);
using RoadblockKey = unsigned NFS_THISCALL(void*);

}  // namespace

void* Class_008921C4::FindRoadblockRecord(const volatile unsigned* keyHome) {
    void** const volatile& first = roadblockEntriesBegin;
    void** const volatile& last = roadblockEntriesEnd;
    const auto begin = reinterpret_cast<std::uintptr_t>(first);
    if (begin == 0) return nullptr;
    const auto byteCount = reinterpret_cast<std::uintptr_t>(last) - begin;
    if ((std::bit_cast<std::int32_t>(byteCount) >> 2) == 0) return nullptr;

    auto end = reinterpret_cast<std::uintptr_t>(last);
    auto cursor = reinterpret_cast<std::uintptr_t>(first);
    if (cursor == end) return nullptr;
    // Read the caller's key only after confirming that there is an entry.
    const unsigned key = *keyHome;
    do {
        void* const entry = *reinterpret_cast<void* const*>(cursor);
        void* const object = RoadblockSlot<RoadblockObject>(entry, 0x04)(entry);
        if (RoadblockSlot<RoadblockKey>(object, 0x34)(object) == key) return entry;
        end = reinterpret_cast<std::uintptr_t>(last);
        cursor += sizeof(void*);
    } while (cursor != end);
    return nullptr;
}

void* Class_008921C4::FindRoadblockIncoming(
        void* roadblock, const volatile unsigned* keyHome) {
    auto* const self = reinterpret_cast<Class_008921C4*>(
        reinterpret_cast<std::uintptr_t>(roadblock) - kRoadblockFaceOffset);
    return self->FindRoadblockRecord(keyHome);
}

int NFS_THISCALL Class_008921C4::RoadblockRecordCountEntry(const void*) {
    // This table entry receives AIRoadBlock at complete+0x48.
    asm volatile(
        "movl %c[first](%%ecx), %%edx\n\ttestl %%edx, %%edx\n\tjnz 1f\n\t"
        "xorl %%eax, %%eax\n\tret\n"
        "1:\tmovl %c[last](%%ecx), %%eax\n\tsubl %%edx, %%eax\n\t"
        "sarl $2, %%eax\n\tret"
        : : [first] "i"(offsetof(Class_008921C4, roadblockEntriesBegin) - kRoadblockFaceOffset),
            [last] "i"(offsetof(Class_008921C4, roadblockEntriesEnd) - kRoadblockFaceOffset)
        : "eax", "edx", "cc", "memory");
}

void* NFS_THISCALL Class_008921C4::FindRoadblockEntry(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c[incoming]\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [incoming] "i"(&Class_008921C4::FindRoadblockIncoming) : "memory");
}

unsigned char Class_008921C4::AddRoadblockIncoming(
    void* roadblock, volatile unsigned* arguments) {
    auto* const self = reinterpret_cast<Class_008921C4*>(
        static_cast<unsigned char*>(roadblock) - kRoadblockFaceOffset);
    // Native vector allocator/first/last/end occupy complete+60..6C.
    auto* const records = reinterpret_cast<stl::Vector*>(
        reinterpret_cast<unsigned char*>(self) + kRoadblockRecordVectorOffset);
    stl::PushBack<stl::Push_439240>(records, const_cast<const unsigned*>(arguments));
    // PushBack receives the true value home and may change the adjacent flag.
    const unsigned char counted =
        *reinterpret_cast<const volatile unsigned char*>(arguments + 1);
    if (counted != 0) {
        volatile unsigned short& count = self->field_7a;
        count = static_cast<unsigned short>(count + 1u);
    }
    return counted;
}

unsigned char Class_008921C4::AddRoadblockRecord(unsigned value, unsigned char counted) {
    volatile unsigned arguments[2] = {value, counted};
    return AddRoadblockIncoming(reinterpret_cast<unsigned char*>(this) + kRoadblockFaceOffset,
                               arguments);
}

unsigned char NFS_THISCALL Class_008921C4::AddRoadblockEntry(void*, unsigned, unsigned) {
    asm volatile(
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-12\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "lea 12(%%ebp),%%eax\n\tand $-16,%%esp\n\tsub $8,%%esp\n\t"
        "push %%eax\n\tpush %%ecx\n\tcall %c[incoming]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_def_cfa 4,8\n\t.cfi_restore 5\n\t"
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret $8\n\t"
        : : [incoming] "i"(&Class_008921C4::AddRoadblockIncoming) : "memory");
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x0043dc10, nfs::ai::Class_008921C4::AddRoadblockEntry);
NFS_DIAGNOSTIC_CODE(0x0043dc10, nfs::ai::Class_008921C4::AddRoadblockEntry);
NFS_BIND_CODE(0x0042bf80, nfs::ai::Class_008921C4::FindRoadblockEntry);
NFS_DIAGNOSTIC_CODE(0x0042bf80, nfs::ai::Class_008921C4::FindRoadblockEntry);
NFS_BIND_CODE(0x00419de0, nfs::ai::Class_008921C4::RoadblockRecordCountEntry);
NFS_DIAGNOSTIC_CODE(0x00419de0, nfs::ai::Class_008921C4::RoadblockRecordCountEntry);

NFS_BIND_CODE(0x00432960, nfs::ai::ReadRoadblockDword);
NFS_DIAGNOSTIC_CODE(0x00432960, nfs::ai::ReadRoadblockDword);

NFS_BIND_CODE(0x004329a0, nfs::ai::ReadRoadblockWord<nfs::ai::kRoadblockWord78>);
NFS_DIAGNOSTIC_CODE(0x004329a0, nfs::ai::ReadRoadblockWord<nfs::ai::kRoadblockWord78>);

NFS_BIND_CODE(0x004329c0, nfs::ai::ReadRoadblockWord<nfs::ai::kRoadblockWord76>);
NFS_DIAGNOSTIC_CODE(0x004329c0, nfs::ai::ReadRoadblockWord<nfs::ai::kRoadblockWord76>);

NFS_BIND_CODE(0x004329d0, nfs::ai::RoadblockRegionAddress<offsetof(nfs::ai::Class_008921C4, pad_7c)>);
NFS_DIAGNOSTIC_CODE(0x004329d0, nfs::ai::RoadblockRegionAddress<offsetof(nfs::ai::Class_008921C4, pad_7c)>);

NFS_BIND_CODE(0x004329e0, nfs::ai::RoadblockRegionAddress<offsetof(nfs::ai::Class_008921C4, pad_88)>);
NFS_DIAGNOSTIC_CODE(0x004329e0, nfs::ai::RoadblockRegionAddress<offsetof(nfs::ai::Class_008921C4, pad_88)>);

NFS_BIND_CODE(0x00432a30, nfs::ai::ReadRoadblockWord<nfs::ai::kRoadblockWord7a>);
NFS_DIAGNOSTIC_CODE(0x00432a30, nfs::ai::ReadRoadblockWord<nfs::ai::kRoadblockWord7a>);

NFS_BIND_CODE(0x00432a40, nfs::ai::RoadblockRegionAddress<0x50>);
NFS_DIAGNOSTIC_CODE(0x00432a40, nfs::ai::RoadblockRegionAddress<0x50>);

NFS_BIND_CODE(0x00432a50, nfs::ai::RoadblockRegionAddress<nfs::ai::kRoadblockRecordVectorOffset, nfs::stl::Vector>);
NFS_DIAGNOSTIC_CODE(0x00432a50, nfs::ai::RoadblockRegionAddress<nfs::ai::kRoadblockRecordVectorOffset, nfs::stl::Vector>);

NFS_BIND_CODE(0x00432990, nfs::ai::IncrementRoadblockWord<nfs::ai::kRoadblockWord78>);
NFS_DIAGNOSTIC_CODE(0x00432990, nfs::ai::IncrementRoadblockWord<nfs::ai::kRoadblockWord78>);

NFS_BIND_CODE(0x004329b0, nfs::ai::IncrementRoadblockWord<nfs::ai::kRoadblockWord76>);
NFS_DIAGNOSTIC_CODE(0x004329b0, nfs::ai::IncrementRoadblockWord<nfs::ai::kRoadblockWord76>);
