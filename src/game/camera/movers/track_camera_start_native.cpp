#if defined(__x86_64__)
#include "game/camera/movers/track_camera_start.h"
#include "game/camera/legacy/probe.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/native_transcendentals.h"
#include "game/math/scalar/tableangle.h"
#include "game/math/scalar/random.h"
#include "core/hook.h"
#include <bit>
#include <cstring>
namespace nfs::camera {
namespace {
TrackCameraStartRuntime* runtime;
float Value(unsigned bits){return std::bit_cast<float>(bits);}
unsigned Word(float value){return std::bit_cast<unsigned>(value);}
template<class Real> math::Calculation Round(math::Calculation value){return math::RoundCalculation<Real>(value);}
void CopyPoint(TrackCameraPoint& to,const float* from){for(unsigned i=0;i<3;i++){unsigned word;std::memcpy(&word,from+i,4);to.words[i]=word;}to.words[3]=0;}
const float* FramePoint(void* frame,unsigned offset){return reinterpret_cast<const float*>(static_cast<const unsigned char*>(frame)+offset);}
void SeedPoint(TrackCameraPoint& to,const float* from){unsigned x;std::memcpy(&x,from,4);to.words[0]=x;to.words[1]=Word(math::StoreCalculation32(from[1]));to.words[2]=Word(math::StoreCalculation32(from[2]));to.words[3]=0;}
}
void SetTrackCameraStartRuntime(TrackCameraStartRuntime& value){runtime=&value;}
void ClearTrackCameraStartRuntime(TrackCameraStartRuntime& value){if(runtime==&value)runtime=nullptr;}
struct TrackCameraMover::StartState {bool aimed;float span;float across[3],out[3],scratch[3],nearest[3],secondEye[3],firstEye[3];};
void TrackCameraMover::SeedTrackPoints(StartState& state){
    for(auto& point:eye.points)SeedPoint(point,FramePoint(renderer,0x40));
    for(auto& point:aim.points)SeedPoint(point,FramePoint(renderer,0x60));
    state.aimed=FindTrackCameraTarget(runtime->nearest,*this,state.nearest);
}
void TrackCameraMover::PlaceTrackEyes(StartState& state){
    math::WithPrecision([&]<class Real>() {
        using math::Calculation;using math::StoreCalculation32;
        const float* const eyePosition=FramePoint(renderer,0x40);
        const float* const lookPosition=FramePoint(renderer,0x60);
        const auto x=Round<Real>(Calculation(eyePosition[0])-lookPosition[0]);
        const float y=StoreCalculation32(Round<Real>(Calculation(eyePosition[1])-lookPosition[1]));
        const auto z=Round<Real>(Calculation(eyePosition[2])-lookPosition[2]);
        const auto horizontal=Round<Real>(Round<Real>(x*x)+Round<Real>(z*z));
        state.span=StoreCalculation32(Round<Real>(nfs::SquareRoot(Round<Real>(horizontal+Round<Real>(Calculation(y)*y)))));
        state.out[0]=StoreCalculation32(Round<Real>(Calculation(lookPosition[0])-state.nearest[0]));
        const auto outY=Round<Real>(Calculation(lookPosition[1])-state.nearest[1]);
        state.out[2]=StoreCalculation32(Round<Real>(Calculation(lookPosition[2])-state.nearest[2]));
        const auto squared=Round<Real>(Round<Real>(Calculation(state.out[0])*state.out[0])+Round<Real>(outY*outY));
        auto norm=Round<Real>(nfs::SquareRoot(squared));
        if(norm<math::Calculation(0.1f))norm=0.1f;
        const auto inverse=Round<Real>(1.0/norm);
        state.across[1]=StoreCalculation32(Round<Real>(outY*inverse));
        // 894820=5.0f. X retains its unrounded normalization for this multiply.
        state.across[0]=StoreCalculation32(Round<Real>(Round<Real>(Calculation(state.out[0])*inverse)*5.0));
        state.across[1]=StoreCalculation32(Round<Real>(Calculation(state.across[1])*5.0));
        auto height=state.out[2]>z?Calculation(state.out[2]):z;
        if(height>2.25)height=2.25;
        height=Round<Real>(height+0.25);
        state.out[0]=StoreCalculation32(Round<Real>(Calculation(state.across[0])+lookPosition[0]));
        state.out[1]=StoreCalculation32(Round<Real>(Calculation(state.across[1])+lookPosition[1]));
        state.out[2]=StoreCalculation32(Round<Real>(height+lookPosition[2]));
        const auto yz=Round<Real>(Round<Real>(Calculation(y)*state.across[1])+Round<Real>(z*height));
        const auto dot=Round<Real>(yz+Round<Real>(x*state.across[0]));
        const auto acrossSquared=Round<Real>(Round<Real>(Calculation(state.across[1])*state.across[1])+Round<Real>(Calculation(state.across[0])*state.across[0]));
        const auto length=Round<Real>(nfs::SquareRoot(Round<Real>(acrossSquared+Round<Real>(height*height))));
        const auto cosine=Round<Real>(dot/Round<Real>(length*state.span));
        if(cosine<0){
            auto factor=Round<Real>(Round<Real>(1.0-cosine)*0.5);
            const auto cross=Round<Real>(Round<Real>(x*state.across[1])-Round<Real>(Calculation(y)*state.across[0]));
            if(cross<0)factor=-factor;
            const auto firstXOffset=-Round<Real>(Calculation(y)*factor);
            state.firstEye[1]=StoreCalculation32(Round<Real>(x*factor));
            state.secondEye[0]=StoreCalculation32(Round<Real>(Calculation(state.across[1])*factor));
            state.secondEye[1]=StoreCalculation32(-Round<Real>(Calculation(state.across[0])*factor));
            const auto firstX=Round<Real>(firstXOffset+eyePosition[0]);
            state.across[0]=StoreCalculation32(firstX);
            const auto firstY=Round<Real>(Calculation(state.firstEye[1])+eyePosition[1]);
            std::memcpy(state.across+2,eyePosition+2,4);
            state.across[1]=StoreCalculation32(firstY);
            state.firstEye[0]=StoreCalculation32(firstX);state.firstEye[1]=StoreCalculation32(firstY);
            std::memcpy(state.firstEye+2,eyePosition+2,4);
            state.scratch[2]=state.secondEye[2]=state.out[2];
            const auto secondX=Round<Real>(Calculation(state.secondEye[0])+state.out[0]);
            state.scratch[0]=StoreCalculation32(secondX);
            const auto secondY=Round<Real>(Calculation(state.secondEye[1])+state.out[1]);
            state.scratch[1]=StoreCalculation32(secondY);
            state.secondEye[0]=StoreCalculation32(secondX);state.secondEye[1]=StoreCalculation32(secondY);
            if(!ProbeCameraTrackSegment(runtime->nearest.scene,state.firstEye,lookPosition,true)&&
               !ProbeCameraTrackSegment(runtime->nearest.scene,state.secondEye,FramePoint(renderer,0x60),true)){
                CopyPoint(eye.points[1],state.across);CopyPoint(eye.points[2],state.scratch);CopyPoint(eye.points[3],state.out);
            }
        }
        CopyPoint(aim.points[3],state.nearest);
    });
}
void TrackCameraMover::ConfigureLensAndRoll(StartState& state){
    math::WithPrecision([&]<class Real>() {
        using math::Calculation;using math::StoreCalculation32;
        const auto x=Round<Real>(Calculation(Value(eye.points[3].words[0]))-Value(aim.points[3].words[0]));
        const auto y=Round<Real>(Calculation(Value(eye.points[3].words[1]))-Value(aim.points[3].words[1]));
        const auto z=Round<Real>(Calculation(Value(eye.points[3].words[2]))-Value(aim.points[3].words[2]));
        const auto zy=Round<Real>(Round<Real>(z*z)+Round<Real>(y*y));
        const auto distance=Round<Real>(nfs::SquareRoot(Round<Real>(zy+Round<Real>(x*x))));
        state.span=StoreCalculation32(distance);if(distance<1)state.span=1;
        const unsigned short angle=static_cast<unsigned short>(static_cast<unsigned>(math::TableAngle(state.span,3))*2u);
        const unsigned selected=angle?angle>1000?(angle>0x332c?0x332c:angle):1000:0;
        const auto current=math::IntegerFloatProduct<Real>(static_cast<CameraFrame*>(renderer)->projectionAngle,0x1.68p-8f);
        const unsigned currentWord=Word(StoreCalculation32(current));
        for(unsigned p=0;p<4;p++){for(unsigned axis=0;axis<3;axis++)lens.points[p].words[axis]=currentWord;lens.points[p].words[3]=0;}
        if(selected){const unsigned selectedWord=Word(StoreCalculation32(math::IntegerFloatProduct<Real>(static_cast<int>(selected),0x1.68p-8f)));for(unsigned axis=0;axis<3;axis++)lens.points[3].words[axis]=selectedWord;}
        lens.samples=lens.points;trackRate=0x3ed70a3d;trackMode=1;
        int value=static_cast<int>(math::RandomBelow(19))+26;
        if(math::RandomBelow(2)!=0)value=-value;
        roll=Word(static_cast<float>(value));
        if(Value(roll)!=Value(rollTarget))rollMode=2;
        rollTarget=0;
        if(Value(roll)!=0)rollMode=2;
    });
}
void TrackCameraMover::FinishTrackStart(StartState& state){
    if(publishRoll==0&&runtime->publication.gate==0){
        static_cast<CameraFrame*>(renderer)->unknownB4=0;
        if(runtime->publication.gate==0)static_cast<CameraFrame*>(renderer)->unknownB8=0;
    }
    if(!state.aimed){const auto* subject=static_cast<const TrackCameraTargetView*>(target);float* timer=runtime->directorTimer(runtime->context,*subject->anchorId);if(timer&&*timer<2)*timer=-1;}
}
void TrackCameraMover::StartTrack(){
    runtime->started=1;runtime->hideHud(runtime->context);StartState state;
    SeedTrackPoints(state);if(state.aimed)PlaceTrackEyes(state);
    eye.samples=eye.points;aim.samples=aim.points;ConfigureLensAndRoll(state);FinishTrackStart(state);
}
void StartTrackCameraMover(void* self){static_cast<TrackCameraMover*>(self)->StartTrack();}
bool NFS_STDCALL Probe_4689e0(const void* first,const void* second){return ProbeCameraTrackSegment(runtime->nearest.scene,first,second,false);}
bool NFS_STDCALL ProbeFlipped_468a90(const void* first,const void* second){return ProbeCameraTrackSegment(runtime->nearest.scene,first,second,true);}
}
namespace nfs::world {
bool FindNearest_475170(void* owner,float* output){
    return camera::FindTrackCameraTarget(camera::runtime->nearest,*static_cast<camera::TrackCameraMover*>(owner),output);
}
}
NFS_BIND_CODE(0x00475170,nfs::world::FindNearest_475170);
NFS_DIAGNOSTIC_CODE(0x00475170,nfs::world::FindNearest_475170);
NFS_BIND_CODE(0x00475350,nfs::camera::StartTrackCameraMover);
NFS_DIAGNOSTIC_CODE(0x00475350,nfs::camera::StartTrackCameraMover);
NFS_BIND_CODE(0x004689e0,nfs::camera::Probe_4689e0);
NFS_DIAGNOSTIC_CODE(0x004689e0,nfs::camera::Probe_4689e0);
NFS_BIND_CODE(0x00468a90,nfs::camera::ProbeFlipped_468a90);
NFS_DIAGNOSTIC_CODE(0x00468a90,nfs::camera::ProbeFlipped_468a90);
#endif
