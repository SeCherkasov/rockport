#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// GetSpeed, zPhysicsBehaviors.obj.

namespace nfs::car {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x006711B0, 55 bytes. RigidBody::GetSpeed: the squared length of the
// velocity at +0x20 of the state [+0x30], summed wide as x*x + y*y + z*z,
// rounded to float (`fstp DWORD PTR [esp]` at 0x006711D1) and handed to
// the square root 0x005C5E80 (cdecl, one word, st(0) answer). thiscall
// with no stack words, bare `ret`, st(0) answer.
using Speed6711b0RootFn = long double(float value);

// 0x0069A0F0, 55 bytes. The speed of the body [+0x60]: the squared length
// of its velocity +0x20, summed wide, rounded to float (`fstp` at
// 0x0069A111) and handed to the square root 0x005C5E80 (cdecl, one word,
// st(0) answer). thiscall with no stack words, bare `ret`, st(0) answer.
long double NFS_THISCALL GetSpeed_69a0f0(void* self) {
    void* const state = *At<void**>(self, 0x60);
    const long double x = At<float>(state, 0x20);
    const long double y = At<float>(state, 0x24);
    const long double z = At<float>(state, 0x28);
    volatile float squared = x * x + y * y + z * z;
    return ::nfs::Named<::nfs::math::SquareRootRawFn>(&::nfs::math::SquareRootRaw)(squared);
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0069a0f0, nfs::car::GetSpeed_69a0f0);
NFS_DIAGNOSTIC_CODE(0x0069a0f0, nfs::car::GetSpeed_69a0f0);
