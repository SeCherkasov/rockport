#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
}  // namespace nfs::math



// AngleDelta, zCamera.obj.

namespace nfs::camera {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x0046D620, 89 bytes. Difference of two angles, each from 0x0045DED0
// (bATan, cdecl, two floats passed as bits; 0x417F5C2A second): of `first`, and
// of first + second * [0x00890DC4] rounded to float (0x0046D64C). Each
// answer is doubled and sign-extended from 16 bits, the difference taken
// by fild/fisub and scaled by [0x00890FC8]; the product is answered wide.
// cdecl, two stack words, bare `ret`.
using Angle46d620Fn = int(unsigned x, unsigned y);

long double AngleDelta_46d620(float first, float second) {
    const int before = ::nfs::CodeAt<Angle46d620Fn>(0x0045ded0u)(
        __builtin_bit_cast(unsigned, first), 0x417f5c2au);
    volatile float moved = second * NFS_OBJ(earlySharedFloat0p01) + first;
    const int after = ::nfs::CodeAt<Angle46d620Fn>(0x0045ded0u)(
        __builtin_bit_cast(unsigned, static_cast<float>(moved)),
        0x417f5c2au);
    const short from = static_cast<short>(static_cast<unsigned>(before) << 1);
    const short to = static_cast<short>(static_cast<unsigned>(after) << 1);
    return (static_cast<long double>(static_cast<int>(to)) -
            static_cast<int>(from)) *
           NFS_OBJ(earlySharedFloatHundred, .value);
}

}  // namespace nfs::camera

NFS_BIND_CODE(0x0046D620, nfs::camera::AngleDelta_46d620);
NFS_DIAGNOSTIC_CODE(0x0046D620, nfs::camera::AngleDelta_46d620);
