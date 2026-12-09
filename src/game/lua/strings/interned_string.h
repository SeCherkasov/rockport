#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/lua/state/value_stack.h"

namespace nfs::lua {

// The fixed header only; the allocation has byteLength trailing bytes and a NUL.
struct __attribute__((may_alias)) InternedString {
    InternedString* volatile next;
    unsigned char volatile kind;
    unsigned char volatile marked;
    unsigned char volatile reserved;
    unsigned char unk_07;
    unsigned volatile hash;
    unsigned volatile byteLength;

    static InternedString* __attribute__((naked, noipa)) NFS_REGPARM3 Allocate(
        unsigned hash, unsigned unusedEdx, unsigned unusedEcx,
        ValueStack* state, const char* text, unsigned length);
    static InternedString* __attribute__((naked, noipa)) Intern(
        ValueStack* state, const char* text, unsigned length);

private:
    static InternedString* AllocateArguments(unsigned hash, volatile unsigned* packet);
    static InternedString* InternArguments(volatile unsigned* packet);
};
static_assert(offsetof(InternedString, next) == 0);
static_assert(offsetof(InternedString, kind) == 4);
static_assert(offsetof(InternedString, marked) == 5);
static_assert(offsetof(InternedString, reserved) == 6);
static_assert(offsetof(InternedString, hash) == 8);
static_assert(offsetof(InternedString, byteLength) == 0xc);
static_assert(sizeof(InternedString) == 0x10);

// String-facing prefix of shared Lua storage, not its complete allocation.
struct __attribute__((may_alias)) InternedStringTable {
    InternedString* volatile* volatile buckets;
    int volatile count;
    int volatile capacity;
    unsigned char unk_0c[0x18];
    unsigned volatile allocatedBytes;

    static void __attribute__((naked, noipa)) Resize(ValueStack* state, int capacity);

private:
    static void ResizeArguments(volatile unsigned* packet);
};
static_assert(offsetof(InternedStringTable, buckets) == 0);
static_assert(offsetof(InternedStringTable, count) == 4);
static_assert(offsetof(InternedStringTable, capacity) == 8);
static_assert(offsetof(InternedStringTable, allocatedBytes) == 0x24);
static_assert(sizeof(InternedStringTable) == 0x28);

}  // namespace nfs::lua
