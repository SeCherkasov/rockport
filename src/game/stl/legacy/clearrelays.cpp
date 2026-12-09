#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
void NFS_THISCALL ClearDestroying_6b0b00(void* self);
}  // namespace nfs::stl



// Five-byte relays into the list-clearing bodies of stl/listclear.cpp,
// reached only from the unwind funclets of 0x0087D7xx/0x0087DAxx (`mov
// ecx,[ebp-N]; add ecx,0x120; jmp 0x006B1890`). Belongs next to
// stl/listclear.cpp.

namespace nfs::stl {
namespace {

// 0x006B0B00 -- ClearDestroying_6b0b00, thiscall, bare `ret`.
using Clear6b1890Fn = void NFS_THISCALL(void* self);

}  // namespace

// 0x006B1890, 5 bytes. `jmp 0x006B0B00`: the list in ecx passes through.
// thiscall, no stack words.
void NFS_THISCALL Relay_6b1890(void* self) {
    ::nfs::Named<Clear6b1890Fn>(&::nfs::stl::ClearDestroying_6b0b00)(self);
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x006b1890, nfs::stl::Relay_6b1890);
NFS_DIAGNOSTIC_CODE(0x006b1890, nfs::stl::Relay_6b1890);
