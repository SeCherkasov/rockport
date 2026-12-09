#pragma once

namespace nfs::runtime {
extern unsigned securityCookieWord __asm__("runtime_security_cookie_word");
static_assert(sizeof(unsigned) == 4);
}  // namespace nfs::runtime

// Naked entries need a direct memory operand without preparing an address.
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
#define NFS_SECURITY_COOKIE_MEMORY (*reinterpret_cast<unsigned*>(0x00906980u))
#define NFS_ASM_SECURITY_COOKIE_WORD "0x00906980"
#else
#define NFS_SECURITY_COOKIE_MEMORY (::nfs::runtime::securityCookieWord)
#define NFS_ASM_SECURITY_COOKIE_WORD "runtime_security_cookie_word+0x0"
#endif

namespace nfs::runtime {
[[gnu::always_inline]] inline unsigned& SecurityCookieWord() {
    return NFS_SECURITY_COOKIE_MEMORY;
}

[[gnu::always_inline]] inline unsigned ReadSecurityCookie() {
    return static_cast<const volatile unsigned&>(SecurityCookieWord());
}
}  // namespace nfs::runtime
