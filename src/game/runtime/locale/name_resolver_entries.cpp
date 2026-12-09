#include "game/runtime/locale/name_resolver.h"
#include "game/runtime/security_cookie_storage.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::runtime {
// These fronts borrow true incoming cells. Cookie-bearing callbacks also keep
// their native 84-byte buffer frame; all resolution stages run in C++.
__attribute__((naked, noipa)) int LocaleNameResolver::Resolve(LocaleNameRecord*, unsigned short*, LocaleNameRecord*) {
    asm volatile(
        "pushl %%ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t"
        ".cfi_def_cfa_register 5\n\t"
        "leal 8(%%ebp),%%eax\n\t"
        "pushl %%eax\n\t"
        "call %P[body]\n\t"
        "addl $4,%%esp\n\t"
        "movl %%ebp,%%esp\n\t"
        "popl %%ebp\n\t"
        ".cfi_def_cfa 4,4\n\t"
        ".cfi_restore 5\n\t"
        "ret"
        : : [body] "i"(&LocaleNameResolver::ResolveIncoming) : "memory");
}
__attribute__((naked, noipa)) int LocaleNameResolver::RewriteAlias(const LocaleNameAlias*, int, const char* volatile*) {
    asm volatile(
        "pushl %%ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t"
        ".cfi_def_cfa_register 5\n\t"
        "leal 8(%%ebp),%%eax\n\t"
        "pushl %%eax\n\t"
        "call %P[body]\n\t"
        "addl $4,%%esp\n\t"
        "movl %%ebp,%%esp\n\t"
        "popl %%ebp\n\t"
        ".cfi_def_cfa 4,4\n\t"
        ".cfi_restore 5\n\t"
        "ret"
        : : [body] "i"(&LocaleNameResolver::RewriteAliasIncoming) : "memory");
}
__attribute__((naked, noipa)) int NFS_STDCALL LocaleNameResolver::AcceptLanguageAndCountry(char*) {
    asm volatile(
        "pushl %%ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t"
        ".cfi_def_cfa_register 5\n\t"
        "subl $0x84,%%esp\n\t"
        "movl " NFS_ASM_SECURITY_COOKIE_WORD ",%%eax\n\t"
        "movl %%eax,-4(%%ebp)\n\t"
        "leal -0x84(%%ebp),%%eax\n\t"
        "pushl %%eax\n\t"
        "pushl 8(%%ebp)\n\t"
        "call %P[body]\n\t"
        "addl $8,%%esp\n\t"
        "movl -4(%%ebp),%%ecx\n\t"
        "call %P[guard]\n\t"
        "movl %%ebp,%%esp\n\t"
        "popl %%ebp\n\t"
        ".cfi_def_cfa 4,4\n\t"
        ".cfi_restore 5\n\t"
        "ret $4"
        : : [body] "i"(&LocaleNameResolver::AcceptLanguageAndCountryWorker),
            [guard] "i"(&::nfs::runtime::StackCookie::CheckNative) : "memory");
}
__attribute__((naked, noipa)) int NFS_STDCALL LocaleNameResolver::AcceptLanguage(char*) {
    asm volatile(
        "pushl %%ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t"
        ".cfi_def_cfa_register 5\n\t"
        "subl $0x84,%%esp\n\t"
        "movl " NFS_ASM_SECURITY_COOKIE_WORD ",%%eax\n\t"
        "movl %%eax,-4(%%ebp)\n\t"
        "leal -0x84(%%ebp),%%eax\n\t"
        "pushl %%eax\n\t"
        "pushl 8(%%ebp)\n\t"
        "call %P[body]\n\t"
        "addl $8,%%esp\n\t"
        "movl -4(%%ebp),%%ecx\n\t"
        "call %P[guard]\n\t"
        "movl %%ebp,%%esp\n\t"
        "popl %%ebp\n\t"
        ".cfi_def_cfa 4,4\n\t"
        ".cfi_restore 5\n\t"
        "ret $4"
        : : [body] "i"(&LocaleNameResolver::AcceptLanguageWorker),
            [guard] "i"(&::nfs::runtime::StackCookie::CheckNative) : "memory");
}
__attribute__((naked, noipa)) int NFS_STDCALL LocaleNameResolver::AcceptCountry(char*) {
    asm volatile(
        "pushl %%ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t"
        ".cfi_def_cfa_register 5\n\t"
        "subl $0x84,%%esp\n\t"
        "movl " NFS_ASM_SECURITY_COOKIE_WORD ",%%eax\n\t"
        "movl %%eax,-4(%%ebp)\n\t"
        "leal -0x84(%%ebp),%%eax\n\t"
        "pushl %%eax\n\t"
        "pushl 8(%%ebp)\n\t"
        "call %P[body]\n\t"
        "addl $8,%%esp\n\t"
        "movl -4(%%ebp),%%ecx\n\t"
        "call %P[guard]\n\t"
        "movl %%ebp,%%esp\n\t"
        "popl %%ebp\n\t"
        ".cfi_def_cfa 4,4\n\t"
        ".cfi_restore 5\n\t"
        "ret $4"
        : : [body] "i"(&LocaleNameResolver::AcceptCountryWorker),
            [guard] "i"(&::nfs::runtime::StackCookie::CheckNative) : "memory");
}
__attribute__((naked, noipa)) int LocaleNameResolver::ResolveCodePage(char*) {
    asm volatile(
        "pushl %%ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t"
        ".cfi_def_cfa_register 5\n\t"
        "subl $0xc,%%esp\n\t"
        "movl " NFS_ASM_SECURITY_COOKIE_WORD ",%%eax\n\t"
        "movl %%eax,-4(%%ebp)\n\t"
        "leal -0xc(%%ebp),%%eax\n\t"
        "pushl %%eax\n\t"
        "leal 8(%%ebp),%%eax\n\t"
        "pushl %%eax\n\t"
        "call %P[body]\n\t"
        "addl $8,%%esp\n\t"
        "movl -4(%%ebp),%%ecx\n\t"
        "call %P[guard]\n\t"
        "movl %%ebp,%%esp\n\t"
        "popl %%ebp\n\t"
        ".cfi_def_cfa 4,4\n\t"
        ".cfi_restore 5\n\t"
        "ret"
        : : [body] "i"(&LocaleNameResolver::ResolveCodePageIncoming),
            [guard] "i"(&::nfs::runtime::StackCookie::CheckNative) : "memory");
}
__attribute__((naked, noipa)) int LocaleNameResolver::IsUsable(unsigned long, int) {
    asm volatile(
        "pushl %%ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t"
        ".cfi_def_cfa_register 5\n\t"
        "subl $0x84,%%esp\n\t"
        "movl " NFS_ASM_SECURITY_COOKIE_WORD ",%%eax\n\t"
        "movl %%eax,-4(%%ebp)\n\t"
        "leal -0x84(%%ebp),%%eax\n\t"
        "pushl %%eax\n\t"
        "leal 8(%%ebp),%%eax\n\t"
        "pushl %%eax\n\t"
        "call %P[body]\n\t"
        "addl $8,%%esp\n\t"
        "movl -4(%%ebp),%%ecx\n\t"
        "call %P[guard]\n\t"
        "movl %%ebp,%%esp\n\t"
        "popl %%ebp\n\t"
        ".cfi_def_cfa 4,4\n\t"
        ".cfi_restore 5\n\t"
        "ret"
        : : [body] "i"(&LocaleNameResolver::IsUsableIncoming),
            [guard] "i"(&::nfs::runtime::StackCookie::CheckNative) : "memory");
}
__attribute__((naked, noipa)) int NFS_STDCALL LocaleNameResolver::TableInfo(unsigned long, unsigned long, char*, int) {
    asm volatile(
        "pushl %%ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t"
        ".cfi_def_cfa_register 5\n\t"
        "leal 8(%%ebp),%%eax\n\t"
        "pushl %%eax\n\t"
        "call %P[body]\n\t"
        "addl $4,%%esp\n\t"
        "movl %%ebp,%%esp\n\t"
        "popl %%ebp\n\t"
        ".cfi_def_cfa 4,4\n\t"
        ".cfi_restore 5\n\t"
        "ret $16"
        : : [body] "i"(&LocaleNameResolver::TableInfoIncoming) : "memory");
}
} // namespace nfs::runtime
NFS_BIND_CODE(0x007e2800, nfs::runtime::LocaleNameResolver::Resolve);
NFS_DIAGNOSTIC_CODE(0x007e2800, nfs::runtime::LocaleNameResolver::Resolve);
NFS_BIND_CODE(0x007e2a30, nfs::runtime::LocaleNameResolver::RewriteAlias);
NFS_DIAGNOSTIC_CODE(0x007e2a30, nfs::runtime::LocaleNameResolver::RewriteAlias);
NFS_BIND_CODE(0x007e2ac0, nfs::runtime::LocaleNameResolver::EnumerateLanguageAndCountry);
NFS_DIAGNOSTIC_CODE(0x007e2ac0, nfs::runtime::LocaleNameResolver::EnumerateLanguageAndCountry);
NFS_BIND_CODE(0x007e2b80, nfs::runtime::LocaleNameResolver::AcceptLanguageAndCountry);
NFS_DIAGNOSTIC_CODE(0x007e2b80, nfs::runtime::LocaleNameResolver::AcceptLanguageAndCountry);
NFS_BIND_CODE(0x007e2f00, nfs::runtime::LocaleNameResolver::EnumerateLanguage);
NFS_DIAGNOSTIC_CODE(0x007e2f00, nfs::runtime::LocaleNameResolver::EnumerateLanguage);
NFS_BIND_CODE(0x007e2f70, nfs::runtime::LocaleNameResolver::AcceptLanguage);
NFS_DIAGNOSTIC_CODE(0x007e2f70, nfs::runtime::LocaleNameResolver::AcceptLanguage);
NFS_BIND_CODE(0x007e30c0, nfs::runtime::LocaleNameResolver::EnumerateCountry);
NFS_DIAGNOSTIC_CODE(0x007e30c0, nfs::runtime::LocaleNameResolver::EnumerateCountry);
NFS_BIND_CODE(0x007e3110, nfs::runtime::LocaleNameResolver::AcceptCountry);
NFS_DIAGNOSTIC_CODE(0x007e3110, nfs::runtime::LocaleNameResolver::AcceptCountry);
NFS_BIND_CODE(0x007e3210, nfs::runtime::LocaleNameResolver::ResolveCodePage);
NFS_DIAGNOSTIC_CODE(0x007e3210, nfs::runtime::LocaleNameResolver::ResolveCodePage);
NFS_BIND_CODE(0x007e3310, nfs::runtime::LocaleNameResolver::IsUsable);
NFS_DIAGNOSTIC_CODE(0x007e3310, nfs::runtime::LocaleNameResolver::IsUsable);
NFS_BIND_CODE(0x007e33b0, nfs::runtime::LocaleNameResolver::TableInfo);
NFS_DIAGNOSTIC_CODE(0x007e33b0, nfs::runtime::LocaleNameResolver::TableInfo);
