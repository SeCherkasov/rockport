#include "game/audio/banks/message_bank_layout.h"
#include "core/hook.h"

namespace nfs::audio {
__attribute__((naked, noipa)) int MessageBankLayout::ReadOptionalSection(void*, OptionalSection*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
        "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&ReadOptionalSectionIncoming) : "memory");
}
__attribute__((naked, noipa)) unsigned MessageBankLayout::ReadWord(void*, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
        "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&ReadWordIncoming) : "memory");
}
__attribute__((naked, noipa)) void MessageBankLayout::ApplyTaggedFlags(
    void*, void*, const unsigned char*) {
    asm volatile("leal 8(%%esp),%%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tpushl 8(%%esp)\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        : : [body] "i"(&ApplyTaggedFlagsIncoming) : "memory");
}
__attribute__((naked, noipa)) void NFS_REGPARM3 MessageBankLayout::ApplyTaggedFlagsEntry(
    void*, int, int, void*, const unsigned char*) {
    asm volatile("leal 4(%%esp),%%edx\n\tpushl %%edx\n\t"
        ".cfi_adjust_cfa_offset 4\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        : : [body] "i"(&ApplyTaggedFlagsIncoming) : "memory");
}
__attribute__((naked, noipa)) void NFS_REGPARM3 MessageBankLayout::ClearFlagEntry(
    int, int, int, void*) {
    asm volatile("pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 8(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        : : [body] "i"(&ClearFlag) : "memory");
}
} // namespace nfs::audio
NFS_BIND_CODE(0x00832616, nfs::audio::MessageBankLayout::HeaderEnd);
NFS_DIAGNOSTIC_CODE(0x00832616, nfs::audio::MessageBankLayout::HeaderEnd);
NFS_BIND_CODE(0x00832634, nfs::audio::MessageBankLayout::RowBase);
NFS_DIAGNOSTIC_CODE(0x00832634, nfs::audio::MessageBankLayout::RowBase);
NFS_BIND_CODE(0x00833215, nfs::audio::MessageBankLayout::ClearFlagEntry);
NFS_DIAGNOSTIC_CODE(0x00833215, nfs::audio::MessageBankLayout::ClearFlagEntry);
NFS_BIND_CODE(0x0083264d, nfs::audio::MessageBankLayout::Rows);
NFS_DIAGNOSTIC_CODE(0x0083264d, nfs::audio::MessageBankLayout::Rows);
NFS_BIND_CODE(0x00832f04, nfs::audio::MessageBankLayout::RowEnd);
NFS_DIAGNOSTIC_CODE(0x00832f04, nfs::audio::MessageBankLayout::RowEnd);
NFS_BIND_CODE(0x00832fab, nfs::audio::MessageBankLayout::ReadWord);
NFS_DIAGNOSTIC_CODE(0x00832fab, nfs::audio::MessageBankLayout::ReadWord);
NFS_BIND_CODE(0x00832fd4, nfs::audio::MessageBankLayout::ReadMask);
NFS_DIAGNOSTIC_CODE(0x00832fd4, nfs::audio::MessageBankLayout::ReadMask);
NFS_BIND_CODE(0x0083300e, nfs::audio::MessageBankLayout::ApplyTaggedFlagsEntry);
NFS_DIAGNOSTIC_CODE(0x0083300e, nfs::audio::MessageBankLayout::ApplyTaggedFlagsEntry);

NFS_BIND_CODE(0x00831c0c, nfs::audio::MessageBankLayout::BitmapEnd);
NFS_DIAGNOSTIC_CODE(0x00831c0c, nfs::audio::MessageBankLayout::BitmapEnd);
NFS_BIND_CODE(0x00831c3b, nfs::audio::MessageBankLayout::ReadOptionalSection);
NFS_DIAGNOSTIC_CODE(0x00831c3b, nfs::audio::MessageBankLayout::ReadOptionalSection);
