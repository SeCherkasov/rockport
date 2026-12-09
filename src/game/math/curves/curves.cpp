#include "game/math/curves/curve_operands.h"
#if defined(__x86_64__)
#define NFS_CURVE_REAL Real
#else
#define NFS_CURVE_REAL ::nfs::math::Calculation
#endif
#include "game/math/calculation.h"
#include "game/math/curves/spline_runtime_layout.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/math/curves/native_curve_paths.h"
#include "game/math/vectors/vector_arithmetic.h"
#if defined(__x86_64__)
#define NFS_CURVE_WRAP ::nfs::math::CurveWrap
#else
#define NFS_CURVE_WRAP ::nfs::CodeAt<float(float, float)>(0x0045dac0u)
#endif
#include <cstdint>
#include "game/math/calculation.h"
#if !defined(__x86_64__)
#include "game/math/original_data/split_scalar_operands.h"
#endif
#include "game/math/curves/spline_basis.h"
#include "game/camera/motion/camera_impact_shake.h"
#include "game/math/curves/impulse_shaker.h"
#if !defined(__x86_64__)
#include "core/hook.h"
#endif
#include "core/original.h"
#include "game/math/legacy/tenvelope.h"
#if !defined(__x86_64__)
#include "game/math/original_data/objects.h"
#endif
#if !defined(__x86_64__)
#include "core/original_data/shared/objects.h"
#endif


// The piecewise-linear and spline curves of the 0x00649590..0x0064C500 run:
// one entry point folds a value into the range an object describes, and the
// rest evaluate a curve at a point by searching its knots and interpolating
// between the two that bracket it.
//
// They sat in one file with the region table, the chunk walker and the file
// slot pool only because MSVC gave those the same stretch of the image.

namespace nfs::math {
::nfs::math::Calculation Distance3(const float* a, const float* b);
}  // namespace nfs::math

namespace nfs::file {
int NFS_THISCALL IndexForKey_64bc80(void* self, float key);
}  // namespace nfs::file

namespace nfs::math {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(std::uintptr_t address) {
    return *reinterpret_cast<T*>(address);
}

// 0x0064BC80, thiscall with one stack argument: the index of the last knot
// at or below the value, or -1. Already restored in file/queueleaves.cpp, so
// it is called by name -- through the address it would come back to us.
int SearchKnots(void* self, float value) {
    #if defined(__x86_64__)
    auto& curve = *static_cast<tEnvelope*>(self);
    int index = 0;
    while (index < curve.field_4 && !(value < curve.field_0[index * 2])) ++index;
    return index > 0 ? index - 1 : index;
#else
    return file::IndexForKey_64bc80(self, value);
#endif
}

}  // namespace

// ---------------------------------------------------------------- curves --

// 0x006495F0. Fold a value into the range the object at +0x04 describes.
//
// Three shapes behind one entry point. Kind 0 wraps: 0x0045DAC0 is |y| times
// the fraction of x/|y|, the float modulo. Kind 1 clamps into
// [self+0x10, self+0xc - 1e-7], the epsilon at 0x008A87A8 keeping the answer
// off the upper end. Anything else passes the value through untouched.
//
// Both comparisons are written the way the fnstsw pair reads them, and the
// order matters on a NaN: the max keeps the lower bound and the min keeps the
// raised value, because in both the jump that would take the other side is the
// one the unordered result does not take.
//
// The upper bound is parked in a slot because the original parks it: `fstp
// DWORD PTR [esp]` at 0x0064961B rounds the difference to a float, and both
// the comparison at 0x00649637 and the answer at 0x00649642 reload that slot.
// Naming the variable `float` does not round it -- the difference is already
// float-typed, so at -O3 it stays on the x87 stack at full width -- and what
// the caller reads out of st(0) is then not what the original left there.
#if defined(__x86_64__)
Calculation FMod_45dac0(float, float);
Calculation ClampNativeSplineParameter(void* self, float value) {
    return WithPrecision([&]<class Real>() -> Calculation {
#else
float NFS_THISCALL Clamp_6495f0(void* self, float value) {
#endif

    const unsigned kind = At<unsigned>(self, 0x4);
    if (kind == 0) {
#if defined(__x86_64__)
        // The original caller keeps the returned x87 remainder wide.
        return FMod_45dac0(value, At<float>(self, 0xc));
#else
        return NFS_CURVE_WRAP(
            value, At<float>(self, 0xc));
#endif
    }
    if (kind != 1) {
        return value;
    }
    volatile float slot = At<float>(self, 0xc) - ::nfs::math::CurveOperands::EndpointTolerance();
    const float upper = slot;
    const float lower = At<float>(self, 0x10);
    const float raised = (value > lower) ? value : lower;
    return (upper < raised) ? upper : raised;

#if defined(__x86_64__)
    });
#endif
}
#if defined(__x86_64__)
float Clamp_6495f0(void* self, float value) {
    return static_cast<float>(ClampNativeSplineParameter(self, value));
}
#endif

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using Distance3Fn = decltype(::nfs::math::Distance3);

// 0x00649970. The index of the nearest of the sixteen-byte points at +0x24,
// counted by the word at +0x1E, or -1 when there are none.
//
// The first point is taken unconditionally -- the running best is -1 and the
// test is on the index, not on the distance -- so an empty best is never
// compared against.
int NFS_THISCALL NearestIndex_649970(void* self, const float* point) {
    int best = -1;
    float best_distance = 0.0f;

    const int count = At<unsigned short>(self, 0x1e);
    if (count == 0) {
        return best;
    }

    const float* const points = At<const float*>(self, QuickSplineField(0x24));
    for (int i = 0; i < count; ++i) {
        const float distance = ::nfs::Named<Distance3Fn>(&::nfs::math::Distance3)(point,
                                                                points + i * 4);
        if (best < 0 || distance < best_distance) {
            best_distance = distance;
            best = i;
        }
    }
    return best;
}

// 0x006499E0. Point the object at a block of control points and rebuild the
// spline basis. The table at +0x28 falls back to the one at 0x009259D0 only
// when the field at +0x08 is empty.
void NFS_THISCALL Init_6499e0(void* self, void* data) {
    At<void*>(self, 0x20) = data;
    At<unsigned char*>(self, QuickSplineField(0x24)) = static_cast<unsigned char*>(data) + 0x10;
    At<unsigned char>(self, 0x18) = 0;
    At<void*>(self, QuickSplineField(0x28)) = nullptr;
    if (At<unsigned>(self, 0x8) == 0) {
        At<void*>(self, 0x28) = ::nfs::math::DefaultSplineBasis();
    }
    math::BuildSplineBasis();
}

// 0x0064BD80. The slope of the piecewise-linear curve at a value: pairs of
// (key, value) floats behind +0x00, the pair count at +0x04.
//
// Out of range answers the zero at 0x00890968. The two range tests are the
// original's own: below the first key is a strict less-than, and at or past
// the last key is a greater-or-equal, so an unordered comparison falls through
// the first and stops at the second exactly as the fnstsw bits say.
//
// The answer is `::nfs::math::Calculation` because the original leaves one: `fdivp` writes
// st(0) and `ret` follows it, with no store to round the quotient on the way
// out. Declared `float`, GCC parks the value in a slot and reloads it before
// returning, and every caller that keeps computing on st(0) then works from a
// number the original never produced. The width of the register is the
// contract here, not the width the name suggests -- the same reasoning holds
// for 0x0064BDF0 and 0x0064C1B0 below.
::nfs::math::Calculation NFS_THISCALL Slope_64bd80(void* self, float value) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> Calculation {
#endif

    const float* const points = At<const float*>(self, 0x0);
    #if defined(__x86_64__)
    const int count = static_cast<tEnvelope*>(self)->field_4;
#else
    const int count = At<int>(self, 0x4);
#endif

    // The zero is read at each answer, not once at the top: the original
    // reloads `ds:0x890968` at every one of its three exits (0x0064BDA3 and
    // 0x0064BDD9), and a value held across the call to SearchKnots is spilled
    // into a frame slot instead -- the same four bytes, but reached the way
    // the original never reaches them.
    if (value < points[0]) {
        return ::nfs::math::CurveOperands::Zero();
    }
    if (value >= points[(count - 1) * 2]) {
        return ::nfs::math::CurveOperands::Zero();
    }

    const int i = SearchKnots(self, value);
    if (i < 0 || i > count - 2) {
        return ::nfs::math::CurveOperands::Zero();
    }
    return (static_cast<NFS_CURVE_REAL>(points[i * 2 + 3]) - points[i * 2 + 1]) /
           (static_cast<NFS_CURVE_REAL>(points[i * 2 + 2]) - points[i * 2]);

#if defined(__x86_64__)
    });
#endif
}

// 0x0064C1B0. The curve behind +0x10 read at the value at +0x14, or the zero
// when there is no curve.
//
// The original is a pass-through -- `call 0x0064BDF0` and a bare `ret` -- so
// whatever width 0x0064BDF0 leaves in st(0) is this function's answer too.
::nfs::math::Calculation NFS_THISCALL Value_64c1b0(void* self) {
    #if defined(__x86_64__)
    void* const curve = static_cast<tShaker*>(self)->envelope;
#else
    void* const curve = At<void*>(self, 0x10);
#endif
    if (curve == nullptr) {
        return ::nfs::math::CurveOperands::Zero();
    }
    #if defined(__x86_64__)
    return tEnvelope_GetValue(curve, static_cast<tShaker*>(self)->phase);
#else
    return tEnvelope_GetValue(curve, At<float>(self, 0x14));
#endif
}

// 0x0064BFB0. One record of the array at self, stride four: the curve at +0x00
// read at the value at +0x0C, scaled by +0x18 and truncated toward zero.
//
// The truncation is _ftol, whose answer is the register pair; the type carries
// both halves rather than the low one, because the original returns whatever
// 0x007C4B80 left in edx:eax.
long long NFS_THISCALL ScaledValue_64bfb0(void* self, unsigned index) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> long long {
#endif

#if defined(__x86_64__)
    auto& channels = *static_cast<CurveChannels*>(self);
    return IntegerConversion::ToInt64(static_cast<NFS_CURVE_REAL>(tEnvelope_GetValue(channels.envelopes[index], channels.phase[index])) * channels.scale[index]);
#else
    const unsigned base = index * 4;
    const NFS_CURVE_REAL value =
        tEnvelope_GetValue(At<void*>(self, base), At<float>(self, base + 0xc));
    return static_cast<long long>(value * At<float>(self, base + 0x18));
#endif

#if defined(__x86_64__)
    });
#endif
}

// 0x0064C3E0. The same on the entry of the table at 0x00925AA0, stride 32.
//
// The base is taken as a pointer and the index added to it, not folded into
// one integer expression: written the other way GCC turns 0x00925AA0 + n * 32
// into (n + 0x000492D5) * 32 and the table's address stops appearing in the
// module at all, which is exactly what make consts reads for.
float* EvaluateAt_64c3e0(unsigned index, float* out) {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return tShaker_GetValue(&camera::CameraImpactShakeBank::At(index), out);
#else
    auto* table = reinterpret_cast<unsigned char*>(camera::detail::kOriginalImpactShakeSlots);
    // The barrier keeps the base opaque: at -O3 GCC otherwise folds it
    // into the addressing mode, and the image gets an address the
    // original never names.
    __asm__("" : "+r"(table));
    return tShaker_GetValue(table + index * 0x20, out);
#endif
}

// 0x0064CAE0. The length of the polyline at +0x0C, summed once and cached at
// +0x20 until the dirty flag at +0x14 is set again.
//
// The running total goes back to memory on every step, so each partial sum is
// rounded to a float exactly as the original rounds it. The cache is cleared
// before the count is looked at, so a polyline of one point answers zero.
float NFS_THISCALL TotalLength_64cae0(void* self) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float {
#endif

#if defined(__x86_64__)
    auto& line = *static_cast<Polyline*>(self);
    if (line.dirty != 0) {
        line.length = 0.0f;
        for (int i = 1; i < line.count; ++i)
            line.length = static_cast<float>(static_cast<NFS_CURVE_REAL>(Distance3(line.points + i * 4, line.points + (i - 1) * 4)) + line.length);
        line.dirty = 0;
    }
    return line.length;
#else
    if (At<int>(self, 0x14) != 0) {
        const int count = At<int>(self, 0x4);
        At<float>(self, 0x20) = 0.0f;
        if (count > 1) {
            const float* const points = At<const float*>(self, 0xc);
            for (int i = 1; i < count; ++i) {
                const float* const current = points + i * 4;
                At<float>(self, 0x20) =
                    ::nfs::Named<Distance3Fn>(&::nfs::math::Distance3)(
                        current, current - 4) + At<float>(self, 0x20);
            }
        }
        At<int>(self, 0x14) = 0;
    }
    return At<float>(self, 0x20);
#endif

#if defined(__x86_64__)
    });
#endif
}

}  // namespace nfs::math

#if !defined(__x86_64__)
NFS_BIND_CODE(0x006495f0, nfs::math::Clamp_6495f0);
#endif
#if !defined(__x86_64__)
NFS_DIAGNOSTIC_CODE(0x006495f0, nfs::math::Clamp_6495f0);
#endif
#if !defined(__x86_64__)
NFS_BIND_CODE(0x00649970, nfs::math::NearestIndex_649970);
#endif
#if !defined(__x86_64__)
NFS_DIAGNOSTIC_CODE(0x00649970, nfs::math::NearestIndex_649970);
#endif
#if !defined(__x86_64__)
NFS_BIND_CODE(0x006499e0, nfs::math::Init_6499e0);
#endif
#if !defined(__x86_64__)
NFS_DIAGNOSTIC_CODE(0x006499e0, nfs::math::Init_6499e0);
#endif
#if !defined(__x86_64__)
NFS_BIND_CODE(0x0064bd80, nfs::math::Slope_64bd80);
#endif
#if !defined(__x86_64__)
NFS_DIAGNOSTIC_CODE(0x0064bd80, nfs::math::Slope_64bd80);
#endif
#if !defined(__x86_64__)
NFS_BIND_CODE(0x0064bfb0, nfs::math::ScaledValue_64bfb0);
#endif
#if !defined(__x86_64__)
NFS_DIAGNOSTIC_CODE(0x0064bfb0, nfs::math::ScaledValue_64bfb0);
#endif
#if !defined(__x86_64__)
NFS_BIND_CODE(0x0064c1b0, nfs::math::Value_64c1b0);
#endif
#if !defined(__x86_64__)
NFS_DIAGNOSTIC_CODE(0x0064c1b0, nfs::math::Value_64c1b0);
#endif
#if !defined(__x86_64__)
NFS_BIND_CODE(0x0064c3e0, nfs::math::EvaluateAt_64c3e0);
#endif
#if !defined(__x86_64__)
NFS_DIAGNOSTIC_CODE(0x0064c3e0, nfs::math::EvaluateAt_64c3e0);
#endif
#if !defined(__x86_64__)
NFS_BIND_CODE(0x0064cae0, nfs::math::TotalLength_64cae0);
#endif
#if !defined(__x86_64__)
NFS_DIAGNOSTIC_CODE(0x0064cae0, nfs::math::TotalLength_64cae0);
#endif
