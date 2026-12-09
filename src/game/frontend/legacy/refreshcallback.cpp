#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void NFS_THISCALL Refresh_7a3440(void* self);
}  // namespace nfs::frontend



// Callbacks the front end registers by address and that forward to a
// member of the widget they are handed.

namespace nfs::frontend {

// 0x007A3440 Refresh_7a3440 (frontend/lib02helpers.cpp): thiscall, no
// stack words, bare `ret`.
using Refresh7aa4a0Fn = void NFS_THISCALL(void* self);

// 0x007AA4A0, 9 bytes. The callback 0x007AD640 registers (`push
// 0x7aa4a0`): the widget comes as the one stack word and goes on in ecx to
// Refresh_7a3440 by a tail jump. cdecl, one word, bare `ret` (the
// callee's).
void Refresh_7aa4a0(void* widget) {
    ::nfs::Named<Refresh7aa4a0Fn>(&::nfs::frontend::Refresh_7a3440)(widget);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007aa4a0, nfs::frontend::Refresh_7aa4a0);
NFS_DIAGNOSTIC_CODE(0x007aa4a0, nfs::frontend::Refresh_7aa4a0);
