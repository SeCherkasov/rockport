#include "game/math/legacy/geometry_extra.h"
#if defined(__x86_64__)
#include "game/math/native_transcendentals.h"
#include "game/math/geometry/legacy_geometry.h"
#include "game/math/legacy/rawmath.h"
#include "game/math/vectors/vector_middle.h"
#include "game/math/transforms/transform.h"
#include <cstring>

namespace nfs::math {

// 0x005C8CC0. Each upper-triangle word crosses the FP domain, its partner
// is copied raw. Translation consumes the transposed rows and original XYZ.
void InvertRigidTransformInPlace(void* matrix) {
    return ::nfs::math::WithPrecision([&]<class Real>() -> void {
        auto* m=static_cast<float*>(matrix);
        const unsigned pairs[3][2]={{1,4},{2,8},{6,9}};
        for (const auto& pair : pairs) {
            unsigned raw;
            std::memcpy(&raw,m+pair[1],sizeof(raw));
            const volatile Calculation value=m[pair[0]];
            m[pair[1]]=static_cast<float>(value);
            std::memcpy(m+pair[0],&raw,sizeof(raw));
        }
        const Real x=m[12], y=m[13], z=m[14];
        m[12]=static_cast<float>((-x*m[0]-y*m[4])-z*m[8]);
        m[13]=static_cast<float>((-x*m[1]-y*m[5])-z*m[9]);
        m[14]=static_cast<float>((-x*m[2]-y*m[6])-z*m[10]);
    });
}

// 0x0076F010: native counterpart of the existing special-register entry.
Calculation TimeToClosestApproach(const float* here, const float* there,
                                  const float* hereStep, const float* thereStep,
                                  float* closing) {
    return ::nfs::math::WithPrecision([&]<class Real>() -> Calculation {
        float drift[3], apart[3], aligned[3];
        const Real ax=static_cast<Real>(here[0])-there[0];
        const Real ay=static_cast<Real>(here[1])-there[1];
        const Real az=static_cast<Real>(here[2])-there[2];
        apart[2]=static_cast<float>(az);
        apart[0]=static_cast<float>(ax);
        apart[1]=static_cast<float>(ay);
        const Real dx=static_cast<Real>(hereStep[0])-thereStep[0];
        const Real dy=static_cast<Real>(hereStep[1])-thereStep[1];
        const Real dz=static_cast<Real>(hereStep[2])-thereStep[2];
        drift[2]=static_cast<float>(dz);
        drift[0]=static_cast<float>(dx);
        drift[1]=static_cast<float>(dy);
        NormaliseIntoGated(apart,aligned);
        *closing=static_cast<float>(-((static_cast<Real>(drift[2])*aligned[2]+
                                       static_cast<Real>(drift[1])*aligned[1])+
                                       static_cast<Real>(drift[0])*aligned[0]));
        const Real square=(static_cast<Real>(drift[2])*drift[2]+
                                   static_cast<Real>(drift[1])*drift[1])+
                                   static_cast<Real>(drift[0])*drift[0];
        if (square < 0.0001f) return 3.0f;
        const Real projection=(static_cast<Real>(apart[2])*drift[2]+
                                       static_cast<Real>(apart[1])*drift[1])+
                                       static_cast<Real>(apart[0])*drift[0];
        return (-1.0f/square)*projection;
    });
}
}

namespace nfs::sweep38 {
// 0x0048DC80. Pure quaternion construction, independent of body/vtable logic.
void RotationBetweenVectors_48dc80(const float* from,const float* to,float* out) {
    return ::nfs::math::WithPrecision([&]<class Real>() -> void {
        auto normalize=[](const float* in,float* result) {
            const Real square=(static_cast<Real>(in[0])*in[0]+
                                       static_cast<Real>(in[1])*in[1])+
                                       static_cast<Real>(in[2])*in[2];
            const float inverse=static_cast<float>(1.0f/static_cast<Real>(::nfs::SquareRoot(square)));
            result[0]=static_cast<float>(static_cast<Real>(inverse)*in[0]);
            result[1]=static_cast<float>(static_cast<Real>(inverse)*in[1]);
            result[2]=static_cast<float>(static_cast<Real>(inverse)*in[2]);
        };
        float a[3],b[3];normalize(from,a);normalize(to,b);
        const float dot=static_cast<float>((static_cast<Real>(b[2])*a[2]+
                                           static_cast<Real>(b[0])*a[0])+
                                           static_cast<Real>(b[1])*a[1]);
        if (dot > 0.99999f) {
            const unsigned words[4]={0,0,0,0x3f800000u};
            std::memcpy(out,words,sizeof(words));return;
        }
        if (dot < -0.99999f) {
            float axis[3];math::PerpendicularToLargestAxis(a,axis);
            math::AxisAngleToQuaternion(axis,3.14159274f,out);return;
        }
        float axis[3];
        axis[0]=static_cast<float>(static_cast<Real>(b[2])*a[1]-static_cast<Real>(b[1])*a[2]);
        axis[1]=static_cast<float>(static_cast<Real>(a[2])*b[0]-static_cast<Real>(b[2])*a[0]);
        axis[2]=static_cast<float>(static_cast<Real>(b[1])*a[0]-static_cast<Real>(b[0])*a[1]);
        const float angle=math::AngleBetweenVectors(a,b);
        math::AxisAngleToQuaternion(axis,angle,out);
    });
}
}
#endif
