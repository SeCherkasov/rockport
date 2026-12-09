#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/sim/interface_index_storage.h"
#include "game/sim/interface_index.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/sim/legacy/class_008b0994.h"
#include "core/original_data/shared/objects.h"
#include "game/sim/original_data/objects.h"
#include "core/original_data/location.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::camera {
bool CanProceed_6ef150();
}  // namespace nfs::camera



// AllReady, Dispatch, FindEntry, Fire and others, zSim.obj.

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

}  // namespace

// 0x006F2650, 82 bytes. Slot 19 of five tables. thiscall, `ret 0x4`: the
// entry of the list at +0x40 whose slot +0x08, asked with the address of
// `key`, answers a record starting with `key`; none for the key at
// 0x0091DDBC.
void* NFS_THISCALL FindEntry_6f2650(void* self, unsigned key) {
    if (key == NFS_OBJ(sharedNullGameKey)) {
        return nullptr;
    }
    unsigned asked = key;
    using KeyFn = const unsigned* NFS_THISCALL(void* self, unsigned* key);
    for (void** entry = At<void**>(self, 0x40);
         entry != At<void**>(self, 0x44); ++entry) {
        void* const object = *entry;
        if (*Slot<KeyFn>(object, 0x8)(object, &asked) == key) {
            return object;
        }
    }
    return nullptr;
}
// ---------------------------------------------------------------------------
// Register an interface in one of the 0x30-byte index slots. The value is
// captured before the storage policy can invoke callbacks.
template <auto Base>
unsigned NFS_THISCALL Register(void* self, unsigned index) {
    const unsigned address = reinterpret_cast<unsigned>(self);
    const unsigned object = address != 0u ? address - 8u : 0u;
    const unsigned slot = Base.Address() + index * 0x30u;
    return reinterpret_cast<InterfaceIndex*>(slot)->Append(object);
}
}  // namespace nfs::sim

NFS_BIND_CODE(0x006f2650, nfs::sim::FindEntry_6f2650);
NFS_DIAGNOSTIC_CODE(0x006f2650, nfs::sim::FindEntry_6f2650);
NFS_BIND_CODE(0x006f6790, nfs::sim::Register<::nfs::sim::RegisteredInterfaceIndices{}>);
NFS_DIAGNOSTIC_CODE(0x006f6790, nfs::sim::Register<::nfs::sim::RegisteredInterfaceIndices{}>);
NFS_BIND_CODE(0x006f67f0, nfs::sim::Register<::nfs::sim::EntityInterfaceIndices{}>);
NFS_DIAGNOSTIC_CODE(0x006f67f0, nfs::sim::Register<::nfs::sim::EntityInterfaceIndices{}>);
