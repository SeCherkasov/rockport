#include "game/math/calculation.h"
#if defined(__i386__)
#include "core/hook.h"
#include "core/original.h"
#endif

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
namespace {
template<class Fn> Fn* VectorEntry(Fn* function) {
#if defined(__i386__)
    return ::nfs::Named<Fn>(function);
#else
    return function;
#endif
}
}

void MakeTurnAboutSecondAxis(float* matrix, float turns);
void MakeTurnAboutThirdAxis(float* matrix, float turns);
void TransformVector_401670(const void* vector, const void* matrix, void* out);
}  // namespace nfs::math



// TurnVector, zSim.obj.

namespace nfs::math {
namespace {
// 0x005CB420 and 0x005CB490 (ours, math/geom4.cpp): a turn matrix about the
// second and the third axis. 0x00401670 (ours, math/copymatrix4x4.cpp): a
// vector through a matrix, the destination last.
using TurnFn = void(float* matrix, float turns);
using TransformFn = void(const void* vector, const void* matrix, void* out);

// The two turns the pair below share: about the second axis, the vector
// through it, about the third axis, the result through that in place, and
// the three words copied out.
void TurnTwice(float* out, const void* vector, float second, float third) {
    float matrix[16];
    float turned[3];
    VectorEntry<TurnFn>(&::nfs::math::MakeTurnAboutSecondAxis)(matrix, second);
    VectorEntry<TransformFn>(&::nfs::math::TransformVector_401670)(vector, matrix, turned);
    VectorEntry<TurnFn>(&::nfs::math::MakeTurnAboutThirdAxis)(matrix, third);
    VectorEntry<TransformFn>(&::nfs::math::TransformVector_401670)(turned, matrix, turned);
    out[0] = turned[0];
    out[1] = turned[1];
    out[2] = turned[2];
}

}  // namespace

// 0x006E90D0, 101 bytes. cdecl, four stack words, bare `ret`: the result,
// the turn about the second axis, the turn about the third, the vector.
void TurnVector_6e90d0(float* out, float second, float third,
                       const void* vector) {
    TurnTwice(out, vector, second, third);
}

}  // namespace nfs::math

#if defined(__i386__)
NFS_BIND_CODE(0x006e90d0, nfs::math::TurnVector_6e90d0);
NFS_DIAGNOSTIC_CODE(0x006e90d0, nfs::math::TurnVector_6e90d0);

#endif
