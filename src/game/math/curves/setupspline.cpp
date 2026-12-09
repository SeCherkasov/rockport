#include "game/math/curves/spline_runtime_layout.h"
#include <cstdint>
#include "game/math/curves/spline_basis.h"
#include "core/field.h"
#include "core/fill.h"
#if !defined(__x86_64__)
#include "core/hook.h"
#endif
#include "core/opaque.h"
#include "core/original.h"
#if !defined(__x86_64__)
#include "game/math/original_data/objects.h"
#endif


// SetupSpline, zMisc.obj.

namespace nfs::math {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + ::nfs::math::QuickSplineField(offset));
}

}  // namespace

// 0x00657D90, 78 bytes. Sets up a spline: the two words at +0x4 and +0x8,
// the basis at +0x28 (0x009259D0 when there is no second word, else 0),
// +0x24 = +0x20 + 0x10, kind byte +0x1A 2 (3 without a first word), the
// rest cleared, then the shared basis is built (0x006490E0, no arguments).
// Thiscall, `ret 0x8`.
using Build657d90Fn = void();

void NFS_THISCALL SetupSpline_657d90(void* self, void* points,
                                     void* basis) {
    #if defined(__x86_64__)
    At<unsigned>(self, 0x4) = static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(points));
#else
    At<void*>(self, 0x4) = points;
#endif
    #if defined(__x86_64__)
    At<unsigned>(self, 0x8) = static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(basis));
#else
    At<void*>(self, 0x8) = basis;
#endif
    At<std::uintptr_t>(self, 0x28) = 0u;
    if (basis == nullptr) {
        At<std::uintptr_t>(self, 0x28) = reinterpret_cast<std::uintptr_t>(::nfs::math::DefaultSplineBasis());
    }
    At<unsigned char*>(self, 0x24) = At<unsigned char*>(self, 0x20) + 0x10u;
    At<unsigned char>(self, 0x1a) = 2u;
    if (points == nullptr) {
        At<unsigned char>(self, 0x1a) = 3u;
    }
    At<unsigned>(self, 0x14) = 0u;
    At<unsigned char>(self, 0x18) = 1u;
    At<unsigned short>(self, 0x1e) = 0u;
    At<unsigned>(self, 0xc) = 0u;
    At<unsigned>(self, 0x10) = 0u;
    ::nfs::Named<Build657d90Fn>(&::nfs::math::BuildSplineBasis)();
}

}  // namespace nfs::math

#if !defined(__x86_64__)
NFS_BIND_CODE(0x00657d90, nfs::math::SetupSpline_657d90);
#endif
#if !defined(__x86_64__)
NFS_DIAGNOSTIC_CODE(0x00657d90, nfs::math::SetupSpline_657d90);
#endif
