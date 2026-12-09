#include "game/math/curves/spline_basis.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/world/roads/quick_spline_registry.h"
#include "game/math/original_data/objects.h"
#include "core/original_data/shared/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
bool NFS_THISCALL QuickSpline_HasKink(void* self);
}  // namespace nfs::math
namespace nfs::stl {
}  // namespace nfs::stl



namespace nfs::math {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace




// 0x0065D4A0, 134 bytes. Loader of chunk 0x8003B000: each record holds a
// QuickSpline at the next 16-byte boundary past +0x0F and its keys at the
// 16-byte boundary past the payload (+0x0C bytes after the 0x10 header,
// plus 7). The spline is fixed up in place (+0x20, +0x24 = keys + 16, +0x18
// cleared, +0x28 the default 0x009259D0 when +0x08 is null), the basis is
// built (0x006490E0), it is registered with the table at 0x00925B08
// (0x0065C860, thiscall, ret 0x4) and checked by QuickSpline::HasKink
// (0x00658480, answer unused). Records advance by their size +0x04 plus 8.
// Answers 1, or 0 for another chunk id. Cdecl, bare ret.
int Load_65d4a0(void* chunk) {
    using VoidFn = void();
    using KinkFn = bool NFS_THISCALL(void* spline);
    if (At<unsigned>(chunk, 0x0u) != 0x8003b000u) {
        return 0;
    }
    char* const base = static_cast<char*>(chunk);
    for (char* record = base + 8;
         record < base + At<unsigned>(chunk, 0x4u) + 8;
         record += At<unsigned>(record, 0x4u) + 8) {
        const unsigned keys =
            (reinterpret_cast<unsigned>(record) + At<unsigned>(record, 0xcu) +
             0x10u + 0x17u) & ~0xfu;
        void* const spline = reinterpret_cast<void*>(
            (reinterpret_cast<unsigned>(record) + 0x1fu) & ~0xfu);
        At<unsigned>(spline, 0x20u) = keys;
        At<unsigned>(spline, 0x24u) = keys + 0x10u;
        const bool none = At<void*>(spline, 0x08u) == nullptr;
        At<unsigned char>(spline, 0x18u) = 0u;
        At<unsigned>(spline, 0x28u) = none ? reinterpret_cast<unsigned>(::nfs::math::DefaultSplineBasis()) : 0u;
        ::nfs::Named<VoidFn>(&::nfs::math::BuildSplineBasis)();
        world::QuickSplineRegistry::Register(static_cast<QuickSpline*>(spline));
        ::nfs::Named<KinkFn>(&::nfs::math::QuickSpline_HasKink)(spline);
    }
    return 1;
}

}  // namespace nfs::math

NFS_BIND_CODE(0x0065d4a0, nfs::math::Load_65d4a0);
NFS_DIAGNOSTIC_CODE(0x0065d4a0, nfs::math::Load_65d4a0);
