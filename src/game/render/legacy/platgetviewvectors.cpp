#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/memory/legacy/memory.h"
#include "game/stl/legacy/nodetraits.h"
#include "game/stl/trees/tree.h"

namespace nfs::math {
                                   // 0x00401670
void CopyMatrix4x4_444fe0(void* destination, const void* source);
}  // namespace nfs::math

namespace nfs::sweep47 {

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using CopyMatrix4x4_444fe0Fn = decltype(::nfs::math::CopyMatrix4x4_444fe0);

// The three axes of a matrix, read out of a copy rather than out of the matrix
// itself. The copy is what the original makes, and it matters: the three
// destinations may be anywhere, including inside the source.
void PlatGetViewVectors(void* const* source, float* first, float* second,
                        float* third) {
    float matrix[16];
    ::nfs::Named<CopyMatrix4x4_444fe0Fn>(&::nfs::math::CopyMatrix4x4_444fe0)(matrix, *source);

    first[0] = matrix[0];
    first[1] = matrix[4];
    first[2] = matrix[8];
    second[0] = matrix[1];
    second[1] = matrix[5];
    second[2] = matrix[9];
    third[0] = matrix[2];
    third[1] = matrix[6];
    third[2] = matrix[10];
}

}  // namespace nfs::sweep47

NFS_BIND_CODE(0x006bcc00, nfs::sweep47::PlatGetViewVectors);
NFS_DIAGNOSTIC_CODE(0x006bcc00, nfs::sweep47::PlatGetViewVectors);
