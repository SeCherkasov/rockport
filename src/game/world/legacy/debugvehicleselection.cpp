#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/vehicle/debugvehicleselection.h"
#include "game/world/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::world {
}  // namespace nfs::world



// DebugVehicleSelection, zWorld.obj.

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x00759020, 68 bytes. DebugVehicleSelection::Service: on a pending
// request (byte 0x009B08FD) steps the index +0x18 to the next entry of
// the vector at +0x20..+0x24 (unsigned remainder by the signed element
// count, 0 for no storage), switches the player to that vehicle
// (0x00755340, thiscall, `ret 0x4`), clears the request and ends in
// bRefreshTweaker (0x00462520, cdecl, a tail jump). thiscall with no stack
// words, `ret`.
using Service759020SwitchFn = void NFS_THISCALL(void* self, void* vehicle);

void NFS_THISCALL Service_759020(void* self) {
    auto* const debugVehicleSelection = static_cast<::nfs::attrib::DebugVehicleSelection*>(self);
    if (Global<unsigned char>(NFS_AT(bss_009B08FD)) == 0) {
        return;
    }
    const int begin = At<int>(self, 0x20);
    const unsigned count =
        begin == 0 ? 0
                   : static_cast<unsigned>((debugVehicleSelection->field_24 - begin) >> 2);
    const unsigned index = (debugVehicleSelection->field_18 + 1) % count;
    void* const* const entries = At<void* const*>(self, 0x20);
    debugVehicleSelection->field_18 = index;
    ::nfs::CodeAt<Service759020SwitchFn>(0x00755340u)(self, entries[index]);
    Global<unsigned char>(NFS_AT(bss_009B08FD)) = 0;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00759020, nfs::world::Service_759020);
NFS_DIAGNOSTIC_CODE(0x00759020, nfs::world::Service_759020);
