#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/car/vehicles/pvehicle.h"

// PVehicle_GetPerformance, zPhysics.obj.

namespace nfs::car {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) + offset);
}

}  // namespace

// 0x00688270. Three words out of +0xEC and the byte at +0xF8 for an answer.
unsigned char NFS_THISCALL PVehicle_GetPerformance(const void* self, void* out) {
    // self is the subobject at +0xAC; the object starts 0xAC below.
    auto* const vehicle = reinterpret_cast<const PVehicle*>(
        static_cast<const unsigned char*>(self) - 0xac);
    const char* const source = static_cast<const char*>(self) + 0xec;
    At<unsigned>(out, 0x0) = At<unsigned>(source, 0x0);
    At<unsigned>(out, 0x4) = At<unsigned>(source, 0x4);
    At<unsigned>(out, 0x8) = At<unsigned>(source, 0x8);
    return vehicle->field_1a4;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00688270, nfs::car::PVehicle_GetPerformance);
NFS_DIAGNOSTIC_CODE(0x00688270, nfs::car::PVehicle_GetPerformance);
