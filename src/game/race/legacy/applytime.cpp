#include "game/race/parameters/race_parameters.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib {
}  // namespace nfs::attrib

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::world {
void StoreScalar_7696b0(float value);
}  // namespace nfs::world



// ApplyTime, zGameplay.obj.

namespace nfs::race {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x005FCCC0: thiscall, bare `ret`, the answer in st(0).
using Read5fd210Fn = float NFS_THISCALL(const void* self);
// 0x007696B0, SetTimeOfDay: cdecl (value).
using SetTime5fd210Fn = void(float value);

// 0x005FD210, 42 bytes. When 0x005FCCC0 answers at least 0.0 (compared
// wide with the image's nought at 0x00890968; mask 0x1 with `jne` at
// 0x005FD223 sends below and unordered away), reads it again and sets the
// time of day to it, rounded by the `fstp DWORD` into the argument slot.
// Thiscall, bare `ret`.
void NFS_THISCALL ApplyTime_5fd210(void* self) {
    const long double first = static_cast<float>(reinterpret_cast<const ::nfs::race::RaceParameters*>(self)->Read<float>(0x9dff3c3du));
    if (!(first >= Global<const float>(NFS_AT(sharedFloatZero)))) {
        return;
    }
    const long double again = static_cast<float>(reinterpret_cast<const ::nfs::race::RaceParameters*>(self)->Read<float>(0x9dff3c3du));
    ::nfs::Named<SetTime5fd210Fn>(&::nfs::world::StoreScalar_7696b0)(static_cast<float>(again));
}

}  // namespace nfs::race

NFS_BIND_CODE(0x005fd210, nfs::race::ApplyTime_5fd210);
NFS_DIAGNOSTIC_CODE(0x005fd210, nfs::race::ApplyTime_5fd210);
