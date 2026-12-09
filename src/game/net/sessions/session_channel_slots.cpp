#include "game/net/containers/network_name_lookup.h"
#include "game/net/containers/filtered_list.h"
#include "game/memory/allocation/heap.h"
#include "game/net/sessions/session_channel_slots.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
namespace nfs::net {
void* Alloc_78af00(unsigned size);
namespace {
SessionChannelSlots::Record* Slot(SessionChannelSlots::Record* table, unsigned index) {
    return reinterpret_cast<SessionChannelSlots::Record*>(reinterpret_cast<unsigned>(table) + index * 20u);
}
// The slot supplies a late call target. Forward the original three cdecl
// words and live registers without interpreting the callback's EAX.
__attribute__((naked, noipa)) unsigned InvokeRecordCallback(SessionChannelSlots::Record*, void*,
        unsigned*, unsigned, unsigned) {
    asm volatile("push %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "push %%esi\n\t.cfi_offset 6,-12\n\tand $-16,%%esp\n\tsub $16,%%esp\n\t"
        "mov 20(%%ebp),%%eax\n\tmov %%eax,8(%%esp)\n\t"
        "mov 8(%%ebp),%%eax\n\tmov 12(%%ebp),%%edx\n\t"
        "mov 16(%%ebp),%%ecx\n\tmov 24(%%ebp),%%esi\n\t"
        "mov %%edx,(%%esp)\n\tmov %%ecx,4(%%esp)\n\ttest %%esi,%%esi\n\tcall *8(%%eax)\n\t"
        "lea -4(%%ebp),%%esp\n\tpop %%esi\n\t.cfi_restore 6\n\t"
        "pop %%ebp\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        ::: "memory", "cc");
}
// Preserve the physical EAX of the accepted source-void free provider.
__attribute__((naked, noipa)) unsigned FreeReply(void*) {
    asm volatile("push %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "and $-16,%%esp\n\tsub $16,%%esp\n\t"
        "mov 8(%%ebp),%%eax\n\tmov %%eax,(%%esp)\n\tcall %P[free]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        :: [free] "i" (&::nfs::memory::HeapFree) : "memory");
}
}
unsigned SessionChannelSlots::ClearOne(unsigned index, Record* table) {
    Record* const slot = Slot(table, index);
    void* const first = slot->map;
    if (first == nullptr) return 0;
    unsigned record = NetworkNameTable::PopAny(NetworkNameTable::Borrow(first));
    while (record != 0) {
        void* const pool = slot->container;
        const unsigned block = ::nfs::net::FilteredList::RemoveNode(::nfs::net::FilteredList::Borrow(pool), reinterpret_cast<::nfs::net::FilteredList::Node*>(reinterpret_cast<void*>(record)));
        FreeReply(reinterpret_cast<void*>(block));
        void* const map = slot->map;
        record = NetworkNameTable::PopAny(NetworkNameTable::Borrow(map));
    }
    return record;
}
unsigned SessionChannelSlots::AllocateBorrowed(const volatile unsigned* cells) {
    auto* const table = static_cast<Record*>(Alloc_78af00(0x244));
    // Native84494D reads the actual owner cell only after allocation returns.
    const unsigned owner = cells[0];
    reinterpret_cast<SessionChannelSlots*>(owner)->records = table;
    if (table == nullptr) return owner;
    ::nfs::FillWords(table, 0u, 0x91u);
    return 0;
}
unsigned SessionChannelSlots::Allocate(void* session) {
    volatile unsigned owner = reinterpret_cast<unsigned>(session);
    return AllocateBorrowed(&owner);
}
unsigned SessionChannelSlots::ClearBorrowed(const volatile unsigned* cells) {
    const unsigned owner = cells[0];
    Record* const table = reinterpret_cast<SessionChannelSlots*>(owner)->records;
    if (table == nullptr) return owner;
    const int index = static_cast<int>(cells[1]);
    if (index != -1) return ClearOne(static_cast<unsigned>(index), table);
    unsigned reply = 0;
    for (unsigned slot = 0; slot < 29; ++slot) reply = ClearOne(slot, table);
    return reply;
}
unsigned SessionChannelSlots::Clear(void* session, int index) {
    volatile unsigned cells[]{reinterpret_cast<unsigned>(session), static_cast<unsigned>(index)};
    return ClearBorrowed(cells);
}
unsigned SessionChannelSlots::DestroyBorrowed(unsigned incoming, const volatile unsigned* cells) {
    auto* const self = reinterpret_cast<SessionChannelSlots*>(cells[0]);
    Record* const table = self->records;
    if (table == nullptr) return incoming;
    for (unsigned i = 0; i < 29; ++i) {
        Record* const slot = Slot(table, i);
        if (slot->map == nullptr) continue;
        ClearOne(i, table);
        void* const map = slot->map;
        NetworkNameTable::Destroy(NetworkNameTable::Borrow(map));
        void* const pool = slot->container;
        FilteredList::Destroy(static_cast<FilteredList*>(pool));
    }
    const unsigned reply = FreeReply(table);
    self->records = nullptr;
    return reply;
}
unsigned SessionChannelSlots::Destroy(void* session) {
    volatile unsigned owner = reinterpret_cast<unsigned>(session);
    // Direct consumers discard EAX; only the raw entry has an incoming-EAX contract.
    return DestroyBorrowed(0, &owner);
}
unsigned SessionChannelSlots::DrainBorrowed(const volatile unsigned* cells) {
    const unsigned owner = cells[0];
    Record* const table = reinterpret_cast<SessionChannelSlots*>(owner)->records;
    if (table == nullptr) return owner;
    const int index = static_cast<int>(cells[1]);
    if (index < 0 || index >= 29) return owner;
    void* const container = reinterpret_cast<void*>(cells[2]);
    if (container == nullptr) return owner;
    void* const map = reinterpret_cast<void*>(::nfs::net::FilteredList::AssociatedWord(::nfs::net::FilteredList::Borrow(container)));
    unsigned record = NetworkNameTable::PopAny(NetworkNameTable::Borrow(map));
    while (record != 0) {
        const unsigned block = ::nfs::net::FilteredList::RemoveNode(::nfs::net::FilteredList::Borrow(container), reinterpret_cast<::nfs::net::FilteredList::Node*>(reinterpret_cast<void*>(record)));
        FreeReply(reinterpret_cast<void*>(block));
        record = NetworkNameTable::PopAny(NetworkNameTable::Borrow(map));
    }
    NetworkNameTable::Destroy(NetworkNameTable::Borrow(map));
    FilteredList::Destroy(static_cast<FilteredList*>(container));
    Record* const slot = Slot(table, static_cast<unsigned>(index));
    if (slot->container == container) {
        slot->map = nullptr;
        slot->container = nullptr;
    }
    slot->callback = 0;
    slot->context = 0;
    return reinterpret_cast<unsigned>(slot);
}
unsigned SessionChannelSlots::Drain(void* session, int index, void* container) {
    volatile unsigned cells[]{reinterpret_cast<unsigned>(session), static_cast<unsigned>(index),
        reinterpret_cast<unsigned>(container)};
    return DrainBorrowed(cells);
}
unsigned SessionChannelSlots::NotifyRecordBorrowed(const volatile unsigned* cells) {
    auto* const session = reinterpret_cast<SessionChannelSlots*>(cells[0]);
    Record* const table = session->records;
    if (table == nullptr) return 0;
    const unsigned index = cells[1];
    Record* const slot = Slot(table, index);
    if (session->notificationGate == 0) return reinterpret_cast<unsigned>(slot);
    const unsigned checkedCallback = slot->callback;
    if (checkedCallback == 0) return reinterpret_cast<unsigned>(slot);

    unsigned notice[]{0u, 2u, index, cells[3], reinterpret_cast<unsigned>(slot->container), cells[2]};
    const unsigned context = slot->context;
    return InvokeRecordCallback(slot, session, notice, context, checkedCallback);
}
unsigned SessionChannelSlots::NotifyRecord([[maybe_unused]] void* session, [[maybe_unused]] int index,
        [[maybe_unused]] void* record, [[maybe_unused]] unsigned value) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: [body] "i" (&SessionChannelSlots::NotifyRecordBorrowed) : "memory", "cc");
}
unsigned SessionChannelSlots::ClearOneNative() {
    asm volatile("push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        :: [body] "i" (&SessionChannelSlots::ClearOne) : "memory", "cc");
}
unsigned SessionChannelSlots::AllocateNative([[maybe_unused]] void* session) {
    asm volatile("lea 4(%%esp),%%ecx\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: [body] "i" (&SessionChannelSlots::AllocateBorrowed) : "memory", "cc");
}
unsigned SessionChannelSlots::ClearNative([[maybe_unused]] void* session, [[maybe_unused]] int index) {
    asm volatile("lea 4(%%esp),%%ecx\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: [body] "i" (&SessionChannelSlots::ClearBorrowed) : "memory", "cc");
}
unsigned SessionChannelSlots::DestroyNative([[maybe_unused]] void* session) {
    asm volatile("lea 4(%%esp),%%ecx\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        :: [body] "i" (&SessionChannelSlots::DestroyBorrowed) : "memory", "cc");
}
unsigned SessionChannelSlots::DrainNative([[maybe_unused]] void* session, [[maybe_unused]] int index,
        [[maybe_unused]] void* container) {
    asm volatile("lea 4(%%esp),%%ecx\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: [body] "i" (&SessionChannelSlots::DrainBorrowed) : "memory", "cc");
}
}  // namespace nfs::net
NFS_BIND_CODE(0x008448f0, nfs::net::SessionChannelSlots::ClearOneNative);
NFS_DIAGNOSTIC_CODE(0x008448f0, nfs::net::SessionChannelSlots::ClearOneNative);
NFS_BIND_CODE(0x00844940, nfs::net::SessionChannelSlots::AllocateNative);
NFS_DIAGNOSTIC_CODE(0x00844940, nfs::net::SessionChannelSlots::AllocateNative);
NFS_BIND_CODE(0x00844970, nfs::net::SessionChannelSlots::ClearNative);
NFS_DIAGNOSTIC_CODE(0x00844970, nfs::net::SessionChannelSlots::ClearNative);
NFS_BIND_CODE(0x008449b0, nfs::net::SessionChannelSlots::DestroyNative);
NFS_DIAGNOSTIC_CODE(0x008449b0, nfs::net::SessionChannelSlots::DestroyNative);
NFS_BIND_CODE(0x00844b00, nfs::net::SessionChannelSlots::DrainNative);
NFS_DIAGNOSTIC_CODE(0x00844b00, nfs::net::SessionChannelSlots::DrainNative);
NFS_BIND_CODE(0x00844fb0, nfs::net::SessionChannelSlots::NotifyRecord);
NFS_DIAGNOSTIC_CODE(0x00844fb0, nfs::net::SessionChannelSlots::NotifyRecord);
