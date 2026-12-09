#include "core/hook.h"
#include "core/original.h"

// Two more copies of the float-to-int leaf of audio/mixmap.cpp, each packed
// right after one of the copies audio/mixmap2.cpp registers; the bytes were
// compared over the whole range.

namespace nfs::audio {

// Ours in audio/mixmap.cpp.
int RoundToInt_4e0fe0(float value);

}  // namespace nfs::audio

// 0x008195C8 and 0x00821893, 13 bytes each: `push ecx; fld [esp+8];
// fistp [esp]; mov eax,[esp]; pop ecx; ret`, cdecl, one word, ret; the
// bytes of 0x004E0FE0. Neither is referenced in the image.
NFS_BIND_CODE(0x008195c8, nfs::audio::RoundToInt_4e0fe0);
NFS_DIAGNOSTIC_CODE(0x008195c8, nfs::audio::RoundToInt_4e0fe0);
NFS_BIND_CODE(0x00821893, nfs::audio::RoundToInt_4e0fe0);
NFS_DIAGNOSTIC_CODE(0x00821893, nfs::audio::RoundToInt_4e0fe0);
