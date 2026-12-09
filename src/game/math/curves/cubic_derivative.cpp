#include "game/math/curves/curve_search.h"
#include "game/camera/legacy/tcubic1d.h"
#if defined(__i386__)
#include "core/hook.h"
#include "core/original.h"
#endif
#include <cmath>
namespace nfs::math {
#if defined(__x86_64__)
void tCubic1D_ClampDerivative(void* self,float limit) {
    return WithPrecision([&]<class Real>() {
        auto* cubic=static_cast<::nfs::camera::tCubic1D*>(self);
        const Real reciprocal=Real(1.0f)/cubic->field_24;
        const Real y=reciprocal*cubic->field_24;
        const Real slope=reciprocal*((Real(3.0f)*y*cubic->field_10+cubic->field_14+cubic->field_14)*y+cubic->field_18);
        if(std::fabs(slope)>limit) cubic->field_c=std::fabs(slope)/slope*limit*cubic->field_24;
    });
}
#else
namespace { inline float Absolute(float value){float result;__asm__("fabs" : "=t"(result) : "0"(value));return result;} }
void NFS_THISCALL tCubic1D_ClampDerivative(void* self, float limit) {
    auto* const cubic = static_cast<::nfs::camera::tCubic1D*>(self);
    const float reciprocal = 1.0f / cubic->field_24;
    const float y = reciprocal * cubic->field_24;
    const float slope =
        reciprocal * ((3.0f * y * cubic->field_10 +
                       cubic->field_14 + cubic->field_14) *
                          y +
                      cubic->field_18);
    if (Absolute(slope) > limit) {
        cubic->field_c =
            Absolute(slope) / slope * limit * cubic->field_24;
    }
}
#endif
}
#if defined(__i386__)
NFS_BIND_CODE(0x006512a0, nfs::math::tCubic1D_ClampDerivative);
NFS_DIAGNOSTIC_CODE(0x006512a0, nfs::math::tCubic1D_ClampDerivative);
#endif
