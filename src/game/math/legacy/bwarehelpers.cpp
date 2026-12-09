#if defined(__i386__)
#include "core/hook.h"
#endif
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void* NFS_STDCALL MatrixTranspose_7e7d58(void* out, const void* matrix);
}  // namespace nfs::math



// Bodies of zBWare.obj that have no file of their own yet.

namespace nfs::sweep06 {
// 0x0045ED30, cdecl, two arguments, bare ret: a two-argument relay into
// 0x007E7D58 (destination, source) that returns the destination.
//
// 0x007E7D58 is not game code: it is the import thunk `jmp [0x008904E0]`,
// and that slot is d3dx9_26.dll!D3DXMatrixTranspose. Every import of that
// DLL is __stdcall, and the original proves it -- there is no `add esp,0x8`
// after the call, and `pop esi; ret` right behind it only balances if the
// callee took the eight bytes itself. Declared cdecl, our side would pop
// them a second time and hand the caller a frame short by eight.
void* Relay_45ed30(void* out, const void* in) {
    ::nfs::Named<void* NFS_STDCALL(void*, const void*)>(&::nfs::math::MatrixTranspose_7e7d58)(out, in);
    return out;
}

}  // namespace nfs::sweep06

#if defined(__i386__)
NFS_BIND_CODE(0x0045ed30, nfs::sweep06::Relay_45ed30);
NFS_DIAGNOSTIC_CODE(0x0045ed30, nfs::sweep06::Relay_45ed30);
#endif
