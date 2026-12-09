#include "core/hook.h"
#include "core/original.h"

// One more copy of the float-to-int leaf of audio/mixmap.cpp, next to the
// ones audio/mixmap2.cpp and audio/mixmap3.cpp register; the bytes were
// compared over the whole body.

namespace nfs::audio {

// Ours in audio/mixmap.cpp.
int RoundToInt_4e0fe0(float value);

}  // namespace nfs::audio

// 0x008195FD, 13 bytes: `push ecx; fld [esp+8]; fistp [esp]; mov eax,[esp];
// pop ecx; ret`, cdecl, one word; the bytes of 0x004E0FE0. Not referenced
// in the image.
NFS_BIND_CODE(0x008195fd, nfs::audio::RoundToInt_4e0fe0);
NFS_DIAGNOSTIC_CODE(0x008195fd, nfs::audio::RoundToInt_4e0fe0);
