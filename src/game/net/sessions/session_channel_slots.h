#pragma once
#include <cstddef>
namespace nfs::net {
// Observed channel-table prefix, not a complete session object.
struct __attribute__((packed, may_alias)) SessionChannelSlots {
    struct __attribute__((packed, may_alias)) Record {
        void* volatile map;
        void* volatile container;
        volatile unsigned callback;
        volatile unsigned context;
        unsigned char unk_10[4];
    };
    unsigned char unk_0000[0x10];
    volatile unsigned notificationGate;
    unsigned char unk_0014[0x1820];
    Record* volatile records;
    __attribute__((noipa, force_align_arg_pointer)) static unsigned Allocate(void* session);
    __attribute__((noipa, force_align_arg_pointer)) static unsigned Clear(void* session, int index);
    __attribute__((noipa, force_align_arg_pointer)) static unsigned Destroy(void* session);
    __attribute__((noipa, force_align_arg_pointer)) static unsigned Drain(void* session, int index, void* container);
    __attribute__((noipa, force_align_arg_pointer)) static unsigned ClearOne(unsigned index, Record* table);
    __attribute__((naked)) static unsigned AllocateNative(void* session);
    __attribute__((naked)) static unsigned ClearNative(void* session, int index);
    __attribute__((naked)) static unsigned DestroyNative(void* session);
    __attribute__((naked)) static unsigned DrainNative(void* session, int index, void* container);
    __attribute__((naked)) static unsigned ClearOneNative();
    // Native EAX is zero without a table, the slot on refusal, or the callback result.
    __attribute__((naked, noipa)) static unsigned NotifyRecord(void* session, int index, void* record, unsigned value);
    // Key-dispatch cdecl3 callbacks. The third word is unused; the full physical
    // EAX from the native operation remains visible to the dispatch caller.
    static unsigned ApplyRoomDirectory(SessionChannelSlots*, const char*, unsigned)
        __attribute__((naked, noipa));
    static unsigned ApplyRoomMembership(SessionChannelSlots*, const char*, unsigned)
        __attribute__((naked, noipa));
    // Lobby channel (+usr): original two consumed homes and unused dispatch word.
    // The reply is the full physical EAX of the final publication boundary.
    static unsigned ApplyLobbyMembership(SessionChannelSlots*, const char*, unsigned)
        __attribute__((naked, noipa));
private:
    __attribute__((noipa, force_align_arg_pointer)) static unsigned NotifyRecordBorrowed(const volatile unsigned* cells);
    __attribute__((noipa, force_align_arg_pointer)) static unsigned AllocateBorrowed(const volatile unsigned* cells);
    __attribute__((noipa, force_align_arg_pointer)) static unsigned ClearBorrowed(const volatile unsigned* cells);
    __attribute__((noipa, force_align_arg_pointer)) static unsigned DestroyBorrowed(unsigned incoming, const volatile unsigned* cells);
    __attribute__((noipa, force_align_arg_pointer)) static unsigned DrainBorrowed(const volatile unsigned* cells);
};
static_assert(sizeof(SessionChannelSlots::Record) == 20 &&
    offsetof(SessionChannelSlots::Record, container) == 4 &&
    offsetof(SessionChannelSlots::Record, callback) == 8 &&
    offsetof(SessionChannelSlots::Record, context) == 12);
static_assert(offsetof(SessionChannelSlots, notificationGate) == 0x10);
static_assert(offsetof(SessionChannelSlots, records) == 0x1834 && sizeof(SessionChannelSlots) == 0x1838);
}  // namespace nfs::net
