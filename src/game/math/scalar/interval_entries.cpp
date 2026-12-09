#if defined(__x86_64__)
#include "game/math/scalar/interval.h"
namespace nfs::math {
float InverseLerp_401ae0(float value, float low, float high) {
    return ScalarInterval::PositionArguments(value, low, high);
}
}

#else
#include "game/math/scalar/interval.h"
#include "core/hook.h"

namespace nfs::math {

float InverseLerp_401ae0(float value, float low, float high) {
    return ScalarInterval::PositionArguments(value, low, high);
}

}  // namespace nfs::math

NFS_BIND_CODE(0x00401ae0, nfs::math::InverseLerp_401ae0);
NFS_DIAGNOSTIC_CODE(0x00401ae0, nfs::math::InverseLerp_401ae0);

#endif
