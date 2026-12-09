#include "game/math/legacy/gaussian.h"
#include "game/runtime/thread_random.h"
#if defined(__i386__)
#include "game/math/original_data/objects.h"
#include "core/hook.h"

namespace nfs::ai {
// 0x006E9020. Keep the existing shared cache and per-thread random source.
math::Calculation Gaussian_6e9020() {
    return ::nfs::math::GaussianSample(::nfs::copy::bss_00988EF4,
                                      ::nfs::copy::bss_00988EF8.unk_00,
                                      &::nfs::runtime::ThreadRandom::Next);
}
}
NFS_BIND_CODE(0x006e9020, nfs::ai::Gaussian_6e9020);
NFS_DIAGNOSTIC_CODE(0x006e9020, nfs::ai::Gaussian_6e9020);
#endif

#if defined(__x86_64__)
namespace nfs::ai {
// The original cache is shared; only the uniform generator belongs to a thread.
math::Calculation Gaussian_6e9020() {
    static float saved{};
    static unsigned char available{};
    return math::GaussianSample(saved, available, &runtime::ThreadRandom::Next);
}
}
#endif
