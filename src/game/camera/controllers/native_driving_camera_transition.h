#pragma once

#include "game/camera/controllers/cubic_camera_numeric_runtime.h"
#include "game/camera/views/camera_frame.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/geometry/native_legacy_geometry.h"
#include "game/math/vectors/vector_arithmetic.h"
#include <bit>

namespace nfs::camera {
void* InvertRigidTransform_6bde60(void*,const void*);

// SeedConstructionPose481BD0 carries the preceding view and its published
// velocities across the director switch. Both frames here use camera axes.
inline bool SeedDrivingCameraFromView(CameraFrame& previous,const float placement[16],
        const float velocity[3],CameraMotionCurves3& eye,CameraMotionCurves3& look,
        CameraMotionCurve& lens) {
    CameraMover source{};
    source.target=&previous;
    float inverse[16];
    InvertRigidTransform_6bde60(inverse,placement);
    PublishCameraFovMotion(&source,&lens);
    SeedEyeCubic_468c50(&source,reinterpret_cast<tCubic3D*>(&eye),inverse,velocity);
    SeedLookCubic_468d30(&source,reinterpret_cast<tCubic3D*>(&look),inverse,velocity);
    return math::WithPrecision([&]<class Real>{
        using math::Calculation;
        const auto r=[](Calculation value){return math::RoundCalculation<Real>(value);};
        float span[3],across[3],apart[3];
        for(unsigned i=0;i<3;++i) {
            const float placed=std::bit_cast<float>(unsigned(eye.axis[i].currentValueWord));
            const float far=std::bit_cast<float>(unsigned(look.axis[i].currentValueWord));
            const float target=std::bit_cast<float>(unsigned(eye.axis[i].targetValueWord));
            const float farTarget=std::bit_cast<float>(unsigned(look.axis[i].targetValueWord));
            span[i]=math::StoreCalculation32(r(Calculation(target)-placed));
            across[i]=math::StoreCalculation32(r(Calculation(far)-placed));
            apart[i]=math::StoreCalculation32(r(Calculation(farTarget)-target));
        }
        math::NormaliseThree(across,across);math::NormaliseThree(apart,apart);
        const auto alignment=r(r(r(Calculation(apart[2])*across[2])+r(Calculation(apart[1])*across[1]))+
            r(Calculation(apart[0])*across[0]));
        return !(math::Length3(span)>50.f) && !(alignment<-.9f);
    });
}
}
