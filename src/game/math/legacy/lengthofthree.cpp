#if defined(__x86_64__)
#include "game/math/legacy/lengthof.h"
namespace nfs::math {
Calculation LengthOfThree_488650(const float* self) { return LengthOf_410180(self); }
}
#else
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



namespace nfs::math {

namespace {

// 0x005C5E80 nfs::math::SquareRoot -- the answer stays on the register stack.
using SquareRootFn = long double(float);

}  // namespace

// 0x00488650. Length of the three floats an object opens with. The sum is
// built on the register stack at full width and rounded once, by the store
// into the outgoing argument, which is exactly where the original rounds it
// (`fstp DWORD PTR [esp]` on 0x00488669). The root itself is handed back
// untouched, so the answer is as wide as the coprocessor made it.
long double NFS_THISCALL LengthOfThree_488650(const float* self) {
    return ::nfs::Named<::nfs::math::SquareRootRawFn>(&::nfs::math::SquareRootRaw)(
        self[0] * self[0] + self[1] * self[1] + self[2] * self[2]);
}

}  // namespace nfs::math

NFS_BIND_CODE(0x00488650, nfs::math::LengthOfThree_488650);
NFS_DIAGNOSTIC_CODE(0x00488650, nfs::math::LengthOfThree_488650);

#endif
