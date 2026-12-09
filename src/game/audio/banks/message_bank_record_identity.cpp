#include "game/audio/banks/message_bank_layout.h"
#include "core/hook.h"
#include <cstddef>

namespace nfs::audio {
namespace {
struct __attribute__((may_alias)) RecordClassWord {
    volatile unsigned short low;
    volatile unsigned char middle;
    volatile unsigned char high;
};
typedef unsigned char AliasByte __attribute__((may_alias));
typedef unsigned short AliasHalf __attribute__((may_alias));
static_assert(sizeof(unsigned) == 4 && sizeof(void*) == 4);
static_assert(sizeof(RecordClassWord) == 4);
static_assert(offsetof(RecordClassWord, low) == 0);
static_assert(offsetof(RecordClassWord, middle) == 2);
static_assert(offsetof(RecordClassWord, high) == 3);
} // namespace

// 831C8B..831CA7: construct the class in the original first argument word.
// Each next source is read after the preceding BYTE/WORD publication.
__attribute__((noipa, force_align_arg_pointer)) unsigned
MessageBankLayout::ComposeRecordClassIncoming(volatile Word* input) {
    auto* const bytes = reinterpret_cast<volatile AliasByte*>(input);
    auto& result = *reinterpret_cast<RecordClassWord*>(const_cast<Word*>(input));
    const unsigned char high = bytes[0];
    result.high = high;
    const unsigned char middle = bytes[4];
    result.middle = middle;
    const unsigned short low = *reinterpret_cast<volatile AliasHalf*>(bytes + 8);
    result.low = low;
    return input[0];
}

// Borrow original argument words and retain native ECX/EDX across the C++ body.
__attribute__((naked, noipa)) unsigned MessageBankLayout::ComposeRecordClass(unsigned, unsigned, unsigned) {
    asm volatile("push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 2, -8\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 1, -12\n\t"
                 "lea 12(%%esp), %%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %c0\n\t"
                 "add $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
                 "pop %%ecx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 1\n\t"
                 "pop %%edx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 2\n\tret"
                 : : "i"(&MessageBankLayout::ComposeRecordClassIncoming));
}

} // namespace nfs::audio
NFS_BIND_CODE(0x00831c8b, nfs::audio::MessageBankLayout::ComposeRecordClass);
NFS_DIAGNOSTIC_CODE(0x00831c8b, nfs::audio::MessageBankLayout::ComposeRecordClass);
