#include "game/net/quantizers/int_quantizer_descriptor.h"
#include "game/string/string.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {
namespace {
int SignedWord(unsigned word) {
    int result;
    __builtin_memcpy(&result, &word, sizeof result);
    return result;
}
}  // namespace

// Native 0x78A1D0 initializes the integer fields before clearing the name.
void IntQuantizerDescriptor144::Initialize() {
    bit_count_12c = 0;
    low_130 = 0;
    high_134 = 0;
    above_138 = 0;
    below_13c = 0;
    described_140 = 0;
    str::Copy(reinterpret_cast<char*>(this),
              reinterpret_cast<const char*>(NFS_AT_INT(sharedZeroSentinel)));
}

unsigned IntQuantizerDescriptor144::Describe(const char* name, int low, int high) {
    const volatile unsigned homes[3] = {
        reinterpret_cast<unsigned>(name), static_cast<unsigned>(low),
        static_cast<unsigned>(high)};
    return DescribeBorrowed(this, homes);
}

// 78A220 captures only name before Copy. High and low are read, in that
// order, from their actual cells after Copy has completely returned.
unsigned IntQuantizerDescriptor144::DescribeBorrowed(
    IntQuantizerDescriptor144* self, const volatile unsigned* incoming) {
    const char* const name = reinterpret_cast<const char*>(incoming[0]);
    str::Copy(reinterpret_cast<char*>(self), name);
    const unsigned high = incoming[2];
    const unsigned low = incoming[1];
    const unsigned span = high - low + 1u;
    self->low_130 = low;
    self->high_134 = high;
    self->bit_count_12c = 0;
    if (span != 0) {
        unsigned bits = 0;
        unsigned reach;
        do {
            ++bits;
            reach = 1u << (bits & 31u);
        } while (reach < span);
        self->bit_count_12c = bits;
    }
    self->above_138 = high + 1u;
    self->below_13c = low - 1u;
    self->described_140 = 1;
    return span;
}

int IntQuantizerDescriptor144::Encode(int value) const {
    const volatile unsigned home = static_cast<unsigned>(value);
    return EncodeBorrowed(this, &home);
}

int IntQuantizerDescriptor144::EncodeBorrowed(
    const IntQuantizerDescriptor144* self,
    const volatile unsigned* incoming) {
    const unsigned low = self->low_130;
    int value = SignedWord(incoming[0]);
    if (value < SignedWord(low)) value = SignedWord(low);
    const unsigned high = self->high_134;
    if (value > SignedWord(high)) value = SignedWord(high);
    return SignedWord(static_cast<unsigned>(value) - low);
}

int IntQuantizerDescriptor144::Decode(unsigned offset) const {
    const volatile unsigned home = offset;
    return DecodeBorrowed(this, &home);
}

int IntQuantizerDescriptor144::DecodeBorrowed(
    const IntQuantizerDescriptor144* self,
    const volatile unsigned* incoming) {
    const unsigned low = self->low_130;
    const unsigned offset = incoming[0];
    return SignedWord(low + offset);
}

unsigned IntQuantizerDescriptor144::DescribeNative(
    IntQuantizerDescriptor144*, const char*, int, int) {
    asm volatile(
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "leal 8(%%esp), %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "ret $12"
        : : "i"(&IntQuantizerDescriptor144::DescribeBorrowed) : "memory", "cc");
}
int IntQuantizerDescriptor144::EncodeNative(const IntQuantizerDescriptor144*, int) {
    asm volatile(
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "leal 8(%%esp), %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "ret $4"
        : : "i"(&IntQuantizerDescriptor144::EncodeBorrowed) : "memory", "cc");
}
int IntQuantizerDescriptor144::DecodeNative(const IntQuantizerDescriptor144*, unsigned) {
    asm volatile(
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "leal 8(%%esp), %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "ret $4"
        : : "i"(&IntQuantizerDescriptor144::DecodeBorrowed) : "memory", "cc");
}
}  // namespace nfs::net

NFS_BIND_CODE(0x0078A220, nfs::net::IntQuantizerDescriptor144::DescribeNative);
NFS_DIAGNOSTIC_CODE(0x0078A220, nfs::net::IntQuantizerDescriptor144::DescribeNative);
NFS_BIND_CODE(0x0078A290, nfs::net::IntQuantizerDescriptor144::EncodeNative);
NFS_DIAGNOSTIC_CODE(0x0078A290, nfs::net::IntQuantizerDescriptor144::EncodeNative);
NFS_BIND_CODE(0x0078A2C0, nfs::net::IntQuantizerDescriptor144::DecodeNative);
NFS_DIAGNOSTIC_CODE(0x0078A2C0, nfs::net::IntQuantizerDescriptor144::DecodeNative);
