#include "game/math/vectors/vector_normalization.h"
#if defined(__i386__)
#include "core/hook.h"
#endif

namespace nfs::math {
float* NormaliseIntoGated(const float* source, float* destination) {
    return VectorNormalization::IntoGatedArguments(source, destination);
}
void PublishUnitVector_40feb0(const float* source, float* destination) {
    VectorNormalization::IntoOrZeroArguments(source, destination);
}
float* NormaliseInPlace_410200(float* vector) {
    return VectorNormalization::GatedInPlace(vector);
}
}  // namespace nfs::math
namespace nfs::sweep21 {
math::VectorScalar NormaliseFourInPlace(float* vector) {
    return math::VectorNormalization::FourInPlaceArgument(vector);
}
#if defined(__i386__)
math::VectorScalar NFS_THISCALL NormaliseThreeInPlace(float* vector) {
#else
math::VectorScalar NormaliseThreeInPlace(float* vector) {
#endif
    return math::VectorNormalization::ThreeInPlace(vector);
}
}  // namespace nfs::sweep21

#if defined(__i386__)
NFS_BIND_CODE(0x0040fe20, nfs::math::NormaliseIntoGated);
NFS_DIAGNOSTIC_CODE(0x0040fe20, nfs::math::NormaliseIntoGated);
NFS_BIND_CODE(0x0040feb0, nfs::math::PublishUnitVector_40feb0);
NFS_DIAGNOSTIC_CODE(0x0040feb0, nfs::math::PublishUnitVector_40feb0);
NFS_BIND_CODE(0x00410200, nfs::math::NormaliseInPlace_410200);
NFS_DIAGNOSTIC_CODE(0x00410200, nfs::math::NormaliseInPlace_410200);
NFS_BIND_CODE(0x004885d0, nfs::sweep21::NormaliseFourInPlace);
NFS_DIAGNOSTIC_CODE(0x004885d0, nfs::sweep21::NormaliseFourInPlace);
NFS_BIND_CODE(0x00488680, nfs::sweep21::NormaliseThreeInPlace);
NFS_DIAGNOSTIC_CODE(0x00488680, nfs::sweep21::NormaliseThreeInPlace);

#endif
