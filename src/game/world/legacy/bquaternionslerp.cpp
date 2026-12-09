#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
int ArcSine_45dd10(float sine);
long double SineOfPackedAngle(unsigned short angle);
}  // namespace nfs::math



// bQuaternion_Slerp, zBWare.obj.

namespace nfs::world {
namespace {
template <class T>
inline T ReadAt(unsigned address) {
    unsigned where = address;
    __asm__("" : "+r"(where));
    T value;
    __builtin_memcpy(&value, reinterpret_cast<const void*>(where), sizeof value);
    return value;
}

}  // namespace

// 0x00463A20. thiscall with three stack arguments and `ret 0xC`: the object is
// the first quaternion, and what follows is where the answer goes, the second
// quaternion, and how far between them to land.
//
// The dot product is summed in the original's order -- z, then y, then x, then
// w -- because that order is what its rounding produces.
//
// Two arcs apart by more than the constant at 0x00890EA8 are interpolated the
// spherical way: 0x0045DD10 turns the cosine into the game's packed angle,
// 0x0045DB30 turns a packed angle back into a sine, and the two weights are the
// sines of the two parts over the sine of the whole. Anything closer than that
// -- and anything that is not a number, because the original's `fcomp` puts the
// unordered answer on the same branch -- is interpolated in a straight line.
//
// The packed angle is sixteen bits, and the original keeps it as such: it
// subtracts the arc from 0x4000 in a full word but then reloads only `cx`, and
// the two truncated products are pushed whole into a callee that reads a word.
//
// A negative dot means the second quaternion points the other way round the
// sphere, and the first weight is negated rather than the quaternion. `fcomp`
// again puts the unordered answer with the non-negative one.
void NFS_THISCALL bQuaternion_Slerp(void* self, void* destination, const void* other,
                               float along) {
    const float* const first = static_cast<const float*>(self);
    const float* const second = static_cast<const float*>(other);
    float* const answer = static_cast<float*>(destination);

    const float dot = ((second[2] * first[2] + second[1] * first[1]) +
                       second[0] * first[0]) +
                      first[3] * second[3];

    const float one = ReadAt<float>(NFS_AT(sharedUnitAndBaseInterface));
    const float zero = ReadAt<float>(NFS_AT(sharedFloatZero));
    const float apart = __builtin_fabsf(dot);

    // 0x0045DB30 answers in st(0) at full width, and the original narrows
    // only what it stores. The first answer goes straight into the division
    // (`fdiv st,st(1)` at 0x00463A94) and the reciprocal is narrowed by the
    // `fstp DWORD PTR [esp+0x14]` behind it; the second is multiplied and
    // narrowed by `fstp DWORD PTR [esp+0x38]` at 0x00463AB9; the third is
    // multiplied at 0x00463AD0 and then stays on the register stack all the
    // way to the four products of the tail, never stored at all.
    float weight_first;
    long double weight_second;

    if ((one - apart) > ReadAt<float>(NFS_AT(earlySharedFloat0p05))) {
        const int arc = ::nfs::Named<int(float)>(&::nfs::math::ArcSine_45dd10)(apart);
        const unsigned short whole =
            static_cast<unsigned short>(0x4000 - arc);
        const long double sine =
            ::nfs::Named<long double(unsigned short)>(&::nfs::math::SineOfPackedAngle)(whole);
        const float span = static_cast<float>(whole);
        const float scale = static_cast<float>(one / sine);

        const int lower = static_cast<int>((one - along) * span);
        weight_first = static_cast<float>(
            ::nfs::Named<long double(unsigned short)>(&::nfs::math::SineOfPackedAngle)(
                static_cast<unsigned short>(lower)) *
            scale);

        const int upper = static_cast<int>(span * along);
        weight_second =
            ::nfs::Named<long double(unsigned short)>(&::nfs::math::SineOfPackedAngle)(
                static_cast<unsigned short>(upper)) *
            scale;
    } else {
        weight_first = one - along;
        weight_second = along;
    }

    if (dot < zero) {
        weight_first = -weight_first;
    }

    answer[0] = weight_second * second[0] + weight_first * first[0];
    answer[1] = weight_second * second[1] + weight_first * first[1];
    answer[2] = weight_second * second[2] + weight_first * first[2];
    answer[3] = weight_second * second[3] + weight_first * first[3];
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00463a20, nfs::world::bQuaternion_Slerp);
NFS_DIAGNOSTIC_CODE(0x00463a20, nfs::world::bQuaternion_Slerp);
