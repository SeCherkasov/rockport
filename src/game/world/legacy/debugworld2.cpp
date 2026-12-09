#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::world {
void HandleJumpToHotPosition_755590();
void HandleSaveHotPosition_755450();
}  // namespace nfs::world



// A DebugWorld member running two of its hot-position handlers
// (world/handlesavehotposition.cpp, world/debugworld.cpp). Next to
// world/debugworld.cpp.

namespace nfs::world {

// 0x00759070, 16 bytes. HandleSaveHotPosition (0x00755450), then a tail
// jump to HandleJumpToHotPosition (0x00755590); both cdecl with no
// arguments, neither reads the ecx the original keeps for them. thiscall,
// no stack words, `ret`.
using Handle759070Fn = void();

void NFS_THISCALL HandleHotPositions_759070(void* self) {
    (void)self;
    ::nfs::Named<Handle759070Fn>(&::nfs::world::HandleSaveHotPosition_755450)();
    ::nfs::Named<Handle759070Fn>(&::nfs::world::HandleJumpToHotPosition_755590)();
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00759070, nfs::world::HandleHotPositions_759070);
NFS_DIAGNOSTIC_CODE(0x00759070, nfs::world::HandleHotPositions_759070);
