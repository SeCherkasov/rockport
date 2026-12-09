#include "game/world/streaming/car_loaded_resource_state.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// IsCarLoaded, zWorld.obj.

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x007488B0, 53 bytes. Finds the car of the ring at +0x58 whose +0x6D0
// equals the key; null when there is none or its +0x8 is null, otherwise
// the answer of CarLoader::IsLoaded 0x0073A760 (stdcall, `ret 0x4`, a tail
// jump with the node in the argument slot). thiscall, `ret 0x4`.

int NFS_THISCALL IsCarLoaded_7488b0(void* self, int key) {
    void* const end = &At<unsigned char>(self, 0x58);
    for (void* node = At<void*>(self, 0x58); node != end;
         node = *static_cast<void**>(node)) {
        if (At<int>(node, 0x6d0) == key) {
            if (At<void*>(node, 0x8) == nullptr) {
                return 0;
            }
            return CarLoadedResourceState::IsComplete(
                static_cast<const CarLoadedResourceLinks*>(node));
        }
    }
    return 0;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x007488b0, nfs::world::IsCarLoaded_7488b0);
NFS_DIAGNOSTIC_CODE(0x007488b0, nfs::world::IsCarLoaded_7488b0);
