#include "game/camera/controllers/camera_aim_frame.h"
#include "game/math/matrices/matrix.h"
#include "game/math/vectors/vector_transform.h"
#include "game/math/geometry/native_legacy_geometry.h"
#include "game/math/precision_arithmetic.h"
#include "platform/render/math.h"
#include <bit>
#include <cstring>

namespace nfs::camera {
void* InvertRigidTransform_6bde60(void* result,const void* source) {
    const auto* input=static_cast<const float*>(source);
    float transpose[16]{},translation[16]{};
    for(unsigned row=0;row<3;++row)for(unsigned column=0;column<3;++column)
        std::memcpy(transpose+row*4+column,input+column*4+row,4);
    transpose[15]=1;
    for(unsigned i=0;i<4;++i)translation[i*5]=1;
    for(unsigned i=0;i<3;++i)translation[12+i]=math::StoreCalculation32(-math::Calculation(input[12+i]));
    platform::render::MatrixMultiply(result,translation,transpose);
    return result;
}
CameraAimFrame::CameraAimFrame(float* matrix,const float* eye,const float* target)
    :matrix_(matrix),eye_(eye),target_(target){}
void CameraAimFrame::CaptureUp(){for(unsigned i=0;i<3;++i)up_[i]=math::StoreCalculation32(-math::Calculation(matrix_[1+i*4]));}
void CameraAimFrame::BuildFrames(){math::BuildLookAtMatrix(frame_,eye_,target_,up_);InvertRigidTransform_6bde60(inverse_,frame_);}
void CameraAimFrame::ProjectTarget(){math::eMulVector3(localTarget_,frame_,target_);}
void CameraAimFrame::ApplyPlanarOffset(const float* offset){
    math::WithPrecision([&]<class Real>(){for(unsigned i=0;i<2;++i){
        const auto product=math::RoundCalculation<Real>(math::Calculation(localTarget_[2])*offset[i]);
        localTarget_[i]=math::StoreCalculation32(math::RoundCalculation<Real>(math::Calculation(localTarget_[i])-product));
    }});
}
void CameraAimFrame::PublishAim(){math::eMulVector3(movedTarget_,inverse_,localTarget_);math::BuildLookAtMatrix(matrix_,eye_,movedTarget_,up_);}
void CameraAimFrame::Reaim(const float* volatile& offset){CaptureUp();BuildFrames();ProjectTarget();const float* held=offset;ApplyPlanarOffset(held);PublishAim();}
void ReaimCameraTransform(void*,float* matrix,const float* eye,const float* target,const float* offset){CameraAimFrame(matrix,eye,target).Reaim(offset);}
// 0x468960: normalization and both matrix consumers execute directly.
void* CameraAimFrame::TurnForward(float* output,const float* origin,const float* target,unsigned angle){
    float axis[3],matrix[16],forward[4]{0,0,1,0};
    math::WithPrecision([&]<class Real>(){for(unsigned i=0;i<3;++i)axis[i]=math::StoreCalculation32(math::RoundCalculation<Real>(math::Calculation(target[i])-origin[i]));});
    math::NormaliseThree(axis,axis);math::AxisAngleToAffine_6bd980(matrix,axis,angle);
    return math::eMulVector3(output,matrix,forward);
}
void* CameraAimFrame::TurnForwardEntry(float* output,const float* origin,const float* target,unsigned angle){return TurnForward(output,origin,target,angle);}
}
