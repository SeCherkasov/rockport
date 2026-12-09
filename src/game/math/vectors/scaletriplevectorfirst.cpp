#include "game/math/calculation.h"
#if defined(__i386__)
#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"
#endif

namespace nfs::shape14 {

// The same scaling with the scalar and the vector the other way round. MSVC
// instantiated the two orders separately and never noticed they were one
// function; the two copies differ in nothing but which stack slot each operand
// arrives in, and that difference has no spelling other than two signatures.
void ScaleTripleVectorFirst(float* destination, const float* source,
                            float scale) {
    const float x = scale * source[0];
    const float y = scale * source[1];
    const float z = scale * source[2];
    destination[0] = x;
    destination[1] = y;
    destination[2] = z;
}

}  // namespace nfs::shape14

#if defined(__i386__)
namespace {

NFS_BIND_CODE(0x00444e80, nfs::shape14::ScaleTripleVectorFirst);
NFS_DIAGNOSTIC_CODE(0x00444e80, nfs::shape14::ScaleTripleVectorFirst);

}  // namespace

#endif
