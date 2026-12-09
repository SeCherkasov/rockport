#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/math/scalar/inverse_trigonometry.h"
#include "game/world/roads/wroadnav.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/x87.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::math {
float Clamp_401d70(float value, float low, float high);;
using Clamp_401d70Fn = float(float value, float low, float high);;
float AbsoluteValue(float value);;
using AbsoluteValueFn = float(float value);;
}  // namespace nfs::math

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
long double UMath_Normalize(float* vector);
}  // namespace nfs::math



// CookieTrailCurvature, zWorld2.obj.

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

long double Wide(float value) {
    return value;
}

}  // namespace

namespace {

unsigned Bits_778910(const volatile float& value) {
    unsigned word;
    __builtin_memcpy(&word, const_cast<const float*>(&value), 4);
    return word;
}

using Busy778910Fn = bool NFS_THISCALL(void* self);
using Closest778910Fn = int NFS_THISCALL(void* self, const void* place,
                                         int flag);
using Record778910Fn = const unsigned char* NFS_THISCALL(void* ring,
                                                         int index);
using Sub778910Fn = void(const void* a, const void* b, float* out);
using Normalize778910Fn = long double(float* vector);
// UMath::Max and UMath::Min (0x00401DC0, 0x00401DA0), cdecl, the answer in
// st(0); the first argument is always a pushed word.
using Max778910Fn = float(unsigned first, float second);
using Min778910Fn = float(unsigned first, unsigned second);
using Clamp778910Fn = float(float value, float low, float high);
using ClampWord778910Fn = float(unsigned value, unsigned low,
                                      unsigned high);
using Abs778910Fn = float(float value);
using Ramp778910Fn = float(float value, float low, unsigned high);

}  // namespace

struct WRoadNav::TrailCurvature {
    WRoadNav* navigator;
    unsigned char* at;
    int* ring;
    volatile float bend;
    volatile float turn;
};

// 0x00778910, 1341 bytes. WRoadNav::CookieTrailCurvature: the larger of two
// bends. The first, only with more than two cookies, +0x55 set, +0x58 or
// +0x5C set and 0x00404690 clear: the XZ direction from `point` to +0x164,
// longer than 0x0089096C (0x41 + jne: only "greater" passes) and with the
// closest cookie ahead of +0x158 (0x00775A00) found, is turned against the
// XZ direction +0x158 -> +0x98 (arc sine of the clamped cross product,
// 0x00778A2E), folded past 0x008B5A10 when the two point apart (0x5 + jp:
// only "less"), scaled by its own sine and, with +0x5C, by the squared ramp
// of the heading's lean past +0x64; clamped to 0x009B3A18 and divided by
// the reach (at least 1.0 and the cookie's width). The second walks the
// cookies from +0x4, each width clamped into [0x008B5C94, 0x00890DC4] (NaN
// to the upper), and averages the mean of neighbouring widths weighted by
// +0x18, both sums held at full width (0x00778BCD); only a positive weight
// divides (0x00778E00). The first wins unless the second is strictly
// greater (0x00778E25). Thiscall, `ret 0x8`, the answer a loaded float.
// One borrowed navigator/ring for both estimates. The two phase handoffs
// are the original volatile binary32 turn/bend slots; wide kernels stay local.
float NFS_THISCALL WRoadNav::CookieTrailCurvature(
    WRoadNav* self, const float* point, const float* heading) {
    unsigned char* const at = reinterpret_cast<unsigned char*>(self);
    int* const ring = At<int*>(at, 0x8);
    if (ring == nullptr) {
        return NFS_OBJ(sharedFloatZero);
    }
    TrailCurvature operation{self, at, ring, 0.0f, 0.0f};
    EstimateOcclusionBend(operation, point, heading);
    MeasureTrailBend(operation);
    volatile float& bend = operation.bend;
    volatile float& turn = operation.turn;
    if (bend > turn) {
        return bend;
    }
    return turn;
}

void WRoadNav::EstimateOcclusionBend(
    TrailCurvature& operation, const float* point, const float* heading) {
    WRoadNav* const self = operation.navigator;
    unsigned char* const at = operation.at;
    int* const ring = operation.ring;
    volatile float& turn = operation.turn;
    if (ring[0] > 2 && At<unsigned char>(at, 0x55) != 0 &&
        (At<int>(at, 0x58) != 0 || At<int>(at, 0x5c) != 0) &&
        !::nfs::CodeAt<Busy778910Fn>(0x00404690u)(self)) {
        float toward[3];
        ::nfs::CodeAt<Sub778910Fn>(0x00401ce0u)(at + 0x164, point, toward);
        toward[1] = 0.0f;
        volatile float reach =
            ::nfs::Named<Normalize778910Fn>(&::nfs::math::UMath_Normalize)(toward);
        const int index = ::nfs::CodeAt<Closest778910Fn>(0x00775a00u)(
            self, at + 0x158, 0);
        if (reach > NFS_OBJ(sharedUnitAndBaseInterface, .unity) && index >= 0) {
            const unsigned char* const record =
                ::nfs::CodeAt<Record778910Fn>(0x007698a0u)(ring, index);
            reach = ::nfs::CodeAt<Max778910Fn>(0x00401dc0u)(
                Bits_778910(reach),
                __builtin_fabsl(Wide(At<float>(const_cast<unsigned char*>(
                                                   record),
                                               0x24)) -
                                At<float>(const_cast<unsigned char*>(record),
                                          0x20)));
            float along[3];
            ::nfs::CodeAt<Sub778910Fn>(0x00401ce0u)(at + 0x98, at + 0x158,
                                                    along);
            along[1] = 0.0f;
            ::nfs::Named<Normalize778910Fn>(&::nfs::math::UMath_Normalize)(along);
            const long double sine = ::nfs::Named<::nfs::math::Clamp_401d70Fn>(&::nfs::math::Clamp_401d70)(Wide(toward[2]) * along[0] -
                                 Wide(along[2]) * toward[0],
                             -1.0f, 1.0f);
            turn = ::nfs::Named<::nfs::math::AbsoluteValueFn>(&::nfs::math::AbsoluteValue)(
                ::nfs::math::ArcSine(sine) * NFS_OBJ(sharedUnitAndBaseInterface, .unity));
            if (Wide(along[2]) * toward[2] + Wide(toward[0]) * along[0] <
                NFS_OBJ(sharedFloatZero)) {
                turn = Wide(NFS_OBJ(rdata_008B5A10, .field_00)) - turn;
            }
            reach = ::nfs::CodeAt<Max778910Fn>(0x00401dc0u)(
                Bits_778910(reach), 1.0f);
            turn = ::nfs::Sine(::nfs::CodeAt<Min778910Fn>(0x00401da0u)(
                                   Bits_778910(turn), 0x3fc90fdbu) *
                               NFS_OBJ(sharedUnitAndBaseInterface, .unity)) *
                   turn;
            if (At<int>(at, 0x5c) != 0) {
                volatile float lean = Wide(toward[2]) * heading[2] +
                                      Wide(toward[1]) * heading[1] +
                                      Wide(toward[0]) * heading[0];
                const long double ramp =
                    ::nfs::CodeAt<Ramp778910Fn>(0x00401ae0u)(
                        Wide(lean) - At<float>(at, 0x64), 0.0f,
                        Bits_778910(lean));
                turn = ramp * ramp * turn;
            }
            turn = ::nfs::CodeAt<ClampWord778910Fn>(0x00401d70u)(
                       Bits_778910(turn), 0u,
                       NFS_OBJ(bss_009B3A18)) /
                   reach;
        }
    }
}

void WRoadNav::MeasureTrailBend(TrailCurvature& operation) {
    unsigned char* const at = operation.at;
    int* const ring = operation.ring;
    volatile float& bend = operation.bend;
    // 0x00778B24: the cookie ring, records of 0x40 bytes from +0x10.
    long double weighted = 0.0L;
    long double total = 0.0L;
    const int start = At<int>(at, 0x4);
    volatile float previous = 0.0f;
    for (int cookie = start; cookie < ring[0]; ++cookie) {
        const int count = ring[0];
        const int capacity = ring[2];
        const int slot = count < capacity
                             ? cookie % count
                             : (ring[1] + cookie + 1) % capacity;
        unsigned char* const record =
            reinterpret_cast<unsigned char*>(ring) + 0x10 + slot * 0x40;
        const float width = At<float>(record, 0x1c);
        float held;
        if (width < NFS_OBJ(earlySharedFloat0p01)) {
            held = NFS_OBJ(rdata_008B5C94) > width
                       ? NFS_OBJ(rdata_008B5C94)
                       : width;
        } else {
            held = NFS_OBJ(earlySharedFloat0p01);
        }
        if (cookie > start) {
            const long double weight = At<float>(record, 0x18);
            weighted +=
                (Wide(held) + previous) * NFS_OBJ(sharedGeneralHalf) * weight;
            total += weight;
        }
        previous = held;
    }
    if (total > NFS_OBJ(sharedFloatZero)) {
        bend = __builtin_fabsl(weighted / total);
    }
}

// Fixed startup table callback. Keep the original packed cell and value.
void InitializeRoadTrailCurvatureClamp() {
    NFS_OBJ(bss_009B3A18) = 0x40490fdbu;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00778910, nfs::world::WRoadNav::CookieTrailCurvature);
NFS_DIAGNOSTIC_CODE(0x00778910, nfs::world::WRoadNav::CookieTrailCurvature);

NFS_BIND_CODE(0x0088d600, nfs::world::InitializeRoadTrailCurvatureClamp);
NFS_DIAGNOSTIC_CODE(0x0088d600, nfs::world::InitializeRoadTrailCurvatureClamp);
