#include "game/math/calculation.h"
#if defined(__i386__)
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "core/original_data/shared/objects.h"
#endif

namespace nfs::sweep01 {
#if defined(__i386__)
using Intermediate = float;
#else
using Intermediate = math::Calculation;
#endif

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) +
                                       offset);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x00689D10, `ret`: four arguments on the stack and the caller takes them
// off. The matrix arrives second and the count last.
//
// MSVC unrolled the run four vectors at a time and left a one-at-a-time tail;
// both halves compute the same four dot products, so what is written here is
// the single loop the two halves are. The order in which the four products of
// each component are added is not the same for all four components, and it is
// kept: an x87 sum is not associative.
void TransformVectors_689d10(const float* source, const float* matrix,
                             float* destination, int count) {
#if defined(__x86_64__)
    return math::WithPrecision([&]<class Real>() -> void {
#else
    using Real = Intermediate;
#endif
    for (int index = 0; index < count; ++index) {
        const Real x = source[0];
        const Real y = source[1];
        const Real z = source[2];
        const Real w = source[3];

        destination[0] = z * matrix[8] + w * matrix[12] + x * matrix[0] +
                         y * matrix[4];
        destination[1] = z * matrix[9] + x * matrix[1] + w * matrix[13] +
                         y * matrix[5];
        destination[2] = z * matrix[10] + x * matrix[2] + w * matrix[14] +
                         y * matrix[6];
        destination[3] = w * matrix[15] + y * matrix[7] + z * matrix[11] +
                         x * matrix[3];

        source += 4;
        destination += 4;
    }
#if defined(__x86_64__)
    });
#endif
}



}  // namespace nfs::sweep01

#if defined(__i386__)
NFS_BIND_CODE(0x00689d10, nfs::sweep01::TransformVectors_689d10);
NFS_DIAGNOSTIC_CODE(0x00689d10, nfs::sweep01::TransformVectors_689d10);

#endif
