#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// SpeedXZ, zPhysicsBehaviors.obj.

namespace nfs::car {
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

// 0x006B63D0, 40 bytes. Horizontal length of the vector slot +0x24
// returns: x*x + z*z is rounded to float (fstp at 0x006B63E5) and handed
// to 0x005C5E80 (cdecl `fld; fsqrt; ret`), whose st(0) is the answer.
// thiscall, bare `ret`, wide return.
using SpeedXZ6b63d0VectorFn = const float* NFS_THISCALL(void* self);
using SpeedXZ6b63d0SqrtFn = long double(float value);

long double NFS_THISCALL SpeedXZ_6b63d0(void* self) {
    const float* const v = Slot<SpeedXZ6b63d0VectorFn>(self, 0x24)(self);
    const long double z = v[2];
    const long double x = v[0];
    volatile float slot = static_cast<float>(x * x + z * z);
    return ::nfs::Named<::nfs::math::SquareRootRawFn>(&::nfs::math::SquareRootRaw)(slot);
}

}  // namespace nfs::car

NFS_BIND_CODE(0x006b63d0, nfs::car::SpeedXZ_6b63d0);
NFS_DIAGNOSTIC_CODE(0x006b63d0, nfs::car::SpeedXZ_6b63d0);
