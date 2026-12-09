#include "game/attrib/vehicle/debugvehicleselection.h"

#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::race {
}  // namespace nfs::race



// Construct, zWorld.obj.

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

using List75f010Fn = void NFS_THISCALL(void* self, int count);
using Cache75f010Fn = void NFS_THISCALL(void* self, void* list);
using Reserve75f010Fn = void NFS_THISCALL(void* self, unsigned count);

}  // namespace

// 0x0075F010, 143 bytes. Constructor of the debug vehicle selection: the
// interface list at +0x08 (0x005D8660 with 1), the vehicle-cache base
// (0x0042E340) given that list (null when this is null); vtable 0x008B50D8;
// +0x18 and the vector words +0x20..+0x28 cleared; both names +0x2C and
// +0x30 the empty string 0x00890978; the vector at +0x1C reserved for 0x20
// (0x0075DA90); the list filled (0x0075EDE0); byte 0x009B08FC set. The EH
// frame only unwinds. Thiscall, `ret`, answers this.
void* NFS_THISCALL Construct_75f010(void* self) {
    unsigned char* const at = static_cast<unsigned char*>(self);
    ::nfs::CodeAt<List75f010Fn>(0x005d8660u)(at + 0x8, 1);
    void* const list = self != nullptr ? at + 0x8 : nullptr;
    ::nfs::CodeAt<Cache75f010Fn>(0x0042e340u)(self, list);
    At<unsigned>(at, 0x0) = NFS_AT(rdata_008B50C0, 0x18);
    At<unsigned>(at, 0x18) = 0;
    At<void*>(at, 0x20) = nullptr;
    At<void*>(at, 0x24) = nullptr;
    At<void*>(at, 0x28) = nullptr;
    const char* const empty = reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel));
    At<const char*>(at, 0x2c) = empty;
    At<const char*>(at, 0x30) = empty;
    ::nfs::CodeAt<Reserve75f010Fn>(0x0075da90u)(at + 0x1c, 0x20u);
    ::nfs::attrib::DebugVehicleSelection::InitializeSelectionList(
        static_cast<::nfs::attrib::DebugVehicleSelection*>(self));
    NFS_OBJ(bss_009B08FC) = 1;
    return self;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0075f010, nfs::world::Construct_75f010);
NFS_DIAGNOSTIC_CODE(0x0075f010, nfs::world::Construct_75f010);
