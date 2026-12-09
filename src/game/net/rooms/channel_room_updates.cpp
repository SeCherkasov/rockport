#include "game/net/original_data/presence_text_records.h"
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
#include "core/original_data/shared/objects.h"
namespace nfs::str { int ParseInt(const char*, int); }
namespace nfs::sweep49 { void ReadRoom_845890(void*, const char*); }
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
void* Pointer(unsigned bits) { return reinterpret_cast<void*>(bits); }
int Signed(unsigned bits) { return std::bit_cast<int>(bits); }
const char* Text(unsigned bits) { return reinterpret_cast<const char*>(bits); }
struct DirectoryFrame { volatile unsigned list; volatile unsigned retained; };
struct MembershipFrame { volatile unsigned cell; volatile unsigned list; volatile unsigned room; };
static_assert(sizeof(DirectoryFrame) == 8 && offsetof(DirectoryFrame, retained) == 4);
static_assert(sizeof(MembershipFrame) == 12 && offsetof(MembershipFrame, room) == 8);

// HeapFree is source-void. Only its physical EAX is transported here; the seed
// is the native caller's last EAX, not a new semantic allocator result.
unsigned FreeReply(void*, unsigned) __attribute__((naked, noipa));
unsigned FreeReply(void*, unsigned) {
    asm volatile("push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\tsub $12,%%esp\n\t"
        "push 8(%%ebp)\n\tmov 12(%%ebp),%%eax\n\tcall %P[free]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : [free] "i"(&memory::HeapFree) : "memory", "cc");
}
unsigned ReplaceReply(FilteredList*, void*, void*, unsigned) __attribute__((naked, noipa));
unsigned ReplaceReply(FilteredList*, void*, void*, unsigned) {
    asm volatile("push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\tsub $4,%%esp\n\t"
        "push 16(%%ebp)\n\tpush 12(%%ebp)\n\tpush 8(%%ebp)\n\tmov 20(%%ebp),%%eax\n\t"
        "call %P[replace]\n\tmov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : [replace] "i"(&FilteredList::Replace) : "memory", "cc");
}
unsigned NextSyntheticRoom(SessionChannelSlots* self) {
    // DEC is modulo 32 bits, including the INT_MIN boundary.
    const unsigned id = Read(self, 0x1d38) - 1u;
    Store(self, 0x1d38, id);
    return id;
}
unsigned AnnounceDirectory(SessionChannelSlots* self, const char* text,
    NetworkNameTable* table, DirectoryFrame* frame) {
    void* const fresh = Alloc_78af00(0x124);
    sweep49::ReadRoom_845890(fresh, text);
    RecordCell* const cell = ChannelRecordTable::FindByName(self, 0,
        reinterpret_cast<const char*>(fresh) + 0x20);
    if (cell != nullptr) {
        (void)frame->list;
        void* const retained = RecordCell::Read(cell);
        const unsigned freshId = Read(fresh);
        frame->retained = reinterpret_cast<unsigned>(retained);
        if (freshId == 0 && Read(retained) != 0)
            return FreeReply(fresh, reinterpret_cast<unsigned>(retained));
        NetworkNameTable::RemoveInteger(table, Signed(Read(retained)));
        void* const released = Pointer(frame->retained);
        (void)FreeReply(released, reinterpret_cast<unsigned>(released));
        auto* const list = FilteredList::Borrow(Pointer(frame->list));
        FilteredList::Replace(list, cell, fresh);
        NetworkNameTable::InsertInteger(table, Signed(Read(fresh)), reinterpret_cast<unsigned>(cell));
        return SessionChannelSlots::NotifyRecord(self, 0, fresh, 0);
    }
    if (Read(fresh) == 0) Store(fresh, 0, NextSyntheticRoom(self));
    auto* const list = FilteredList::Borrow(Pointer(frame->list));
    void* const added = FilteredList::Append(list, fresh);
    NetworkNameTable::InsertInteger(table, Signed(Read(fresh)), reinterpret_cast<unsigned>(added));
    return SessionChannelSlots::NotifyRecord(self, 0, fresh, 1);
}
unsigned RetireDirectory(SessionChannelSlots* self, const char* text,
    NetworkNameTable* table, DirectoryFrame* frame) {
    const int id = str::ParseInt(ParameterLookup::Find(text, Text(NFS_AT_INT(rdata_008B6FE0, 8))), -1);
    if (id == 0) return 0;
    auto* const cell = static_cast<RecordCell*>(NetworkNameTable::FindInteger(table, id));
    if (cell == nullptr) return 0;
    (void)frame->list;
    void* const retained = RecordCell::Read(cell);
    const unsigned mask = *reinterpret_cast<const volatile unsigned char*>(
        reinterpret_cast<unsigned>(retained) + 8);
    frame->retained = reinterpret_cast<unsigned>(retained);
    NetworkNameTable::RemoveInteger(table, id);
    if ((mask & 2) != 0) {
        const unsigned synthetic = NextSyntheticRoom(self);
        void* const target = Pointer(frame->retained);
        Store(target, 0, synthetic);
        return NetworkNameTable::InsertInteger(table, Signed(synthetic), reinterpret_cast<unsigned>(cell));
    }
    auto* const list = FilteredList::Borrow(Pointer(frame->list));
    void* const removed = Pointer(FilteredList::RemoveNode(list, reinterpret_cast<FilteredList::Node*>(cell)));
    const unsigned notice = SessionChannelSlots::NotifyRecord(self, 0, removed, ~0u);
    return FreeReply(removed, notice);
}
unsigned DirectoryIncoming(const volatile unsigned*, DirectoryFrame*)
    __attribute__((noipa, force_align_arg_pointer));
unsigned DirectoryIncoming(const volatile unsigned* arguments, DirectoryFrame* frame) {
    auto* const self = reinterpret_cast<SessionChannelSlots*>(arguments[0]);
    auto* const table = NetworkNameTable::Borrow(ChannelRecordTable::KeyTable(self, 0));
    if (table == nullptr) return 0;
    void* const list = ChannelRecordTable::MemberList(self, 0);
    // The text cell is captured after both table/list providers have returned.
    const char* const text = Text(arguments[1]);
    frame->list = reinterpret_cast<unsigned>(list);
    if (ParameterLookup::Find(text, Text(NFS_AT_INT(rdata_008B6F04, 8))) != nullptr)
        return AnnounceDirectory(self, text, table, frame);
    return RetireDirectory(self, text, table, frame);
}
void CopyMemberWords(void* destination, const void* source) {
    // Native REP MOVSD moves forward, including overlapping source/destination.
    for (unsigned offset = 0; offset != 0xa0; offset += 4) {
        const unsigned word = Read(source, offset);
        Store(destination, offset, word);
    }
}
unsigned MembershipIncoming(const volatile unsigned*, MembershipFrame*)
    __attribute__((noipa, force_align_arg_pointer));
unsigned MembershipIncoming(const volatile unsigned* arguments, MembershipFrame* frame) {
    const char* const text = Text(arguments[1]);
    const int field = str::ParseInt(ParameterLookup::Find(text, Text(NFS_AT_INT(presenceSKey))), -1);
    if (field < 0) return static_cast<unsigned>(field);
    const unsigned roomBits = static_cast<unsigned>(field) + 0x18u;
    const int room = Signed(roomBits);
    frame->room = roomBits;
    if (room < 0x18 || room > 0x1c) return static_cast<unsigned>(field);
    auto* const initialSelf = reinterpret_cast<SessionChannelSlots*>(arguments[0]);
    auto* const table = NetworkNameTable::Borrow(ChannelRecordTable::KeyTable(initialSelf, roomBits));
    if (table == nullptr) return 0;
    auto* const list = FilteredList::Borrow(ChannelRecordTable::MemberList(initialSelf, roomBits));
    frame->list = reinterpret_cast<unsigned>(list);
    if (ParameterLookup::Find(text, Text(NFS_AT_INT(rdata_008B6F04, 8))) != nullptr) {
        void* const fresh = Alloc_78af00(0xa0);
        // Native rereads actual S8 after allocation instead of reusing text.
        const char* const freshText = Text(arguments[1]);
        RoomMemberRecord::Read(static_cast<RoomMemberRecord*>(fresh), freshText);
        void* const found = NetworkNameTable::FindInteger(table, Signed(Read(fresh)));
        frame->cell = reinterpret_cast<unsigned>(found);
        if (found != nullptr) {
            void* const storage = RecordCell::Read(RecordCell::Borrow(found));
            void* const currentCell = Pointer(frame->cell);
            const unsigned currentList = frame->list;
            CopyMemberWords(storage, fresh);
            const unsigned replaced = ReplaceReply(FilteredList::Borrow(Pointer(currentList)),
                currentCell, storage, currentList);
            (void)FreeReply(fresh, replaced);
            const int currentRoom = Signed(frame->room);
            auto* const self = Pointer(arguments[0]);
            return SessionChannelSlots::NotifyRecord(self, currentRoom, storage, 0);
        }
        void* const node = FilteredList::Append(list, fresh);
        NetworkNameTable::InsertInteger(table, Signed(Read(fresh)), reinterpret_cast<unsigned>(node));
        auto* const self = Pointer(arguments[0]);
        return SessionChannelSlots::NotifyRecord(self, room, fresh, 1);
    }
    const int key = str::ParseInt(ParameterLookup::Find(text, Text(NFS_AT_INT(rdata_008B6FE0, 8))), 0);
    void* const found = NetworkNameTable::FindInteger(table, key);
    frame->cell = reinterpret_cast<unsigned>(found);
    if (found == nullptr) return 0;
    NetworkNameTable::RemoveInteger(table, key);
    auto* const currentCell = reinterpret_cast<FilteredList::Node*>(frame->cell);
    void* const removed = Pointer(FilteredList::RemoveNode(list, currentCell));
    auto* const self = Pointer(arguments[0]);
    const unsigned notice = SessionChannelSlots::NotifyRecord(self, room, removed, ~0u);
    return FreeReply(removed, notice);
}
} // namespace

unsigned SessionChannelSlots::ApplyRoomDirectory(SessionChannelSlots*, const char*, unsigned) {
    // Preserve native list E-8 and retained-record E-4 homes. Third word is unused.
    asm volatile("sub $8,%%esp\n\t.cfi_adjust_cfa_offset 8\n\t"
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-16\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa 5,16\n\tlea 4(%%ebp),%%edx\n\tlea 16(%%ebp),%%eax\n\t"
        "and $-16,%%esp\n\tsub $8,%%esp\n\tpush %%edx\n\tpush %%eax\n\tcall %P[body]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,12\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        : : [body] "i"(&DirectoryIncoming) : "memory", "cc");
}
unsigned SessionChannelSlots::ApplyRoomMembership(SessionChannelSlots*, const char*, unsigned) {
    // Preserve native cell E-C, list E-8 and callback-visible room E-4 homes.
    asm volatile("sub $12,%%esp\n\t.cfi_adjust_cfa_offset 12\n\t"
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-20\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa 5,20\n\tlea 4(%%ebp),%%edx\n\tlea 20(%%ebp),%%eax\n\t"
        "and $-16,%%esp\n\tsub $8,%%esp\n\tpush %%edx\n\tpush %%eax\n\tcall %P[body]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,16\n\t"
        "add $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tret"
        : : [body] "i"(&MembershipIncoming) : "memory", "cc");
}
} // namespace nfs::net
NFS_BIND_CODE(0x008536a0, nfs::net::SessionChannelSlots::ApplyRoomDirectory);
NFS_DIAGNOSTIC_CODE(0x008536a0, nfs::net::SessionChannelSlots::ApplyRoomDirectory);
NFS_BIND_CODE(0x00853aa0, nfs::net::SessionChannelSlots::ApplyRoomMembership);
NFS_DIAGNOSTIC_CODE(0x00853aa0, nfs::net::SessionChannelSlots::ApplyRoomMembership);
