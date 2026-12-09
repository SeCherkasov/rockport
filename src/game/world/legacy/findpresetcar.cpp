#include "game/frontend/original_data/frontend_preset_car_ring.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::str {
unsigned HashUpperUnsigned(const char* text);
}  // namespace nfs::str



// FindPresetCar, zWorld.obj.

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

// 0x00748130, 56 bytes. FindFEPresetCar: the first preset in the ring
// headed at 0x009B2BF4 whose name at +0x28 hashes (FEHashUpper
// 0x005AF1C0, cdecl, one word) to the key, or null. Cdecl, bare `ret`.
using FindPreset748130HashFn = unsigned(const char* text);

void* FindPresetCar_748130(unsigned key) {
    void* const end = reinterpret_cast<void*>(NFS_AT(frontendPresetCarRing));
    for (void* car = NFS_OBJ(frontendPresetCarRing, .next); car != end;
         car = *static_cast<void**>(car)) {
        if (key == ::nfs::Named<FindPreset748130HashFn>(&::nfs::str::HashUpperUnsigned)(
                       &At<const char>(car, 0x28))) {
            return car;
        }
    }
    return nullptr;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00748130, nfs::world::FindPresetCar_748130);
NFS_DIAGNOSTIC_CODE(0x00748130, nfs::world::FindPresetCar_748130);
