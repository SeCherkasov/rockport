#include <cstring>
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/net/sessions/online_manager_storage.h"
#include "game/math/vectors/vector_constants.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::world {
}  // namespace nfs::world



// Advance, Factor, Position, ReleaseHandle and others, zSim.obj.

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

}  // namespace

// ---------------------------------------------------------------------------
// 0x006F9000 (slots 32 and 80 of 0x008B0B10; the reference map calls it
// LocalPlayer::GetPosition), 0x006F9460 (slot 36 of 0x008B0C80) and
// 0x006E9D30 (slot 58 of 0x008B0798), 20 bytes each. thiscall, bare `ret`: the vehicle at +0x18 answers through
// its slot +0x60 by a tail jump; with none, the zero vector at 0x008A2FB4.
const void* NFS_THISCALL Position_6f9000(void* self) {
    void* const vehicle = At<void*>(self, 0x18);
    if (vehicle == nullptr) {
        return ::nfs::math::vectorConstants.zeroVector;
    }
    using PositionFn = const void* NFS_THISCALL(void* self);
    return Slot<PositionFn>(vehicle, 0x60)(vehicle);
}
template <unsigned Offset>
const void* NFS_THISCALL ReadPlayerPositionFromInterface(void* face) {
    return Position_6f9000(static_cast<char*>(face) - Offset);
}

namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x006EA150, 90 bytes, slot 115 of the vtable at 0x008B08B8. thiscall,
// `ret 0x8`, neither the object nor the arguments read. One (0x0089096C)
// unless the object at 0x009B0FA4 answers yes (0x00734FE0); then the value
// at +0xCC of the object at 0x00919690 (one without it), and only below one
// does it count, raised to the floor at 0x00890DC4. The first test is mask
// 0x5 with `jp`, so equal and unordered go to one; the second is mask 0x41
// with `je`, so only greater keeps the value.
float NFS_THISCALL Factor_6ea150(void*, unsigned, unsigned) {
    using AskFn = bool NFS_THISCALL(void*);
    void* const probe = NFS_OBJ(onlineManagerStorage, .field_04);
    if (probe == nullptr || !::nfs::CodeAt<AskFn>(0x00734fe0u)(probe)) {
        return NFS_OBJ(sharedUnitAndBaseInterface, .unity);
    }
    void* const source = NFS_OBJ(bss_00919650, .field_40);
    const float value = source != nullptr ? At<float>(source, 0xcc)
                                          : NFS_OBJ(sharedUnitAndBaseInterface, .unity);
    if (!(value < NFS_OBJ(sharedUnitAndBaseInterface, .unity))) {
        return NFS_OBJ(sharedUnitAndBaseInterface, .unity);
    }
    if (value > NFS_OBJ(earlySharedFloat0p01)) {
        return value;
    }
    return NFS_OBJ(earlySharedFloat0p01);
}

template <unsigned FaceOffset>
unsigned NFS_THISCALL ReadPositionWord18FromInterface(const void* face) {
    return *reinterpret_cast<const unsigned*>(
        static_cast<const char*>(face) - FaceOffset + 0x18);
}

}  // namespace nfs::sim

NFS_BIND_CODE(0x006f9000, nfs::sim::Position_6f9000);
NFS_DIAGNOSTIC_CODE(0x006f9000, nfs::sim::Position_6f9000);
NFS_BIND_CODE(0x006f9460, nfs::sim::Position_6f9000);
NFS_DIAGNOSTIC_CODE(0x006f9460, nfs::sim::Position_6f9000);
NFS_BIND_CODE(0x006e9d30, nfs::sim::Position_6f9000);
NFS_DIAGNOSTIC_CODE(0x006e9d30, nfs::sim::Position_6f9000);
NFS_BIND_CODE(0x006ea150, nfs::sim::Factor_6ea150);
NFS_DIAGNOSTIC_CODE(0x006ea150, nfs::sim::Factor_6ea150);

NFS_BIND_CODE(0x006f9050, nfs::sim::ReadPlayerPositionFromInterface<0x20u>);
NFS_DIAGNOSTIC_CODE(0x006f9050, nfs::sim::ReadPlayerPositionFromInterface<0x20u>);
NFS_BIND_CODE(0x006f94b0, nfs::sim::ReadPlayerPositionFromInterface<0x28u>);
NFS_DIAGNOSTIC_CODE(0x006f94b0, nfs::sim::ReadPlayerPositionFromInterface<0x28u>);

NFS_BIND_CODE(0x006f8fb0, nfs::sim::ReadPositionWord18FromInterface<0x20u>);
NFS_DIAGNOSTIC_CODE(0x006f8fb0, nfs::sim::ReadPositionWord18FromInterface<0x20u>);
NFS_BIND_CODE(0x006f9450, nfs::sim::ReadPositionWord18FromInterface<0x28u>);
NFS_DIAGNOSTIC_CODE(0x006f9450, nfs::sim::ReadPositionWord18FromInterface<0x28u>);
