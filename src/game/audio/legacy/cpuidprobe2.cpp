#include "core/hook.h"
#include "core/original.h"

// The CPUID wrapper of the sound library's platform probe. Its one caller
// is PlatformFlags_82261b (audio/movevoicetoidle.cpp, read by
// audio/devicetables.cpp), the same caller as IdFlagChanges_8251a0 in
// audio/cpuidprobe.cpp, which this file belongs next to. Only `cpuid` is
// asm.

namespace nfs::audio {

// 0x008251BD, 36 bytes. CPUID for `leaf`; the record gets eax, ebx, ecx,
// edx in that order (+0x0 .. +0xC). The original saves every register it
// touches, eax, ecx and edx included; its caller reads none of the three
// after any of its calls (0x00822668, 0x00822679, 0x00822696 go straight
// to the record and `pop ecx`), so the cdecl contract is enough. Cdecl,
// `ebp` frame, bare `ret`.
void CpuidRecord_8251bd(unsigned* record, unsigned leaf) {
    unsigned a;
    unsigned b;
    unsigned c;
    unsigned d;
    __asm__ volatile("cpuid" : "=a"(a), "=b"(b), "=c"(c), "=d"(d) : "a"(leaf));
    record[0] = a;
    record[1] = b;
    record[2] = c;
    record[3] = d;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x008251bd, nfs::audio::CpuidRecord_8251bd);
NFS_DIAGNOSTIC_CODE(0x008251bd, nfs::audio::CpuidRecord_8251bd);
