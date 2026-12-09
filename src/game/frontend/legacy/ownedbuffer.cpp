#include "game/memory/runtime_memory.h"
#include "core/hook.h"
#include "core/original.h"



// zFe2.obj / zFEng.obj: a buffer the object owns, given back. 0x005AD810 is
// reached from 0x005B04B0 (frontend/fenghelpers.cpp), 0x005B71B0
// (frontend/rowtablerebuild.cpp), 0x005B8D40 (frontend/targetchunks.cpp)
// and 0x005BC310; 0x005B3230 from 0x0050D7F0 (frontend/fehelpers.cpp),
// 0x005B6660 (frontend/layoutgrid.cpp), 0x005BA980 (frontend/objects.cpp)
// and 0x005C0D00.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00652B10: a five-byte relay into 0x007C7250, which reads one stack
// word (`[ebp+0x8]`) and returns with a bare `ret`: cdecl, one word.

// 0x005AD810, 11 bytes. The block at +0xC goes to 0x00652B10, null or not.
// Thiscall, `ret`.
void NFS_THISCALL Release_5ad810(void* self) {
    ::nfs::memory::runtime::Release(At<void*>(self, 0xc));
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005ad810, nfs::frontend::Release_5ad810);
NFS_DIAGNOSTIC_CODE(0x005ad810, nfs::frontend::Release_5ad810);
