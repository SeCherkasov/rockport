#include "core/hook.h"
#include "core/original.h"

// More copies of the float-to-int leaf of audio/mixmap.cpp; the bytes
// were compared over the whole range.

namespace nfs::audio {

// Ours in audio/mixmap.cpp.
int RoundToInt_4e0fe0(float value);

}  // namespace nfs::audio

// 0x008195D5, 0x00821886, 0x00826152 and 0x0086305D, 13 bytes each:
// `fld [esp+8]; fistp` through a slot, cdecl, one word; none of them is
// referenced in the image; the bytes of 0x004E0FE0.
NFS_BIND_CODE(0x008195d5, nfs::audio::RoundToInt_4e0fe0);
NFS_DIAGNOSTIC_CODE(0x008195d5, nfs::audio::RoundToInt_4e0fe0);
NFS_BIND_CODE(0x00821886, nfs::audio::RoundToInt_4e0fe0);
NFS_DIAGNOSTIC_CODE(0x00821886, nfs::audio::RoundToInt_4e0fe0);
NFS_BIND_CODE(0x00826152, nfs::audio::RoundToInt_4e0fe0);
NFS_DIAGNOSTIC_CODE(0x00826152, nfs::audio::RoundToInt_4e0fe0);
NFS_BIND_CODE(0x0086305d, nfs::audio::RoundToInt_4e0fe0);
NFS_DIAGNOSTIC_CODE(0x0086305d, nfs::audio::RoundToInt_4e0fe0);
