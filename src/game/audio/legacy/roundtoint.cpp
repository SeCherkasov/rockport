#include "core/hook.h"

namespace nfs::audio {

// 0x0081FB16, 13 bytes. `push ecx; fld dword [esp+8]; fistp dword [esp]`:
// the float argument rounded to an integer in the current rounding mode,
// which a C++ cast (truncation) would not do. cdecl, one word, bare
// `ret`. No direct caller in the image.
int RoundToInt_81fb16(float value) {
    int result;
    __asm__ volatile("fistpl %0" : "=m"(result) : "t"(value) : "st");
    return result;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0081fb16, nfs::audio::RoundToInt_81fb16);
NFS_DIAGNOSTIC_CODE(0x0081fb16, nfs::audio::RoundToInt_81fb16);
