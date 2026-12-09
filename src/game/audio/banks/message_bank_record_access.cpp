#include "game/audio/banks/message_bank_layout.h"
#include "core/hook.h"
#include <cstddef>

namespace nfs::audio {
namespace {
struct __attribute__((may_alias)) FixedRecordHeader {
    unsigned char unk_00[8];
    unsigned char maskShape;
    unsigned char unk_09;
    unsigned char sectionFlags;
};
typedef unsigned AliasWord __attribute__((may_alias));
static_assert(sizeof(void*) == 4 && sizeof(unsigned) == 4);
static_assert(offsetof(FixedRecordHeader, maskShape) == 8);
static_assert(offsetof(FixedRecordHeader, unk_09) == 9);
static_assert(offsetof(FixedRecordHeader, sectionFlags) == 10);

volatile FixedRecordHeader& Header(void* record) {
    return *static_cast<volatile FixedRecordHeader*>(record);
}
void* Advance(void* block, unsigned offset) {
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(block) + offset);
}
} // namespace

// 832F20: eight-byte entries follow an eight-byte prefix; address sums wrap32.
__attribute__((noipa)) void* MessageBankLayout::RecordSlot(void* block, unsigned index) {
    return Advance(block, index * 8u + 8u);
}

// 832F81: widening is part of the full DWORD result.
__attribute__((noipa)) unsigned MessageBankLayout::ShapeNibble(void* record) {
    return Header(record).maskShape & 0x0fu;
}

// 832F8D: this leaf changes AL only. Keep the native high EAX pointer bits
// and untouched ECX/EDX at the raw entry, rather than extending a C++ bool.
__attribute__((naked, noipa)) unsigned char MessageBankLayout::SectionFlagBit(void*) {
    asm volatile("movl 4(%%esp),%%eax\n\tmovb 10(%%eax),%%al\n\t"
                 "andb $1,%%al\n\tret" : : : "memory");
}

// 832F97: resolve the byte selector before fetching the original block word.
__attribute__((noipa, force_align_arg_pointer)) void*
MessageBankLayout::MappedSlotIncoming(volatile Word* input) {
    auto* const map = reinterpret_cast<volatile unsigned char*>(input[1]);
    const unsigned index = input[2];
    unsigned selector = *static_cast<volatile unsigned char*>(Advance(
        const_cast<unsigned char*>(map), index));
    asm volatile("" : "+r"(selector) : : "memory");
    void* const block = reinterpret_cast<void*>(input[0]);
    return Advance(block, selector * 4u);
}

// 832FF5: the first destination can alias the record or the incoming packet.
// Hold the record, but read the second byte and destination after that store.
__attribute__((noipa, force_align_arg_pointer)) unsigned
MessageBankLayout::SplitShapeBytesIncoming(volatile Word* input) {
    void* const record = reinterpret_cast<void*>(input[0]);
    unsigned first = Header(record).maskShape;
    asm volatile("" : "+r"(first) : : "memory");
    auto* const firstOutput = reinterpret_cast<volatile AliasWord*>(input[1]);
    *firstOutput = first;
    unsigned second = Header(record).unk_09;
    asm volatile("" : "+r"(second) : : "memory");
    auto* const secondOutput = reinterpret_cast<volatile AliasWord*>(input[2]);
    *secondOutput = second;
    return second;
}

__attribute__((naked, noipa)) void* MessageBankLayout::MappedSlot(
    void*, const unsigned char*, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
        "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&MappedSlotIncoming) : "memory");
}

__attribute__((naked, noipa)) unsigned MessageBankLayout::SplitShapeBytes(
    void*, unsigned*, unsigned*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
        "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&SplitShapeBytesIncoming) : "memory");
}
} // namespace nfs::audio

NFS_BIND_CODE(0x00832f20, nfs::audio::MessageBankLayout::RecordSlot);
NFS_DIAGNOSTIC_CODE(0x00832f20, nfs::audio::MessageBankLayout::RecordSlot);
NFS_BIND_CODE(0x00832f81, nfs::audio::MessageBankLayout::ShapeNibble);
NFS_DIAGNOSTIC_CODE(0x00832f81, nfs::audio::MessageBankLayout::ShapeNibble);
NFS_BIND_CODE(0x00832f8d, nfs::audio::MessageBankLayout::SectionFlagBit);
NFS_DIAGNOSTIC_CODE(0x00832f8d, nfs::audio::MessageBankLayout::SectionFlagBit);
NFS_BIND_CODE(0x00832f97, nfs::audio::MessageBankLayout::MappedSlot);
NFS_DIAGNOSTIC_CODE(0x00832f97, nfs::audio::MessageBankLayout::MappedSlot);
NFS_BIND_CODE(0x00832ff5, nfs::audio::MessageBankLayout::SplitShapeBytes);
NFS_DIAGNOSTIC_CODE(0x00832ff5, nfs::audio::MessageBankLayout::SplitShapeBytes);
