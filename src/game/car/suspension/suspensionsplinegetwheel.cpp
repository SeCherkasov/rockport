#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// SuspensionSpline_GetWheelTraction, zPhysicsBehaviors.obj.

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

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x006AE2B0. Nought when the entry the index names carries its byte at +0xC4,
// one when it does not. Both are read out of the image (0x00890968 and
// 0x0089096C), which is where the original reads them.
//
// Slot 1 of the table the constructor 0x006B30C0 stores at +0x4C (0x008ABDC0),
// so `self` is the SuspensionSpline plus 0x4C: +0x134 here is the wheel array
// at +0x180 of the object.
float NFS_THISCALL SuspensionSpline_GetWheelTraction(const void* self, unsigned index) {
    const void* const entry = At<const void*>(self, 0x134 + index * 4u);
    if (At<unsigned char>(entry, 0xc4) != 0u) {
        return NFS_OBJ(sharedFloatZero);
    }
    return NFS_OBJ(sharedUnitAndBaseInterface, .unity);
}

}  // namespace nfs::car

NFS_BIND_CODE(0x006ae2b0, nfs::car::SuspensionSpline_GetWheelTraction);
NFS_DIAGNOSTIC_CODE(0x006ae2b0, nfs::car::SuspensionSpline_GetWheelTraction);
