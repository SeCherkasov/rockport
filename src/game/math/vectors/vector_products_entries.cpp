#include "game/math/vectors/vector_products.h"
#include "game/math/vectors/vector_normalization.h"
#if defined(__i386__)
#include "core/hook.h"
#endif

namespace nfs::math {
void UMath_Cross(const float* a, const float* b, float* out) {
    VectorProducts::CrossArguments(a, b, out);
}
void Cross_5d3bc0(const float* a, const float* b, float* out) {
    VectorNormalization::GatedInPlace(VectorProducts::CrossArguments(a, b, out));
}
float* NormalisedCross_41ea60(const float* a, const float* b, float* out) {
    return VectorNormalization::GatedInPlace(VectorProducts::CrossArguments(a, b, out));
}
float* NormalisedDifference_410070(const float* a, const float* b, float* out) {
    return VectorNormalization::GatedInPlace(VectorProducts::DifferenceArguments(a, b, out));
}
}  // namespace nfs::math

#if defined(__i386__)
NFS_BIND_CODE(0x00401870, nfs::math::UMath_Cross);
NFS_DIAGNOSTIC_CODE(0x00401870, nfs::math::UMath_Cross);
NFS_BIND_CODE(0x004012f0, nfs::math::UMath_Cross);
NFS_DIAGNOSTIC_CODE(0x004012f0, nfs::math::UMath_Cross);
NFS_BIND_CODE(0x005d3bc0, nfs::math::Cross_5d3bc0);
NFS_DIAGNOSTIC_CODE(0x005d3bc0, nfs::math::Cross_5d3bc0);
NFS_BIND_CODE(0x0041ea60, nfs::math::NormalisedCross_41ea60);
NFS_DIAGNOSTIC_CODE(0x0041ea60, nfs::math::NormalisedCross_41ea60);
NFS_BIND_CODE(0x00410070, nfs::math::NormalisedDifference_410070);
NFS_DIAGNOSTIC_CODE(0x00410070, nfs::math::NormalisedDifference_410070);

#endif
