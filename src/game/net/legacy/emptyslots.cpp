#include "core/hook.h"
#include "core/original.h"

// Bodies of the memory-card and online layer shorter than a jump
// (NFS_BIND_ENTRY, core/hook.h): the ASI module leaves them to the original,
// the self-boot executable calls these. They only return, so they are
// void and eax comes back as it came in, as it does there.

namespace nfs::net {

// The relays of net/memcardrelays.cpp, net/memcardrelays2.cpp and
// frontend/memcardiface.cpp end here: the interface's words are dropped.
// Thiscall, `ret 8` and `ret 4`.
void NFS_THISCALL Nothing_7f4cac(void*, unsigned, unsigned) {}
void NFS_THISCALL Nothing_7f4caf(void*, unsigned) {}
void NFS_THISCALL Nothing_7f4cb2(void*, unsigned) {}

// The empty hook net/post.cpp calls when the byte +0x6A is set.
// Thiscall, `ret`.
void NFS_THISCALL Nothing_7f4cb5(void*) {}

}  // namespace nfs::net

NFS_BIND_ENTRY(0x007f4cac, nfs::net::Nothing_7f4cac);
NFS_BIND_ENTRY(0x007f4caf, nfs::net::Nothing_7f4caf);
NFS_BIND_ENTRY(0x007f4cb2, nfs::net::Nothing_7f4cb2);
NFS_BIND_ENTRY(0x007f4cb5, nfs::net::Nothing_7f4cb5);
