#include "game/runtime/locale/name_text.h"
#include "core/hook.h"

namespace nfs::runtime {
// Only these native fronts borrow writable incoming cells and native scratch.
#define LOCALE_NAME_TEXT_FRONT(Method, Args, Bytes, Worker) \
__attribute__((naked, noipa)) int LocaleNameText::Method Args { \
    asm volatile( \
        "pushl %%ebp\n\t" \
        ".cfi_adjust_cfa_offset 4\n\t" \
        ".cfi_offset 5,-8\n\t" \
        "movl %%esp,%%ebp\n\t" \
        ".cfi_def_cfa_register 5\n\t" \
        "subl $" #Bytes ",%%esp\n\t" \
        "leal 8(%%ebp),%%eax\n\t" \
        "pushl %%eax\n\t" \
        "leal -" #Bytes "(%%ebp),%%eax\n\t" \
        "pushl %%eax\n\t" \
        "call %P[body]\n\t" \
        "movl %%ebp,%%esp\n\t" \
        "popl %%ebp\n\t" \
        ".cfi_def_cfa 4,4\n\t" \
        ".cfi_restore 5\n\t" \
        "ret\n\t" \
        : : [body] "i"(&LocaleNameText::Worker) : "memory"); \
}
LOCALE_NAME_TEXT_FRONT(ComparePrefix, (const char*, const char*, unsigned), 20, CompareIncoming)
LOCALE_NAME_TEXT_FRONT(ParseIdentifier, (const char*), 8, ParseIncoming)
LOCALE_NAME_TEXT_FRONT(LeadingLetters, (const char*), 8, LeadingIncoming)
#undef LOCALE_NAME_TEXT_FRONT
} // namespace nfs::runtime
NFS_BIND_CODE(0x007e66e0, nfs::runtime::LocaleNameText::ComparePrefix);
NFS_DIAGNOSTIC_CODE(0x007e66e0, nfs::runtime::LocaleNameText::ComparePrefix);
NFS_BIND_CODE(0x007e3540, nfs::runtime::LocaleNameText::ParseIdentifier);
NFS_DIAGNOSTIC_CODE(0x007e3540, nfs::runtime::LocaleNameText::ParseIdentifier);
NFS_BIND_CODE(0x007e35c0, nfs::runtime::LocaleNameText::LeadingLetters);
NFS_DIAGNOSTIC_CODE(0x007e35c0, nfs::runtime::LocaleNameText::LeadingLetters);
NFS_BIND_CODE(0x007e32c0, nfs::runtime::LocaleNameText::IsCountryCandidate);
NFS_DIAGNOSTIC_CODE(0x007e32c0, nfs::runtime::LocaleNameText::IsCountryCandidate);
