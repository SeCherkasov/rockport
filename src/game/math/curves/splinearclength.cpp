#if defined(__x86_64__)
#define NFS_CURVE_REAL Real
#else
#define NFS_CURVE_REAL ::nfs::math::Calculation
#endif
#include "game/math/calculation.h"
#include "game/math/curves/native_curve_paths.h"
#include "game/math/scalar/integer_conversion.h"
#if !defined(__x86_64__)
#include "core/hook.h"
#endif
#include "core/original.h"
#include "game/math/curves/spline_arc_length_resolutions.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void NFS_THISCALL BuildArcLengthTable_659ff0(void* self);
}  // namespace nfs::math



// Reading a spline's arc-length table (built by 0x00659FF0, see
// math/arclengthtable.cpp for the object's fields).

namespace nfs::math {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00659FF0, rebuild the table: thiscall, bare `ret`, eax not read.
using Rebuild65a8e0Fn = void NFS_THISCALL(void* self);

// 0x0065A8E0, 82 bytes. The parameter at arc length `length`: a set
// +0x14 rebuilds the table first. With r = +0x1C, the entry is
// length / [0x008F8124 + 4r] and the position length * [0x008F8140 + 4r];
// both wide, cut by _ftol. The table at +0x2C is read at that entry and
// the next and interpolated by the position less its whole part (`fisub`),
// all on the register stack: (t[i+1] - t[i]) * frac + t[i], left wide in
// st(0). Nothing in the image calls it directly. Thiscall, `ret 0x4`.
::nfs::math::Calculation NFS_THISCALL ParameterAt_65a8e0(void* self, float length) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> Calculation {
#endif

#if defined(__x86_64__)
    auto& path = *static_cast<CubicPath*>(self);
    if (path.dirty != 0) BuildArcLengthTable_659ff0(self);
    const auto& resolution = kSplineArcLengthResolutions[path.resolution];
    const NFS_CURVE_REAL quotient = static_cast<NFS_CURVE_REAL>(length) / resolution.unitLength;
    const int entry = IntegerConversion::ToInt32(quotient);
    const NFS_CURVE_REAL position = static_cast<NFS_CURVE_REAL>(length) * resolution.entriesPerUnitLength;
    const float* const table = path.arcTable + entry;
    const int whole = IntegerConversion::ToInt32(position);
    const NFS_CURVE_REAL fraction = position - whole;
    return (static_cast<NFS_CURVE_REAL>(table[1]) - table[0]) * fraction + table[0];
#else
    if (At<int>(self, 0x14) != 0) {
        ::nfs::Named<Rebuild65a8e0Fn>(&::nfs::math::BuildArcLengthTable_659ff0)(self);
    }
    const auto& resolution = kSplineArcLengthResolutions[At<int>(self, 0x1c)];
    const NFS_CURVE_REAL quotient = static_cast<NFS_CURVE_REAL>(length) /
                                 resolution.unitLength;
    const int entry = static_cast<int>(static_cast<long long>(quotient));
    const NFS_CURVE_REAL position = static_cast<NFS_CURVE_REAL>(length) *
                                 resolution.entriesPerUnitLength;
    const float* const table = At<float*>(self, 0x2c) + entry;
    const int whole = static_cast<int>(static_cast<long long>(position));
    const NFS_CURVE_REAL frac = position - static_cast<NFS_CURVE_REAL>(whole);
    return (static_cast<NFS_CURVE_REAL>(table[1]) - table[0]) * frac + table[0];
#endif

#if defined(__x86_64__)
    });
#endif
}

}  // namespace nfs::math

#if !defined(__x86_64__)
NFS_BIND_CODE(0x0065A8E0, nfs::math::ParameterAt_65a8e0);
#endif
#if !defined(__x86_64__)
NFS_DIAGNOSTIC_CODE(0x0065A8E0, nfs::math::ParameterAt_65a8e0);
#endif
