#if defined(__x86_64__)
#include "game/camera/movers/track_camera_mover.h"
#include "game/camera/movers/track_camera_runtime.h"
#include "game/camera/controllers/camera_curve_transform.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/vectors/vector_arithmetic.h"
#include "game/math/vectors/vector_middle.h"
#include "game/math/vectors/vector_transform.h"
#include "game/math/matrices/matrix.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/math/curves/curve_search.h"
#include "game/math/native_transcendentals.h"
#include "core/hook.h"
#include <bit>
namespace nfs::camera {
namespace {
TrackCameraRuntime* runtime;
float Value(unsigned word) { return std::bit_cast<float>(word); }
unsigned Word(float value) { return std::bit_cast<unsigned>(value); }
template<class Real> math::Calculation Rounded(math::Calculation value) { return math::RoundCalculation<Real>(value); }
CameraCurveTransform* Curve(TrackCameraChannel& channel) {
    static_assert(offsetof(TrackCameraChannel,ranges)==offsetof(CameraCurveTransform,basis));
    return reinterpret_cast<CameraCurveTransform*>(&channel);
}
}
void SetTrackCameraRuntime(TrackCameraRuntime& value) { runtime=&value; }
void ClearTrackCameraRuntime(TrackCameraRuntime& value) { if(runtime==&value)runtime=nullptr; }
struct alignas(16) TrackCameraMover::FrameState {
    float rateOrDistance;
    float place[4], side[4], origin[4], aimed[4], up[4], direction[4], lens[4], frame[16];
    const volatile unsigned* actualStep;
    unsigned heldStep;
};
void TrackCameraMover::SampleChannels(FrameState& state) {
    math::WithPrecision([&]<class Real>() {
        state.up[0]=state.up[1]=0;state.up[2]=1;
        // Original camera constants 8947C0=1.275f, 8947C4=.765f.
        const auto eyeStep=Rounded<Real>(math::Calculation(Value(*state.actualStep))*math::Calculation(0x1.466666p+0f));
        const auto eyePhase=Rounded<Real>(eyeStep+math::Calculation(Value(eye.phase)));
        eye.phase=Word(math::StoreCalculation32(eyePhase));
        if(eyePhase>1)eye.phase=0x3f800000;
        EvaluateCameraCurveTransform(Curve(eye),state.aimed,Value(eye.phase));
        const auto aimStep=Rounded<Real>(math::Calculation(Value(*state.actualStep))*math::Calculation(0x1.87ae14p-1f));
        state.rateOrDistance=math::StoreCalculation32(aimStep);
        const auto aimPhase=Rounded<Real>(aimStep+math::Calculation(Value(aim.phase)));
        aim.phase=Word(math::StoreCalculation32(aimPhase));
        if(aimPhase>1)aim.phase=0x3f800000;
        EvaluateCameraCurveTransform(Curve(aim),state.place,Value(aim.phase));
        const auto lensPhase=Rounded<Real>(math::Calculation(state.rateOrDistance)+math::Calculation(Value(lens.phase)));
        lens.phase=Word(math::StoreCalculation32(lensPhase));
        if(lensPhase>1)lens.phase=0x3f800000;
        EvaluateCameraCurveTransform(Curve(lens),state.lens,Value(lens.phase));
    });
}
void TrackCameraMover::PublishLens(FrameState& state) {
    if(runtime->publication.gate!=0)return;
    math::WithPrecision([&]<class Real>() {
        const auto scaled=Rounded<Real>(math::Calculation(state.lens[2])*65536.0);
        const int lensAngle=math::IntegerConversion::ToInt32(scaled);
        static_cast<CameraFrame*>(renderer)->projectionAngle=static_cast<unsigned short>(lensAngle/360);
    });
}
void TrackCameraMover::BuildViewAndDistance(FrameState& state) {
    math::WithPrecision([&]<class Real>() {
        const auto x=Rounded<Real>(math::Calculation(state.aimed[0])-state.place[0]);
        const float y=math::StoreCalculation32(Rounded<Real>(math::Calculation(state.aimed[1])-state.place[1]));
        const auto z=Rounded<Real>(math::Calculation(state.aimed[2])-state.place[2]);
        const auto zy=Rounded<Real>(Rounded<Real>(z*z)+Rounded<Real>(math::Calculation(y)*y));
        const auto square=Rounded<Real>(zy+Rounded<Real>(x*x));
        auto length=Rounded<Real>(nfs::SquareRoot(square));
        if(length<1)length=1;
        const auto inverse=Rounded<Real>(1.0/length);
        state.direction[0]=math::StoreCalculation32(Rounded<Real>(x*inverse));
        state.direction[1]=math::StoreCalculation32(Rounded<Real>(math::Calculation(y)*inverse));
        state.direction[2]=math::StoreCalculation32(Rounded<Real>(z*inverse));
        math::CrossIntoFirst(state.side,state.direction,state.up);
        state.side[0]=math::StoreCalculation32(Rounded<Real>(math::Calculation(state.side[0])*0.0));
        const auto* subject=static_cast<const TrackCameraTargetView*>(target);
        const float* const matrix=subject->matrix;
        state.side[1]=math::StoreCalculation32(Rounded<Real>(math::Calculation(state.side[1])*0.0));
        state.origin[0]=state.origin[1]=state.origin[2]=0;
        state.side[2]=math::StoreCalculation32(Rounded<Real>(math::Calculation(state.side[2])*0.0));
        state.place[0]=math::StoreCalculation32(Rounded<Real>(math::Calculation(state.place[0])+state.side[0]));
        state.place[1]=math::StoreCalculation32(Rounded<Real>(math::Calculation(state.place[1])+state.side[1]));
        math::eMulVector3(state.origin,matrix,state.origin);
        for(unsigned i=0;i<3;i++)state.place[i]=math::StoreCalculation32(Rounded<Real>(math::Calculation(state.origin[i])+state.place[i]));
        math::BuildLookAtMatrix(state.frame,state.aimed,state.place,state.up);
        const auto* distanceSubject=static_cast<const TrackCameraTargetView*>(target);
        state.rateOrDistance=math::StoreCalculation32(math::Distance3(distanceSubject->position,state.aimed));
        if(runtime->publication.gate==0)static_cast<CameraFrame*>(renderer)->focusDistance=state.rateOrDistance;
    });
}
void TrackCameraMover::SettleRollAndSubmit(FrameState& state) {
    math::WithPrecision([&]<class Real>() {
        const float heldRoll=Value(roll);
        state.heldStep=*state.actualStep;
        // Original 894780, 6.27f; the velocity and mode live in this cubic.
        rollVelocity=Word(math::StoreCalculation32(Rounded<Real>(math::Calculation(heldRoll)*math::Calculation(0x1.9147aep+2f))));
        math::Advance_6519e0(const_cast<unsigned*>(&roll),Value(state.heldStep),0,0);
        auto distance=Rounded<Real>(math::Calculation(state.rateOrDistance)+Value(roll));
        if(distance<2)distance=2;
        if(publishRoll!=0&&runtime->publication.gate==0){
            const auto sum=Rounded<Real>(distance+math::Calculation(Value(roll)));
            static_cast<CameraFrame*>(renderer)->unknownB4=Word(math::StoreCalculation32(sum));
            if(runtime->publication.gate==0)static_cast<CameraFrame*>(renderer)->unknownB8=0x40f00000;
        }
        PublishCameraFrame(*static_cast<CameraFrame*>(renderer),state.frame,state.heldStep,runtime->publication);
    });
}
void TrackCameraMover::UpdateArgument(const volatile unsigned& actualStep) {
    if(runtime->frontendBlocked(runtime->context))return;
    FrameState state;state.actualStep=&actualStep;
    SampleChannels(state);PublishLens(state);BuildViewAndDistance(state);SettleRollAndSubmit(state);
}
void UpdateTrackCameraMover(void* self,unsigned step) {static_cast<TrackCameraMover*>(self)->UpdateArgument(step);}
}
NFS_BIND_CODE(0x0047e190,nfs::camera::UpdateTrackCameraMover);
NFS_DIAGNOSTIC_CODE(0x0047e190,nfs::camera::UpdateTrackCameraMover);
#endif
