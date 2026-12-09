#include "game/math/curves/spline_basis.h"
#include "game/memory/runtime_memory.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/math/original_data/objects.h"


namespace nfs::math {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x0065D3B0, 116 bytes. QuickSpline constructor: `count` keys (+0x1C)
// in a fresh block of (count + 3) * 16 bytes from operator new
// (0x007C66D0) at +0x20, the keys starting 16 bytes in (+0x24); the two
// inputs at +0x04 and +0x08, the latter missing meaning the shared default
// at 0x009259D0 (+0x28); mode +0x1A is 2, or 3 with no first input.
// Clears +0x00, +0x0C, +0x10, +0x14, +0x1E, sets +0x18 and +0x19, and
// builds the spline basis (0x006490E0, cdecl). Thiscall(first, second,
// count), ret 0xC, answers this.
void* NFS_THISCALL Construct_65d3b0(void* self, void* first, void* second,
                                    unsigned count) {
    using NewFn = void*(unsigned size);
    using VoidFn = void();
    const unsigned short keys = static_cast<unsigned short>(count);
    At<unsigned short>(self, 0x1cu) = keys;
    At<unsigned>(self, 0x00u) = 0u;
    At<unsigned char>(self, 0x19u) = 1u;
    char* const block = static_cast<char*>(::nfs::memory::runtime::Allocate((static_cast<unsigned>(keys) + 3u) << 4));
    At<char*>(self, 0x20u) = block;
    At<void*>(self, 0x04u) = first;
    At<void*>(self, 0x08u) = second;
    At<unsigned>(self, 0x28u) = second == nullptr ? reinterpret_cast<unsigned>(::nfs::math::DefaultSplineBasis()) : 0u;
    At<char*>(self, 0x24u) = block + 0x10;
    At<unsigned char>(self, 0x1au) = first == nullptr ? 3u : 2u;
    At<unsigned>(self, 0x14u) = 0u;
    At<unsigned char>(self, 0x18u) = 1u;
    At<unsigned short>(self, 0x1eu) = 0u;
    At<unsigned>(self, 0x0cu) = 0u;
    At<unsigned>(self, 0x10u) = 0u;
    ::nfs::Named<VoidFn>(&::nfs::math::BuildSplineBasis)();
    return self;
}

}  // namespace nfs::math

NFS_BIND_CODE(0x0065d3b0, nfs::math::Construct_65d3b0);
NFS_DIAGNOSTIC_CODE(0x0065d3b0, nfs::math::Construct_65d3b0);
