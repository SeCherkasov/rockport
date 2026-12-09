#include "game/audio/banks/message_bank_records.h"
#include "core/hook.h"

namespace nfs::audio {
// The lookup writes an otherwise uninitialized word twelve bytes below input.
// Borrow the original incoming words so output pointers stay fresh after it.
#define NFS_MESSAGE_BANK_ENTRY(Return, Name, Args, Body) \
    __attribute__((naked, noipa)) Return MessageBankRecords::Name Args { \
        asm volatile("subl $8,%%esp\n\t.cfi_adjust_cfa_offset 8\n\t" \
            "leal 12(%%esp),%%eax\n\tmovl %%esp,%%edx\n\t" \
            "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t" \
            "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t" \
            "call %c[body]\n\taddl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t" \
            "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret" \
            : : [body] "i"(&Body) : "memory"); \
    }
NFS_MESSAGE_BANK_ENTRY(void*, Find, (void*), FindIncoming)
NFS_MESSAGE_BANK_ENTRY(int, ReadRoute, (void*, void*), RouteIncoming)
NFS_MESSAGE_BANK_ENTRY(int, ReadKind, (void*, unsigned*), KindIncoming)
NFS_MESSAGE_BANK_ENTRY(int, ReadTableEnd, (void*, void**), TableEndIncoming)
NFS_MESSAGE_BANK_ENTRY(unsigned, ReadCount, (void*), CountIncoming)
#undef NFS_MESSAGE_BANK_ENTRY
} // namespace nfs::audio

NFS_BIND_CODE(0x00831d15, nfs::audio::MessageBankRecords::Find);
NFS_DIAGNOSTIC_CODE(0x00831d15, nfs::audio::MessageBankRecords::Find);
NFS_BIND_CODE(0x00831d65, nfs::audio::MessageBankRecords::ReadRoute);
NFS_DIAGNOSTIC_CODE(0x00831d65, nfs::audio::MessageBankRecords::ReadRoute);
NFS_BIND_CODE(0x00831d8f, nfs::audio::MessageBankRecords::ReadKind);
NFS_DIAGNOSTIC_CODE(0x00831d8f, nfs::audio::MessageBankRecords::ReadKind);
NFS_BIND_CODE(0x00831dbc, nfs::audio::MessageBankRecords::ReadTableEnd);
NFS_DIAGNOSTIC_CODE(0x00831dbc, nfs::audio::MessageBankRecords::ReadTableEnd);
NFS_BIND_CODE(0x00831e0b, nfs::audio::MessageBankRecords::ReadCount);
NFS_DIAGNOSTIC_CODE(0x00831e0b, nfs::audio::MessageBankRecords::ReadCount);
