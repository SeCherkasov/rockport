#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"
#include "game/math/legacy/ramp.h"
#include "game/math/legacy/table.h"
#include "game/car/suspension/chassis.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
long double TableAngleScrubbed(float first, float second);;
using TableAngleScrubbedFn = long double(float first, float second);;
}  // namespace nfs::math


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void TransformVector_401670(const void* vector, const void* matrix, void* out);
}  // namespace nfs::math



// Chassis, zPhysicsBehaviors.obj.

namespace nfs::car {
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

// 0x0068D420, 58 bytes. Chassis::ComputeMaxSlip: UMath::Ramp 0x00401AE0
// (cdecl, three words, st(0) answer) of the speed +0xBC between 10.0 and
// 71.0, plus 0x008933D4 (wide); when the halfword +0xCC is zero the answer
// is 0x008AAC80 instead (the sum is still computed). stdcall, `ret 0x4`,
// st(0) answer left wide.
long double NFS_STDCALL ComputeMaxSlip_68d420(void* chassis) {
    // 0x0068D425 forwards the speed payload with MOV/PUSH, not FLD/FSTP.
    volatile unsigned speedWord = At<unsigned>(chassis, 0xbc);
    const unsigned speed = speedWord;
    long double answer;
    // 0x0068D43E reads CC before FADD; even the override path performs
    // that addition. Keep the result wide and replace it only afterwards.
    asm volatile("cmpw $0, 0xcc(%[state])\n\t"
                 "fadds %[bias]\n\t"
                 "jne 1f\n\t"
                 "fstp %%st(0)\n\t"
                 "flds %[override]\n\t"
                 "1:"
                 : "=t"(answer)
                 : "0"(::nfs::Named<::nfs::math::RampFn>(
                           &::nfs::math::InverseLerp_401ae0)(
                           __builtin_bit_cast(float, speed),
                           __builtin_bit_cast(float, 0x41200000u),
                           __builtin_bit_cast(float, 0x428e0000u))),
                   [state] "r"(chassis),
                   [bias] "m"(NFS_OBJ(sharedGeneralHalf)),
                   [override] "m"(NFS_OBJ(rdata_008AAC80))
                 : "cc", "memory");
    return answer;
}

}  // namespace nfs::car

namespace nfs::car {
// 0x0068D5F0, 73 bytes. Chassis::ComputeLateralGripScale: the float at
// 0x008AAC70 when the halfword +0xC8 of the argument is 1; otherwise the
// grip table 0x008F8E08 (Table::GetValue 0x006533B0, thiscall, `ret 0x4`)
// at UMath::Ramp (0x00401AE0, cdecl, three words) of the word +0xBC
// between 0 and 37.99755f, rounded (fstp), times the float at 0x008AAC94,
// left wide. stdcall, `ret 0x4`.
long double NFS_STDCALL ComputeLateralGripScale_68d5f0(void* chassis) {
    if (At<unsigned short>(chassis, 0xc8) == 1) {
        long double answer;
        asm volatile("flds %[constant]"
                     : "=t"(answer)
                     : [constant] "m"(*reinterpret_cast<const float*>(NFS_AT_INT(rdata_008AAC70)))
                     : "memory");
        return answer;
    }
    // Forward the payload with integer moves, then reproduce 0x0068D61A:
    // the rounded Ramp result overwrites our incoming state-pointer word.
    volatile unsigned inputWord = At<unsigned>(chassis, 0xbc);
    const unsigned input = inputWord;
    asm volatile("fstps %[key]"
                 : [key] "+m"(chassis)
                 : "t"(::nfs::Named<::nfs::math::RampFn>(
                           &::nfs::math::InverseLerp_401ae0)(
                           __builtin_bit_cast(float, input), 0.0f,
                           __builtin_bit_cast(float, 0x4217fd7eu)))
                 : "st", "memory");
    volatile unsigned roundedWord = reinterpret_cast<unsigned>(chassis);
    const unsigned key = roundedWord;
    long double answer;
    asm volatile("fmuls %[factor]"
                 : "=t"(answer)
                 : "0"(::nfs::Named<::nfs::math::TableGetValueFn>(
                           &::nfs::math::TableGetValue_6533b0)(
                           reinterpret_cast<const void*>(NFS_AT_INT(data_008F8E08)), __builtin_bit_cast(float, key))),
                   [factor] "m"(*reinterpret_cast<const float*>(NFS_AT_INT(rdata_008AAC94)))
                 : "memory");
    return answer;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0068d420, nfs::car::ComputeMaxSlip_68d420);
NFS_DIAGNOSTIC_CODE(0x0068d420, nfs::car::ComputeMaxSlip_68d420);
NFS_BIND_CODE(0x0068d5f0, nfs::car::ComputeLateralGripScale_68d5f0);
NFS_DIAGNOSTIC_CODE(0x0068d5f0, nfs::car::ComputeLateralGripScale_68d5f0);
