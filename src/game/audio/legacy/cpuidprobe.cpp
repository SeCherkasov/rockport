#include "core/hook.h"
#include "core/original.h"

// Whether CPUID may be executed, asked by flipping bit 21 of EFLAGS and
// reading it back. Its one caller is PlatformFlags_82261b
// (audio/movevoicetoidle.cpp, read by audio/devicetables.cpp). Written as the
// instructions, the way msvc/cpuprobe.cpp does it: nothing in C++ says
// `pushfl`.

namespace nfs::audio {

// 0x008251A0, 29 bytes. Answers the EFLAGS bits that changed when bit 21
// was flipped: 0x00200000 when the flip stuck, 0 otherwise. The flags and
// ecx are restored as the original restores them (its `push ecx; pushf`
// at entry, `popf; pop ecx` at exit); edx is not touched. Cdecl, bare
// `ret`.
unsigned IdFlagChanges_8251a0() {
    unsigned changed;
    __asm__ volatile(
        "pushl %%ecx\n\t"
        "pushfl\n\t"
        "pushfl\n\t"
        "popl %%eax\n\t"
        "movl %%eax,%%ecx\n\t"
        "xorl $0x200000,%%eax\n\t"
        "pushl %%eax\n\t"
        "popfl\n\t"
        "pushfl\n\t"
        "popl %%eax\n\t"
        "xorl %%ecx,%%eax\n\t"
        "popfl\n\t"
        "popl %%ecx"
        : "=a"(changed)
        :
        : "cc", "memory");
    return changed;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x008251a0, nfs::audio::IdFlagChanges_8251a0);
NFS_DIAGNOSTIC_CODE(0x008251a0, nfs::audio::IdFlagChanges_8251a0);
