#include "game/math/calculation.h"
#include "game/math/legacy/gaussian.h"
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



// TurnVectorByChance, zSim.obj.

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

// 0x006E9140, 125 bytes. cdecl, three stack words, bare `ret`: the result,
// the vector and a scale. Both turns are 0x006E9020 times the scale, each
// rounded to float by its own `fstp` (0x006E914C, 0x006E9161), and the
// first is rounded before the second is drawn.
void TurnVectorByChance_6e9140(float* out, const void* vector, float scale) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#else
    using Real = Calculation;
#endif
    using DrawFn = Calculation();
    volatile float second = static_cast<Real>(VectorEntry<DrawFn>(&::nfs::ai::Gaussian_6e9020)()) * scale;
    volatile float third = static_cast<Real>(VectorEntry<DrawFn>(&::nfs::ai::Gaussian_6e9020)()) * scale;
    TurnTwice(out, vector, second, third);
#if defined(__x86_64__)
    });
#endif
}

}  // namespace nfs::math

#if defined(__i386__)
NFS_BIND_CODE(0x006e9140, nfs::math::TurnVectorByChance_6e9140);
NFS_DIAGNOSTIC_CODE(0x006e9140, nfs::math::TurnVectorByChance_6e9140);

#endif
