#include "game/runtime/locale/character_encoding.h"
#include "core/hook.h"
namespace nfs::runtime {
__attribute__((naked, noipa)) int LocaleCharacterEncoding::ToLower(void*, int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret" :: "i"(&LocaleCharacterEncoding::LowerIncoming) : "memory");
}
__attribute__((naked, noipa)) int LocaleCharacterEncoding::ToUpper(void*, int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret" :: "i"(&LocaleCharacterEncoding::UpperIncoming) : "memory");
}
__attribute__((naked, noipa)) int LocaleCharacterEncoding::ClassifySingleByte(void*, int, int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret" :: "i"(&LocaleCharacterEncoding::ClassifySingleIncoming) : "memory");
}
__attribute__((naked, noipa)) int LocaleCharacterEncoding::ClassifyMultibyte(void*, int, int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret" :: "i"(&LocaleCharacterEncoding::ClassifyMultibyteIncoming) : "memory");
}
__attribute__((naked, noipa)) int LocaleCharacterEncoding::ClassifyCurrent(int, int) {
    asm volatile("lea 4(%%esp),%%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "add $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
                 "ret"
                 :: "i"(&LocaleCharacterEncoding::ClassifyCurrentIncoming) : "memory");
}
} // namespace nfs::runtime
NFS_BIND_CODE(0x007c5fc0, nfs::runtime::LocaleCharacterEncoding::ToLower);
NFS_DIAGNOSTIC_CODE(0x007c5fc0, nfs::runtime::LocaleCharacterEncoding::ToLower);
NFS_BIND_CODE(0x00860280, nfs::runtime::LocaleCharacterEncoding::ToUpper);
NFS_DIAGNOSTIC_CODE(0x00860280, nfs::runtime::LocaleCharacterEncoding::ToUpper);
NFS_BIND_CODE(0x007d4690, nfs::runtime::LocaleCharacterEncoding::ClassifySingleByte);
NFS_DIAGNOSTIC_CODE(0x007d4690, nfs::runtime::LocaleCharacterEncoding::ClassifySingleByte);
NFS_BIND_CODE(0x007d46d0, nfs::runtime::LocaleCharacterEncoding::ClassifyCurrent);
NFS_DIAGNOSTIC_CODE(0x007d46d0, nfs::runtime::LocaleCharacterEncoding::ClassifyCurrent);
NFS_BIND_CODE(0x007d4710, nfs::runtime::LocaleCharacterEncoding::ClassifyMultibyte);
NFS_DIAGNOSTIC_CODE(0x007d4710, nfs::runtime::LocaleCharacterEncoding::ClassifyMultibyte);
