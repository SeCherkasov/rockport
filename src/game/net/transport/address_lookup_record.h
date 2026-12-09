#pragma once
#include <cstddef>
#include <cstdint>

namespace nfs::net {
struct AddressLookupArguments;

// The 0x5C-byte asynchronous lookup allocation, including its two callback slots.
struct __attribute__((may_alias)) AddressLookupRecord {
    using PollFn = int(AddressLookupRecord*);
    using ReleaseFn = unsigned(AddressLookupRecord*);

    __attribute__((naked)) static AddressLookupRecord* Create(const char* name, int timeout);
    static int Poll(AddressLookupRecord* record);
    __attribute__((noipa, force_align_arg_pointer)) static unsigned Release(AddressLookupRecord* record);
    __attribute__((noipa, force_align_arg_pointer)) static int Resolve(AddressLookupRecord* record);
    __attribute__((noipa, force_align_arg_pointer)) static unsigned Wait(const char* name, int timeout);

    volatile int32_t state;
    volatile uint32_t address;
    PollFn* volatile poll;
    ReleaseFn* volatile release;
    signed char name[0x40];
    unsigned char unk_50[4];
    volatile unsigned completed;
    unsigned char unk_58[4];
private:
    __attribute__((noipa, force_align_arg_pointer))
    static AddressLookupRecord* CreateBorrowed(AddressLookupArguments* arguments);
    static bool HasNumericShape(const volatile signed char* text);
    void ParseNumeric(const volatile signed char* text);
    void StartWorker(unsigned* threadId);
};
static_assert(sizeof(AddressLookupRecord) == 0x5c);
static_assert(offsetof(AddressLookupRecord, address) == 4);
static_assert(offsetof(AddressLookupRecord, poll) == 8);
static_assert(offsetof(AddressLookupRecord, release) == 0xc);
static_assert(offsetof(AddressLookupRecord, name) == 0x10);
static_assert(offsetof(AddressLookupRecord, completed) == 0x54);
}  // namespace nfs::net
