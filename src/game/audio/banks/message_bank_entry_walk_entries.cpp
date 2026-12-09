#include "game/audio/banks/message_bank_entry_walk.h"
#include "core/hook.h"

namespace nfs::audio {
// The raw forms borrow S+4; typed forms borrow the two words after pattern.
// Keeping those actual homes is necessary when a callback changes them.
__attribute__((naked, noipa)) void MessageBankEntryWalk::ScatterEntry(void*, void*) {
    __asm__ volatile(
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c0\n\t"
        "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret\n\t"
        : : "i"(&MessageBankEntryWalk::ScatterIncoming) : "memory");
}
__attribute__((naked, noipa)) void MessageBankEntryWalk::NotifyEntry(void*, void*) {
    __asm__ volatile(
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c0\n\t"
        "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret\n\t"
        : : "i"(&MessageBankEntryWalk::NotifyIncoming) : "memory");
}
__attribute__((naked, noipa)) void MessageBankEntryWalk::Scatter(void*, void*, void*) {
    __asm__ volatile(
        "leal 8(%%esp), %%eax\n\t"
        "movl 4(%%esp), %%edx\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c0\n\t"
        "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret\n\t"
        : : "i"(&MessageBankEntryWalk::ScatterIncoming) : "memory");
}
__attribute__((naked, noipa)) void MessageBankEntryWalk::Notify(void*, void*, void*) {
    __asm__ volatile(
        "leal 8(%%esp), %%eax\n\t"
        "movl 4(%%esp), %%edx\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c0\n\t"
        "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret\n\t"
        : : "i"(&MessageBankEntryWalk::NotifyIncoming) : "memory");
}
} // namespace nfs::audio
NFS_BIND_CODE(0x00833b81, nfs::audio::MessageBankEntryWalk::ScatterEntry);
NFS_DIAGNOSTIC_CODE(0x00833b81, nfs::audio::MessageBankEntryWalk::ScatterEntry);
NFS_BIND_CODE(0x00833cd9, nfs::audio::MessageBankEntryWalk::NotifyEntry);
NFS_DIAGNOSTIC_CODE(0x00833cd9, nfs::audio::MessageBankEntryWalk::NotifyEntry);
