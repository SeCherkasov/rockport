#include "core/hook.h"
#include "core/original.h"

// One more copy of a setter of video/releaseheld.cpp; the bytes were
// compared over the whole range.

namespace nfs::video {

// Ours in video/releaseheld.cpp.
void NFS_THISCALL SetWordAt8_7f8860(void* self, unsigned value);

}  // namespace nfs::video

// 0x007F7836, 13 bytes: stores the one stack word at +0x8, `ret 4`; no
// reference to it; the bytes of 0x007F8860.
NFS_BIND_CODE(0x007f7836, nfs::video::SetWordAt8_7f8860);
NFS_DIAGNOSTIC_CODE(0x007f7836, nfs::video::SetWordAt8_7f8860);
