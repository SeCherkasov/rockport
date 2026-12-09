#include "game/runtime/locale/characters.h"
#include "core/hook.h"

namespace nfs::runtime {
// These fronts share cdecl1/RET0. Keep the actual incoming character
// word alive while ThreadRecord::Current and locale refresh execute.
#define CHARACTER_FOLD(name, body) \
__attribute__((naked, noipa)) int LocaleCharacters::name(int) { \
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t" \
        "call %c[target]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret" \
        : : [target] "i"(&body) : "memory"); \
}
#define CHARACTER_CLASS(name, mask) \
__attribute__((naked, noipa)) int LocaleCharacters::name(int) { \
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %[bits]\n\t.cfi_adjust_cfa_offset 4\n\t" \
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %c[target]\n\t" \
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret" \
        : : [target] "i"(&ClassifyIncoming), [bits] "i"(mask) : "memory"); \
}
CHARACTER_FOLD(ToLower, LowerIncoming)
CHARACTER_FOLD(ToUpper, UpperIncoming)
CHARACTER_CLASS(IsDigit, 0x4)
CHARACTER_CLASS(IsWhitespace, 0x8)
CHARACTER_CLASS(IsPrintable, 0x157)
#undef CHARACTER_CLASS
#undef CHARACTER_FOLD
} // namespace nfs::runtime

NFS_BIND_CODE(0x7c5f80, nfs::runtime::LocaleCharacters::ToLower);
NFS_DIAGNOSTIC_CODE(0x7c5f80, nfs::runtime::LocaleCharacters::ToLower);
NFS_BIND_CODE(0x860240, nfs::runtime::LocaleCharacters::ToUpper);
NFS_DIAGNOSTIC_CODE(0x860240, nfs::runtime::LocaleCharacters::ToUpper);
NFS_BIND_CODE(0x7ca7e0, nfs::runtime::LocaleCharacters::IsDigit);
NFS_DIAGNOSTIC_CODE(0x7ca7e0, nfs::runtime::LocaleCharacters::IsDigit);
NFS_BIND_CODE(0x7ca8b0, nfs::runtime::LocaleCharacters::IsWhitespace);
NFS_DIAGNOSTIC_CODE(0x7ca8b0, nfs::runtime::LocaleCharacters::IsWhitespace);
NFS_BIND_CODE(0x7ca9e0, nfs::runtime::LocaleCharacters::IsPrintable);
NFS_DIAGNOSTIC_CODE(0x7ca9e0, nfs::runtime::LocaleCharacters::IsPrintable);
