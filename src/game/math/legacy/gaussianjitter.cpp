#include "game/math/legacy/gaussian.h"
#if defined(__i386__)
#include "core/hook.h"
#include "core/original.h"

// A value spread by a normal deviate (math/gaussian.cpp).

namespace nfs::math {
// 0x006E95C0, 20 bytes. value + deviate * (value * spread): the deviate
// from 0x006E9020 (cdecl, no arguments, answer wide in st(0)), the product
// value * spread kept wide (`fld; fmul; fmulp`), the sum left wide in st(0)
// and never rounded. cdecl, two words, `ret`.
using Deviate6e95c0Fn = long double();

long double Jitter_6e95c0(float value, float spread) {
    const long double deviate = ::nfs::Named<Deviate6e95c0Fn>(&::nfs::ai::Gaussian_6e9020)();
    return GaussianJitter(value, spread, deviate);
}

}  // namespace nfs::math

NFS_BIND_CODE(0x006e95c0, nfs::math::Jitter_6e95c0);
NFS_DIAGNOSTIC_CODE(0x006e95c0, nfs::math::Jitter_6e95c0);

#else
namespace nfs::math {
Calculation Jitter_6e95c0(float value, float spread) {
    const Calculation deviate = ::nfs::ai::Gaussian_6e9020();
    return GaussianJitter(value, spread, deviate);
}
}
#endif
