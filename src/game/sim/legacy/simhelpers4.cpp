#include "core/original_data/shared/simulation_dispatch_tables.h"
#include "game/sim/interface_registry.h"
#include "game/sim/activity.h"
#include "game/sim/online_game_activity.h"
#include "game/sim/quick_game.h"
#include "game/sim/object.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/message/queues/actionqueue.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/sim/original_data/objects.h"

#include "game/memory/legacy/memory.h"

namespace nfs::sim {
}  // namespace nfs::sim

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::lua {
}  // namespace nfs::lua
namespace nfs::message {
void NFS_THISCALL Destroy_6466b0(void* self);
}  // namespace nfs::message
namespace nfs::race {
}  // namespace nfs::race
namespace nfs::sim {
}  // namespace nfs::sim
namespace nfs::stl {
}  // namespace nfs::stl



namespace nfs::sim {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

// 0x006EE930 answers in eax; the named seats drop it.
using Close6ee930Fn = void* NFS_THISCALL(void* self);

}  // namespace

// ---------------------------------------------------------------------------
// 0x006F8970, 60 bytes. thiscall, bare `ret`: the destructor of a class
// derived from the one above with nothing of its own. Its eight vtables go
// in, and 0x006F8790 finishes by a tail jump.
void NFS_THISCALL Destroy_6f8970(void* self) {
    unsigned char* const base = static_cast<unsigned char*>(self);
    At<unsigned>(base, 0x0) = NFS_AT(derivedQuickGameObjectDispatch);
    At<unsigned>(base, 0x8) = NFS_AT(derivedQuickGameTaskDispatch);
    At<unsigned>(base, 0x2c) = NFS_AT(derivedQuickGameActivityDispatch);
    At<unsigned>(base, 0x38) = NFS_AT(derivedQuickGameListenerDispatch);
    At<unsigned>(base, 0x48) = NFS_AT(derivedQuickGameTimeDispatch);
    At<unsigned>(base, 0x50) = NFS_AT(derivedQuickGameStateDispatch);
    At<unsigned>(base, 0x58) = NFS_AT(derivedQuickGameVehicleCacheDispatch);
    At<unsigned>(base, 0x60) = NFS_AT(derivedQuickGameControlsDispatch);
    static_cast<QuickGame*>(self)->Destroy();
}
namespace {


}  // namespace

// ---------------------------------------------------------------------------
// 0x006F8BD0, 168 bytes. thiscall, bare `ret`. Four vtables go in. The
// object at 0x0091E00C goes through 0x005F6050 (thiscall), and five
// shutdowns run with no arguments: 0x0061F7B0, 0x0060A1D0, 0x0061F9A0,
// 0x0061F4F0 and 0x005DBD50. The task at +0x48 is cancelled and
// Sim::Activity::~Activity (0x006F82F0) finishes.
void NFS_THISCALL Destroy_6f8bd0(void* self) {
    static_cast<OnlineGameActivity*>(self)->Destroy();
}

}  // namespace nfs::sim

NFS_BIND_CODE(0x006f8970, nfs::sim::Destroy_6f8970);
NFS_DIAGNOSTIC_CODE(0x006f8970, nfs::sim::Destroy_6f8970);
NFS_BIND_CODE(0x006f8bd0, nfs::sim::Destroy_6f8bd0);
NFS_DIAGNOSTIC_CODE(0x006f8bd0, nfs::sim::Destroy_6f8bd0);
