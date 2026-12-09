#include "game/audio/banks/message_bank_runtime.h"
#include "core/hook.h"
#include "game/audio/original_data/objects.h"

namespace nfs::audio {
namespace {
typedef void* AliasPointer __attribute__((may_alias));
typedef unsigned char AliasByte __attribute__((may_alias));
static_assert(sizeof(void*) == 4 && sizeof(unsigned) == 4);
volatile AliasByte& RegistryClosed() {
    return *reinterpret_cast<volatile AliasByte*>(NFS_AT(bss_009C29DE));
}
volatile AliasPointer& PrimaryRegistry() {
    return *reinterpret_cast<volatile AliasPointer*>(NFS_AT(bss_009C29D4));
}
volatile AliasPointer& SecondaryRegistry() {
    return *reinterpret_cast<volatile AliasPointer*>(NFS_AT(bss_009C29D8));
}
volatile AliasByte& RegistryChanged() {
    return *reinterpret_cast<volatile AliasByte*>(NFS_AT(bss_009C29D0));
}
} // namespace

// 830F8C..830FBA: the refused gate does not read the original S+4 word.
__attribute__((noipa, force_align_arg_pointer)) int
MessageBankRuntime::PublishSecondaryIncoming(volatile Word* input) {
    if (RegistryClosed() != 0) return -7;
    if (PrimaryRegistry() != nullptr) PrimaryRegistry() = nullptr;
    // The caller's word can alias the primary slot: fetch it after the clear.
    void* const object = reinterpret_cast<void*>(input[0]);
    SecondaryRegistry() = object;
    RegistryChanged() = 1;
    return 0;
}

// Borrow original argument words and retain native ECX/EDX across the C++ body.
__attribute__((naked, noipa)) int MessageBankRuntime::PublishSecondary(void*) {
    asm volatile("push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 2, -8\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 1, -12\n\t"
                 "lea 12(%%esp), %%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %c0\n\t"
                 "add $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
                 "pop %%ecx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 1\n\t"
                 "pop %%edx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 2\n\tret"
                 : : "i"(&MessageBankRuntime::PublishSecondaryIncoming));
}

} // namespace nfs::audio
NFS_BIND_CODE(0x00830f8c, nfs::audio::MessageBankRuntime::PublishSecondary);
NFS_DIAGNOSTIC_CODE(0x00830f8c, nfs::audio::MessageBankRuntime::PublishSecondary);
