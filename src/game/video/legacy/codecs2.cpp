#include "core/hook.h"
#include "core/original.h"

// One more copy of a body of video/codecs.cpp; the bytes were compared
// over the whole range.

namespace nfs::video {

// Ours in video/codecs.cpp.
void* NFS_THISCALL UnlinkSelf_7fa9d0(void* self);

}  // namespace nfs::video

// 0x007FA234, 22 bytes: the link takes itself out of its list, both
// pointers become 0xB, and the answer is self - 8; no reference to it;
// the bytes of 0x007FA9D0.
NFS_BIND_CODE(0x007fa234, nfs::video::UnlinkSelf_7fa9d0);
NFS_DIAGNOSTIC_CODE(0x007fa234, nfs::video::UnlinkSelf_7fa9d0);
