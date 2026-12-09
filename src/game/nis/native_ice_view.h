#pragma once
#include "game/nis/native_activity_scene.h"
#include "game/camera/controllers/camera_collision.h"
#include "game/math/geometry/native_legacy_geometry.h"
#include "game/math/vectors/vector_middle.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/math/vectors/vector_transform.h"
#include "platform/render/math.h"

namespace nfs::nis {
// NISCameraMover BuildView4835A4 -> KeepEyeClear483913. The original source
// eye/aim remain smoothing outputs; placement changes only Frame::view.
inline void BuildNativeIceView(NativeActivityCameraFrame& frame,bool proceduralZeroShake=false){
    // BuildViewFrame46D800 rotates the basis before translating the eye.
    // Re-associating these products changes translation even at roll0,
    // because packed-angle cosine(0) is not exactly one.
    float forward[4]{},up[4]{0,0,-1,0},right[4]{};
    math::WithPrecision([&]<class Real>{for(unsigned i=0;i<3;++i)forward[i]=math::StoreCalculation32(
        math::RoundCalculation<Real>(math::Calculation(frame.look[i])-frame.eye[i]));});
    math::NormaliseThree(forward,forward);math::CrossIntoFirst(right,up,forward);
    math::CrossIntoFirst(up,forward,right);math::NormaliseThree(right,right);math::NormaliseThree(up,up);
    float view[16]{},shift[16]{};view[15]=1;
    for(unsigned i=0;i<3;++i){view[i*4]=right[i];view[i*4+1]=up[i];view[i*4+2]=forward[i];}
    const auto roll=math::WithPrecision([&]<class Real>{return math::IntegerConversion::ToInt32(
        math::RoundCalculation<Real>(math::Calculation(frame.roll)*65536.f));});
    math::eRotateZ(view,view,unsigned(roll));
    shift[0]=shift[5]=shift[10]=shift[15]=1;
    for(unsigned i=0;i<3;++i)shift[12+i]=math::StoreCalculation32(-math::Calculation(frame.eye[i]));
    platform::render::MatrixMultiply(frame.authoredView.data(),shift,view);
    if(proceduralZeroShake){
        // ApplyShake483702 -> 467420 still constructs these two rotations
        // at zero amplitude. Preserve their order and numeric matrix product.
        float shake[16]{};shake[0]=shake[5]=shake[10]=shake[15]=1;
        math::eRotateX(shake,shake,0);math::eRotateY(shake,shake,0);
        platform::render::MatrixMultiply(frame.authoredView.data(),frame.authoredView.data(),shake);
    }
}
inline unsigned char PlaceNativeIceView(NativeActivityCameraFrame& frame,
        const float* playerPosition,bool placeEye,const world::WorldQueryScene* collision,
        bool inTunnel,volatile float& sweepHistory){
    unsigned char result=0;
    if(placeEye&&collision){
        const volatile unsigned short lens=frame.fieldOfView;
        camera::EyePlacementArguments query{frame.authoredView.data(),playerPosition};
        result=camera::PlaceCameraEyeInResidentScene(sweepHistory,lens,*collision,inTunnel,query);
    }
    frame.hasAuthoredView=true;return result;
}
inline unsigned char PrepareNativeIceView(NativeActivityCameraFrame& frame,
        const float* playerPosition,bool placeEye,const world::WorldQueryScene* collision,
        bool inTunnel,volatile float& sweepHistory,bool proceduralZeroShake=false){
    BuildNativeIceView(frame,proceduralZeroShake);
    return PlaceNativeIceView(frame,playerPosition,placeEye,collision,inTunnel,sweepHistory);
}
}
