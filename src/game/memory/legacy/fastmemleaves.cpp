#include "game/memory/heap/general_heap.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"
#include "game/math/matrices/matrix.h"
#include "game/attrib/legacy/uspline.h"
#include "game/memory/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void PublishUnitVector_40feb0(const float* source, float* destination);
}  // namespace nfs::math



// Bodies from the 0x005D0000-0x005D4100 run that reach outside themselves once
// or twice and no further.
//
namespace nfs::math {
void BlendTurns(const void* first, const void* second, void* result,
                float amount);
}  // namespace nfs::math


namespace nfs::memory {
// ---------------------------------------------------------------------------
// Vector work.

// 0x005D40B0. Two edges of the record at the first argument -- the first row
// less the second, and the third row less the first -- go to 0x0041EA60, which
// crosses them and normalises the answer in place. The fourth component of
// each edge and of the answer is zero.
void EdgeCross_5d40b0(const float* rows, float* result) {
    float first[4];
    float second[4];

    first[0] = rows[0] - rows[4];
    first[1] = rows[1] - rows[5];
    first[2] = rows[2] - rows[6];
    first[3] = 0.0f;

    second[0] = rows[8] - rows[0];
    second[1] = rows[9] - rows[1];
    second[2] = rows[10] - rows[2];
    second[3] = 0.0f;

    ::nfs::CodeAt<void(const float*, const float*, float*)>(0x0041ea60u)(
        first, second, result);
    result[3] = 0.0f;
}

// 0x005D3C20. A forwarder to 0x005D2B90 with the last two arguments the other
// way round: the caller's third goes fourth and the caller's fourth goes
// third.
void BlendTurnsSwapped_5d3c20(const void* first, const void* second,
                              float amount, void* result) {
    math::BlendTurns(first, second, result, amount);
}

// 0x005D2A50. Grow in place is not on offer: a new block comes from the pool,
// the contents that fit are copied over, and the old block goes back with its
// original allocation length. The pool is the object in ecx and not the
// global one, which is the same object at every call site but is reached the
// way the original reaches it.


}  // namespace nfs::memory

// Cubic evaluation.

// Vector work.
NFS_BIND_CODE(0x005d40b0, nfs::memory::EdgeCross_5d40b0);
NFS_DIAGNOSTIC_CODE(0x005d40b0, nfs::memory::EdgeCross_5d40b0);
NFS_BIND_CODE(0x005d3c20, nfs::memory::BlendTurnsSwapped_5d3c20);
NFS_DIAGNOSTIC_CODE(0x005d3c20, nfs::memory::BlendTurnsSwapped_5d3c20);
