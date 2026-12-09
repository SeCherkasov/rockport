#pragma once

#include <cstddef>
#include <cstdint>

namespace nfs::net {

// 0x007A0EB0/0x00794B60/0x0079FCB0 reserve this 0x40C-byte local record.
// 0x0078A310 reads/writes the signed DWORD at +0x400; 0x0078A3A0
// reads/writes the signed DWORD at +0x404. Payload walkers retain their
// original unchecked address arithmetic; this storage grants no reach bound.
struct BitStreamRecord {
    std::uint8_t payload[0x400];
    std::int32_t field_400;
    std::int32_t field_404;
    std::uint8_t field_408;
    std::uint8_t unk_409[3];

#if defined(__i386__)
    static BitStreamRecord* Reset(void* record)
        __attribute__((force_align_arg_pointer, noipa));
    static unsigned Write(void* record, unsigned value, int count)
        __attribute__((force_align_arg_pointer, noipa));
    static unsigned Read(void* record, void* out, int count)
        __attribute__((force_align_arg_pointer, noipa));

    // Original register/stack adapters and packet helpers await their native port.
    static BitStreamRecord* ResetNative(void* record)
        __attribute__((thiscall, naked));
    static void WriteBytes(void* record, const void* data, int count)
        __attribute__((force_align_arg_pointer, noipa));
    static unsigned WriteBytesBorrowed(unsigned record, volatile unsigned* cells,
        unsigned incoming) __attribute__((force_align_arg_pointer, noipa));
    static unsigned WriteBytesNative(void*, const void*, int) __attribute__((thiscall, naked));
    static int ReadBytes(void* record, void* out, int count)
        __attribute__((force_align_arg_pointer, noipa));
    static int ReadBytesBorrowed(unsigned record, volatile unsigned* cells)
        __attribute__((force_align_arg_pointer, noipa));
    static int ReadBytesNative(void*, void*, int) __attribute__((thiscall, naked));
    static unsigned WriteString(void* record, const char* text)
        __attribute__((force_align_arg_pointer, noipa));
    static unsigned WriteStringBorrowed(unsigned record, volatile unsigned* cells)
        __attribute__((force_align_arg_pointer, noipa));
    static unsigned WriteStringNative(void*, const char*) __attribute__((thiscall, naked));
    static int ReadString(void* record, void* out, unsigned limit)
        __attribute__((force_align_arg_pointer, noipa));
    static int ReadStringBorrowed(unsigned record, volatile unsigned* cells)
        __attribute__((force_align_arg_pointer, noipa));
    static int ReadStringNative(void*, void*, unsigned) __attribute__((thiscall, naked));
    static unsigned WriteCounted(void* record, const void* data, int length)
        __attribute__((force_align_arg_pointer, noipa));
    static unsigned WriteCountedBorrowed(unsigned record, volatile unsigned* cells)
        __attribute__((force_align_arg_pointer, noipa));
    static unsigned WriteCountedNative(void*, const void*, int) __attribute__((thiscall, naked));
    static int ReadCounted(void* record, void* out, unsigned limit)
        __attribute__((force_align_arg_pointer, noipa));
    static int ReadCountedBorrowed(unsigned record, volatile unsigned* cells,
        volatile unsigned* header) __attribute__((force_align_arg_pointer, noipa));
    static int ReadCountedNative(void*, void*, unsigned) __attribute__((thiscall, naked));
    static unsigned WriteBorrowed(unsigned record, volatile unsigned* cells)
        __attribute__((force_align_arg_pointer, noipa));
    static unsigned WriteNative(void*, unsigned, int) __attribute__((thiscall, naked));
    static unsigned ReadBorrowed(unsigned record, volatile unsigned* cells)
        __attribute__((force_align_arg_pointer, noipa));
    static unsigned ReadNative(void*, void*, int) __attribute__((thiscall, naked));
#else
    static BitStreamRecord* Reset(void* record) __attribute__((noipa));
    static unsigned Write(void* record, unsigned value, int count) __attribute__((noipa));
    static unsigned Read(void* record, void* out, int count) __attribute__((noipa));
#endif
};
static_assert(offsetof(BitStreamRecord, payload) == 0);
static_assert(sizeof(BitStreamRecord::payload) == 0x400);
static_assert(offsetof(BitStreamRecord, field_400) == 0x400);
static_assert(offsetof(BitStreamRecord, field_404) == 0x404);
static_assert(offsetof(BitStreamRecord, field_408) == 0x408);
static_assert(offsetof(BitStreamRecord, unk_409) == 0x409);
static_assert(sizeof(BitStreamRecord) == 0x40C);
static_assert(alignof(BitStreamRecord) == 4);

}  // namespace nfs::net
