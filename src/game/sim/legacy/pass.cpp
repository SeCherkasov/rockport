#include "core/original_data/shared/simulation_dispatch_tables.h"
#include "game/sim/object.h"
#include "game/sim/dispatcher.h"
#include "game/sim/quick_game.h"
#include "game/sim/entity.h"
#include "game/sim/interface_index.h"
#include "game/sim/system.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/sim/original_data/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::stl {
}  // namespace nfs::stl


// Attach, Construct, Destroy, Pass, zSim.obj.

namespace nfs::sim {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

using PlainFn = void NFS_THISCALL(void* self);


}  // namespace


}  // namespace nfs::sim

namespace nfs::sim {
// ---------------------------------------------------------------------------
// 0x006F9020 (slots 33 and 81 of 0x008B0B10) and 0x006F9480 (slot 37 of
// 0x008B0C80), 40 bytes each. thiscall, `ret 0x4`. The vehicle at +0x18
// is asked through its slot +0x54; what it answers takes `value` through
// its slot +0x5C, and the answer is true. With either missing, false.
bool NFS_THISCALL Pass_6f9020(void* self, unsigned value) {
    void* const vehicle = At<void*>(self, 0x18);
    if (vehicle == nullptr) {
        return false;
    }
    using PartFn = void* NFS_THISCALL(void* self);
    void* const part = Slot<PartFn>(vehicle, 0x54)(vehicle);
    if (part == nullptr) {
        return false;
    }
    using TakeFn = void NFS_THISCALL(void* self, unsigned value);
    Slot<TakeFn>(part, 0x5c)(part, value);
    return true;
}

template <unsigned Offset>
bool NFS_THISCALL PassPlayerPositionFromInterface(void* face, unsigned value) {
    return Pass_6f9020(static_cast<char*>(face) - Offset, value);
}

}  // namespace nfs::sim

namespace nfs::sim {
// ---------------------------------------------------------------------------
// 0x006F9B10, 102 bytes. thiscall, `ret 0x10`: the three words go on to
// 0x006F9800 as the same sixteen-byte block -- its fourth word is left
// unwritten by the original and nothing reads it; zero here, as in
// newpooled3.cpp -- and eight vtables go in over its own. The answer is
// `self`.
void* NFS_THISCALL Construct_6f9b10(void* self, unsigned first,
                                    unsigned second, unsigned third,
                                    unsigned) {
    QuickGame::Initialize(self);
    unsigned char* const base = static_cast<unsigned char*>(self);
    At<unsigned>(base, 0x0) = NFS_AT(derivedQuickGameObjectDispatch);
    At<unsigned>(base, 0x8) = NFS_AT(derivedQuickGameTaskDispatch);
    At<unsigned>(base, 0x2c) = NFS_AT(derivedQuickGameActivityDispatch);
    At<unsigned>(base, 0x38) = NFS_AT(derivedQuickGameListenerDispatch);
    At<unsigned>(base, 0x48) = NFS_AT(derivedQuickGameTimeDispatch);
    At<unsigned>(base, 0x50) = NFS_AT(derivedQuickGameStateDispatch);
    At<unsigned>(base, 0x58) = NFS_AT(derivedQuickGameVehicleCacheDispatch);
    At<unsigned>(base, 0x60) = NFS_AT(derivedQuickGameControlsDispatch);
    return self;
}

}  // namespace nfs::sim

NFS_BIND_CODE(0x006f9020, nfs::sim::Pass_6f9020);
NFS_DIAGNOSTIC_CODE(0x006f9020, nfs::sim::Pass_6f9020);
NFS_BIND_CODE(0x006f9480, nfs::sim::Pass_6f9020);
NFS_DIAGNOSTIC_CODE(0x006f9480, nfs::sim::Pass_6f9020);
NFS_BIND_CODE(0x006f9b10, nfs::sim::Construct_6f9b10);
NFS_DIAGNOSTIC_CODE(0x006f9b10, nfs::sim::Construct_6f9b10);

NFS_BIND_CODE(0x006f9060, nfs::sim::PassPlayerPositionFromInterface<0x20u>);
NFS_DIAGNOSTIC_CODE(0x006f9060, nfs::sim::PassPlayerPositionFromInterface<0x20u>);
NFS_BIND_CODE(0x006f94c0, nfs::sim::PassPlayerPositionFromInterface<0x28u>);
NFS_DIAGNOSTIC_CODE(0x006f94c0, nfs::sim::PassPlayerPositionFromInterface<0x28u>);
