#include "game/audio/banks/message_bank_directory_lookup.h"
#include "core/hook.h"

namespace nfs::audio {
__attribute__((naked, noipa)) int MessageBankDirectoryLookup::LookupCompact(void*, const void*, unsigned, unsigned, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %c0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret" : : "i"(&CompactIncoming) : "memory");
}
__attribute__((naked, noipa)) int MessageBankDirectoryLookup::LookupAlternate(void*, const void*, unsigned, unsigned, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %c0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret" : : "i"(&CompactIncoming) : "memory");
}
__attribute__((naked, noipa)) int MessageBankDirectoryLookup::LookupExtended(void*, const void*, unsigned, unsigned, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %c0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret" : : "i"(&ExtendedIncoming) : "memory");
}
} // namespace nfs::audio
NFS_BIND_CODE(0x0083123c, nfs::audio::MessageBankDirectoryLookup::LookupCompact);
NFS_DIAGNOSTIC_CODE(0x0083123c, nfs::audio::MessageBankDirectoryLookup::LookupCompact);
NFS_BIND_CODE(0x0083132b, nfs::audio::MessageBankDirectoryLookup::LookupAlternate);
NFS_DIAGNOSTIC_CODE(0x0083132b, nfs::audio::MessageBankDirectoryLookup::LookupAlternate);
NFS_BIND_CODE(0x0083141a, nfs::audio::MessageBankDirectoryLookup::LookupExtended);
NFS_DIAGNOSTIC_CODE(0x0083141a, nfs::audio::MessageBankDirectoryLookup::LookupExtended);
NFS_BIND_CODE(0x008315e6, nfs::audio::MessageBankDirectoryLookup::FindFunction);
NFS_DIAGNOSTIC_CODE(0x008315e6, nfs::audio::MessageBankDirectoryLookup::FindFunction);
NFS_BIND_CODE(0x00831611, nfs::audio::MessageBankDirectoryLookup::FindRecord);
NFS_DIAGNOSTIC_CODE(0x00831611, nfs::audio::MessageBankDirectoryLookup::FindRecord);
NFS_BIND_CODE(0x0083163c, nfs::audio::MessageBankDirectoryLookup::FindExtendedRecord);
NFS_DIAGNOSTIC_CODE(0x0083163c, nfs::audio::MessageBankDirectoryLookup::FindExtendedRecord);
