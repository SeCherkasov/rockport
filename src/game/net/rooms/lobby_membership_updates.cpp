#include "game/net/sessions/session_channel_slots.h"

#include <bit>
#include "core/hook.h"
#include "core/original.h"
#include "game/memory/allocation/heap.h"
#include "game/net/containers/filtered_list.h"
#include "game/net/containers/network_name_lookup.h"
#include "game/net/containers/record_cell.h"
#include "game/net/parameters/parameter_lookup.h"
#include "game/net/rooms/membership_records.h"
#include "game/net/sessions/channel_record_table.h"
#include "game/net/original_data/objects.h"

namespace nfs::str { int ParseInt(const char*, int); }
namespace nfs::sweep49 { void Update_8450a0(void*, int, int, int); }
namespace nfs::net {
void* Alloc_78af00(unsigned);
namespace {
using Word = unsigned __attribute__((may_alias, aligned(1)));
unsigned Read(const void* base, unsigned offset = 0) {
    return *reinterpret_cast<const volatile Word*>(reinterpret_cast<unsigned>(base) + offset);
}
void Store(void* base, unsigned offset, unsigned value) {
    *reinterpret_cast<volatile Word*>(reinterpret_cast<unsigned>(base) + offset) = value;
}
void* Pointer(unsigned value) { return reinterpret_cast<void*>(value); }
const char* Text(unsigned value) { return reinterpret_cast<const char*>(value); }
int Signed(unsigned value) { return std::bit_cast<int>(value); }
struct LobbyFrame { volatile unsigned cell; volatile unsigned list; };
static_assert(sizeof(LobbyFrame) == 8 && offsetof(LobbyFrame, list) == 4);

// Both copies are native forward REP MOVSD, including overlapping records.
void CopyLobbyMember(void* destination, const void* source) {
    for (unsigned offset = 0; offset != sizeof(LobbyMemberRecord); offset += 4) {
        const unsigned word = Read(source, offset);
        Store(destination, offset, word);
    }
}
// Preserve the source-void provider's physical EAX, without inventing a status.
unsigned PublishRoomReply(void*, unsigned, unsigned, unsigned) __attribute__((naked, noipa));
unsigned PublishRoomReply(void*, unsigned, unsigned, unsigned) {
    asm volatile("push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\t"
        "push 20(%%ebp)\n\tpush 16(%%ebp)\n\tpush 12(%%ebp)\n\tpush 8(%%ebp)\n\t"
        "mov 16(%%ebp),%%eax\n\tcall %P[publish]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : [publish] "i"(&sweep49::Update_8450a0) : "memory", "cc");
}
unsigned ReplaceReply(FilteredList*, void*, void*, unsigned) __attribute__((naked, noipa));
unsigned ReplaceReply(FilteredList*, void*, void*, unsigned) {
    asm volatile("push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\tsub $4,%%esp\n\t"
        "push 16(%%ebp)\n\tpush 12(%%ebp)\n\tpush 8(%%ebp)\n\tmov 20(%%ebp),%%eax\n\t"
        "call %P[replace]\n\tmov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : [replace] "i"(&FilteredList::Replace) : "memory", "cc");
}
unsigned FreeReply(void*, unsigned) __attribute__((naked, noipa));
unsigned FreeReply(void*, unsigned) {
    asm volatile("push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\tsub $12,%%esp\n\t"
        "push 8(%%ebp)\n\tmov 12(%%ebp),%%eax\n\tcall %P[free]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : [free] "i"(&memory::HeapFree) : "memory", "cc");
}
unsigned LobbyMembershipIncoming(const volatile unsigned*, LobbyFrame*)
    __attribute__((noipa, force_align_arg_pointer));
unsigned LobbyMembershipIncoming(const volatile unsigned* arguments, LobbyFrame* frame) {
    auto* self = Pointer(arguments[0]);
    auto* const table = NetworkNameTable::Borrow(ChannelRecordTable::KeyTable(self, 1));
    if (table == nullptr) return 0;
    const char* const idText = Text(arguments[1]);
    const int identifier = str::ParseInt(
        ParameterLookup::Find(idText, Text(NFS_AT_INT(rdata_008B6FE0, 8))), -1);
    if (identifier < 0) return static_cast<unsigned>(identifier);
    auto* const list = FilteredList::Borrow(ChannelRecordTable::MemberList(self, 1));
    const char* const memberText = Text(arguments[1]);
    frame->list = reinterpret_cast<unsigned>(list);
    if (ParameterLookup::Find(memberText, Text(NFS_AT_INT(rdata_008B6F04, 8))) != nullptr) {
        void* block = Alloc_78af00(sizeof(LobbyMemberRecord));
        const char* const freshText = Text(arguments[1]);
        LobbyMemberRecord::Read(static_cast<LobbyMemberRecord*>(block), freshText);
        void* const found = NetworkNameTable::FindInteger(table, Signed(Read(block)));
        frame->cell = reinterpret_cast<unsigned>(found);
        unsigned change;
        if (found != nullptr) {
            void* const retained = RecordCell::Read(RecordCell::Borrow(found));
            const unsigned currentList = frame->list;
            CopyLobbyMember(retained, block);
            // Native reads the actual cell after REP MOVSD, unlike the list.
            void* const currentCell = Pointer(frame->cell);
            const unsigned replaced = ReplaceReply(FilteredList::Borrow(Pointer(currentList)),
                currentCell, retained, reinterpret_cast<unsigned>(retained));
            (void)FreeReply(block, replaced);
            block = retained;
            self = Pointer(arguments[0]);
            change = 0;
        } else {
            void* const node = FilteredList::Append(list, block);
            NetworkNameTable::InsertInteger(table, Signed(Read(block)), reinterpret_cast<unsigned>(node));
            change = 1;
        }
        if ((Read(block, 4) & 0x200000u) != 0)
            CopyLobbyMember(Pointer(reinterpret_cast<unsigned>(self) + 0x15a0), block);
        (void)SessionChannelSlots::NotifyRecord(self, 1, block, change);
    } else {
        void* const found = NetworkNameTable::FindInteger(table, identifier);
        frame->cell = reinterpret_cast<unsigned>(found);
        if (found != nullptr) {
            NetworkNameTable::RemoveInteger(table, identifier);
            auto* const currentCell = reinterpret_cast<FilteredList::Node*>(frame->cell);
            void* const removed = Pointer(FilteredList::RemoveNode(list, currentCell));
            const unsigned notice = SessionChannelSlots::NotifyRecord(self, 1, removed, ~0u);
            (void)FreeReply(removed, notice);
        }
    }
    // The text is reread once after every mutation/notification, then held for
    // both parameter lookups. The receiver remains held except on replacement.
    const char* const finalText = Text(arguments[1]);
    const int rank = str::ParseInt(
        ParameterLookup::Find(finalText, Text(NFS_AT_INT(rdata_008C747C, 0x28))), -1);
    const int kind = str::ParseInt(
        ParameterLookup::Find(finalText, Text(NFS_AT_INT(rdata_008B7100, 8))), 0);
    const unsigned room = Read(self, 0x17e4);
    return PublishRoomReply(self, room, static_cast<unsigned>(kind), static_cast<unsigned>(rank));
}
} // namespace

unsigned SessionChannelSlots::ApplyLobbyMembership(SessionChannelSlots*, const char*, unsigned) {
    // Native cell E-8/list E-4 and the real incoming S4/S8 remain borrowed.
    asm volatile("sub $8,%%esp\n\t.cfi_adjust_cfa_offset 8\n\t"
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-16\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa 5,16\n\tlea 4(%%ebp),%%edx\n\tlea 16(%%ebp),%%eax\n\t"
        "and $-16,%%esp\n\tsub $8,%%esp\n\tpush %%edx\n\tpush %%eax\n\tcall %P[body]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,12\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        : : [body] "i"(&LobbyMembershipIncoming) : "memory", "cc");
}
} // namespace nfs::net
NFS_BIND_CODE(0x00853c30, nfs::net::SessionChannelSlots::ApplyLobbyMembership);
NFS_DIAGNOSTIC_CODE(0x00853c30, nfs::net::SessionChannelSlots::ApplyLobbyMembership);
