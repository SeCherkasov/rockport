#include "game/math/geometry/native_legacy_geometry.h"
#include "core/config.h"
#include "game/render/postprocess/accumulation_buffer.h"
#include "game/nis/native_activity_scene.h"
#include "game/math/vectors/vector_transform.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/math/curves/curve_search.h"
#include "game/camera/controllers/native_driving_camera.h"
#include "game/camera/controllers/native_pursuit_camera.h"
#include "game/time/original_data/objects.h"
#include "game/camera/controllers/native_driving_camera_transition.h"
#include "game/camera/controllers/native_driving_camera_shake.h"
#include "game/camera/controllers/cubic_camera_aim_numeric.h"
#include "game/camera/controllers/native_driving_camera_prepare_shake.h"
#include "game/car/vehicles/native_driving_vehicle.h"
#include "game/time/published_clock_ticks.h"

#include "game/attrib/images/native_attribute_access.h"
#include "game/camera/controllers/native_driving_camera_tuning.h"
#include "game/camera/controllers/camera_motion_curves.h"
#include "game/camera/controllers/camera_collision.h"
#include "game/math/native_transcendentals.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/sine.h"
#include "game/camera/controllers/cubic_camera_frame_runtime.h"
#include "game/camera/views/camera_frame.h"
#include "game/camera/views/frame_publication.h"
#include "game/math/matrices/matrix.h"
#include "game/math/vectors/vector_normalization.h"
#include "game/math/vectors/vector_arithmetic.h"
#include "game/render/scene/scene_view.h"
#include "game/render/scene/view_projection.h"
#include "game/world/collision/world_queries.h"

#include <algorithm>
#include <bit>
#include <cctype>
#include <cmath>
#include <cstring>

namespace nfs::camera {
namespace {
using Image = attrib::NativeAttributeImage;
constexpr unsigned references[]{0x585517f3,0xd74c1435,0x0c2da793,0xccf03cb3,
                                0x10204a90,0x4b675dc8,0xd76a6fad};
unsigned Short(const Image& image, std::size_t at) {
    return image.Range(at,2)?unsigned(image.bytes[at])|(unsigned(image.bytes[at+1])<<8):0;
}
std::filesystem::path AttributesPath(const std::filesystem::path& root) {
    auto path=root;
    for(const char* part:{"GLOBAL","attributes.bin"}) {
        std::error_code error;
        auto exact=path/part;
        if(!std::filesystem::exists(exact,error)) {
            std::string wanted=part;
            std::transform(wanted.begin(),wanted.end(),wanted.begin(),[](unsigned char c){return std::tolower(c);});
            for(std::filesystem::directory_iterator it(path,error),end;!error&&it!=end;it.increment(error)) {
                auto name=it->path().filename().string();
                std::transform(name.begin(),name.end(),name.begin(),[](unsigned char c){return std::tolower(c);});
                if(name==wanted){exact=it->path();break;}
            }
        }
        path=exact;
    }
    return path;
}
void PublishReceiver(CameraMotionCurves3& curves,const float* values,bool rewind,float* out) {
    curves.PublishTargetVector(values);
    if(rewind)curves.Rewind();
    for(unsigned i=0;i<3;++i) out[i]=std::bit_cast<float>(unsigned(curves.axis[i].currentValueWord));
}
}

struct NativeDrivingCamera::State {
    State() {
        frame.projectionCC=1.f; // CameraFrame::ResetProjectionParameters.
        lens.tag=1;
        for(auto* curves:{&eye,&look,&aim,&up})
            for(auto& axis:curves->axis) axis.tag=1; // 481BD0 receiver tag.
    }
    attrib::NativeAttributeAccess attributes;
    std::uint32_t vehicle=0;
    unsigned mode=3,publishedMode=3;
    struct Settings { unsigned kind;float distance,height,lateral,pitch;unsigned short lens;bool allowed,useAcceleration; } settings[7]{};
    CameraMotionCurves3 eye{},look{},aim{},up{};
    CameraFrame frame{};
    unsigned zero=0,published=0;
    FramePublicationEnvironment publication{zero,zero,zero,published,nullptr};
    std::array<float,16> view{},viewProjection{};
    std::array<float,3> eyePosition{};
    float speedRange=0;
    std::array<float,3> previousAnchor{};
    float previousSpeed=0;
    float accelerationHold=0;
    bool returningFromScene=false;
    std::array<std::array<float,3>,5> accelerationSamples{};
    std::array<float,3> accelerationSum{};
    unsigned accelerationCount=0,accelerationCursor=0;
    CameraMotionCurve lens{};
    float projectionScale=0;
    float driveBlend=0;
    float secondaryBlend=0;
    NativePursuitCamera pursuit;
    float simulationTimeScale=1;
    NativeDrivingShakeSource shakeSource;
    unsigned aimRequestStamp=0;
    volatile float sweepHistory=0;
    bool inTunnel=false,sceneCamera=false;
    unsigned lastSceneCut=~0u;
    bool reset=true,lookBack=false,loaded=false,flushOnPublish=false;
    bool trackCameraScene=false;
    void EndPursuitFrame() {
        // TrackCameraMover::Destroy474BC0 restores the actual frame owner.
        frame.projectionCC=1;frame.unknownB4=0;frame.unknownB8=0;
        frame.resetHistory=1;frame.unknown2AC=unsigned(copy::realTimeTicks);
    }
};
NativeDrivingCamera::NativeDrivingCamera():state_(std::make_unique<State>()) {}
NativeDrivingCamera::~NativeDrivingCamera()=default;

bool NativeDrivingCamera::Load(const std::filesystem::path& root,std::uint32_t vehicleKey,unsigned mode,std::string& error) {
    auto next=std::make_unique<State>();
    if(!next->attributes.image.Load(AttributesPath(root),"db",error)) return false;
    auto& image=next->attributes.image;
    const auto* vehicle=image.Find(0xa5b543b7,vehicleKey);
    if(!vehicle) vehicle=image.Find(0xa5b543b7,0xeec2271a);
    if(!vehicle) {error="missing camera vehicle attribute collection";return false;}
    for(unsigned index=0;index<7;++index) {
        const auto reference=next->attributes.Value(*vehicle,references[index]);
        if(!image.Range(reference,12)) {error="missing vehicle camera reference";return false;}
        const auto* camera=image.Find(image.Word(reference),image.Word(reference+4));
        if(!camera || !image.Range(camera->base,0x78)) {error="missing vehicle camera settings";return false;}
        const auto base=camera->base;
        auto number=[&](unsigned offset) {
            return Short(image,base+offset+2)>0?std::bit_cast<float>(image.Word(base+offset+8)):0.f;
        };
        auto& setting=next->settings[index];
        setting.kind=index;
        setting.distance=number(0x20);setting.height=number(0x40);setting.lateral=number(0x10);
        setting.pitch=number(0x50);
        // 4715E5: packed turns, binary32 source and truncation toward zero.
        setting.lens=static_cast<unsigned short>(int(number(0x30)*65536.f)/360);
        // CameraAnchor_GetPov 471624 reads a byte array at offset 0x64.
        setting.useAcceleration=Short(image,base+0x66)>0 && image.bytes[base+0x6c]!=0;
        setting.allowed=Short(image,base+0x70)>0 && image.bytes[base+0x76]!=0;
        if(!std::isfinite(setting.distance)||!std::isfinite(setting.height)||!setting.lens) {
            error="invalid camera attribute record";return false;
        }
    }
    next->vehicle=vehicleKey;next->loaded=true;
    state_=std::move(next);
    return Select(mode,error);
}
bool NativeDrivingCamera::Select(unsigned mode,std::string& error) {
    if(mode>6) mode=3; // CameraAnchor_GetPov default arm.
    if(!state_->loaded || !state_->settings[mode].allowed) {error="camera mode unavailable for vehicle";return false;}
    // RequestPovType46B050 compares against the last published mode.
    if(mode!=state_->publishedMode) {
        if(mode<2 || state_->publishedMode<2)state_->flushOnPublish=true;
        state_->mode=mode;
    }
    return true;
}
bool NativeDrivingCamera::Available(unsigned mode) const {
    return state_->loaded && mode<7 && state_->settings[mode].allowed;
}
bool NativeDrivingCamera::Cycle(std::string& error) {
    // StepMode5A3850 wraps all seven vehicle POV records and skips disabled entries.
    for(unsigned i=1;i<=std::size(state_->settings);++i) {
        const unsigned mode=(state_->mode+i)%std::size(state_->settings);
        if(state_->settings[mode].allowed) return Select(mode,error);
    }
    error="no available driving camera";return false;
}
void NativeDrivingCamera::LookBack(bool enabled) {state_->lookBack=enabled;}
bool NativeDrivingCamera::LookingBack() const {return state_->lookBack;}
void NativeDrivingCamera::Reset(){
    state_->secondaryBlend=0;
    state_->returningFromScene=false;state_->accelerationHold=0;
    state_->reset=true;state_->sweepHistory=0;state_->lastSceneCut=~0u;
    state_->accelerationSamples={};state_->accelerationSum={};
    state_->accelerationCount=state_->accelerationCursor=0;
}
void NativeDrivingCamera::ReturnFromScene() {
    Reset();
    state_->returningFromScene=state_->sceneCamera;
}
void NativeDrivingCamera::SetSpeedRange(float range){state_->speedRange=range;}
void NativeDrivingCamera::SetTunnel(bool tunnel){state_->inTunnel=tunnel;}
void NativeDrivingCamera::StartDrivePulse() {
    state_->driveBlend=1.0f;
}
void NativeDrivingCamera::SetSimulationTimeScale(float scale){state_->simulationTimeScale=scale;}
void NativeDrivingCamera::SetShakeSource(const car::DrivingCameraShakeInputs& source){
    auto& out=state_->shakeSource;out.surface=source.surface;
    out.flagBC=source.nitrous;out.flagBD=source.braking;out.flagBF=source.nearRedline;
    out.flagC0=source.groundContact;out.lean=source.lean;
}
bool NativeDrivingCamera::PrimaryBlendActive() const {
    return state_->driveBlend > 0.001f; // CDActionDrive 472BE6
}
float NativeDrivingCamera::AdvanceSimulationTimeScale(float cameraSeconds) {
    // The replacement drive camera releases its initial pulse (472B6E).
    // The director publishes the target for the following simulation tasks.
    if(state_->pursuit.CarriedDriveBlendDuration()<=0) {
        if(state_->driveBlend>0.0f)state_->driveBlend-=cameraSeconds/2.0f;
        else state_->driveBlend=0.0f;
    }
    // CDActionDrive 472BE6 publishes the primary view's simulation scale.
    const float scale=(1.0f-state_->driveBlend)*0.75f+0.25f;
    return scale>0.9f ? 1.0f : scale;
}
bool NativeDrivingCamera::RequestPursuitCamera(const NativePursuitCameraAdmission& input,
        void* context,void(*postMomentEndAndSound)(void*)) {
    auto gate=input;
    gate.playerOwner=gate.playerOwner&&state_->loaded;
    gate.secondaryBlendActive=state_->secondaryBlend>.001f;
    return state_->pursuit.Request(gate,context,postMomentEndAndSound);
}
void NativeDrivingCamera::AdvancePursuitDirector(float seconds,bool gameBreaker,bool driveActive) {
    auto& state=*state_;const bool previous=state.pursuit.TrackSelected();
    state.pursuit.Advance(seconds,false);
    if(driveActive&&!state.pursuit.TrackSelected()) {
        math::WithPrecision([&]<class Real>() {
            const auto r=[](math::Calculation value){return math::RoundCalculation<Real>(value);};
            const auto value=gameBreaker?r(r(math::Calculation(seconds)*4.f)+state.secondaryBlend):
                r(math::Calculation(state.secondaryBlend)-seconds);
            state.secondaryBlend=gameBreaker?(value<1?math::StoreCalculation32(value):1.f):
                (value>0?math::StoreCalculation32(value):0.f);
            const float carried=state.pursuit.CarriedDriveBlendDuration();
            if(carried>0) {
                // Drive table895150.slot18 ->481200 sets field70 and the
                // real blend duration. CDActionDrive472B6E performs this rise.
                state.driveBlend=state.driveBlend<1?math::StoreCalculation32(
                    r(r(r(math::Calculation(seconds)/carried)*4.f)+state.driveBlend)):1.f;
                const auto scale=r(r((1.f-math::Calculation(state.driveBlend))*.75f)+.25f);
                state.frame.projectionCC=scale>.9f?1.f:math::StoreCalculation32(scale);
            }
        });
    }
    if(!previous&&state.pursuit.TrackSelected()) {
        state.driveBlend=0;state.secondaryBlend=0;state.frame.projectionCC=1;
    }
    if(previous&&!state.pursuit.TrackSelected()) {
        state.EndPursuitFrame();ReturnFromScene();
    }
}
void NativeDrivingCamera::SuspendPursuitCamera() {
    if(state_->pursuit.HudHidden())state_->EndPursuitFrame();
    state_->pursuit.Suspend();
}
bool NativeDrivingCamera::PursuitCameraActive()const{return state_->pursuit.TrackSelected();}
bool NativeDrivingCamera::PursuitCameraHudHidden()const{return state_->pursuit.HudHidden();}
unsigned NativeDrivingCamera::PursuitMoverKind()const{return state_->pursuit.HudHidden()?7u:0u;}
bool NativeDrivingCamera::UpdatePursuitCamera(float seconds,const float body[16],
        const car::NativeDrivingVehicle& player,const ai::NativePolicePopulation& police,
        unsigned width,unsigned height,const world::WorldQueryScene& collision) {
    auto& state=*state_;
    if(!state.pursuit.Update(seconds,state.frame,body,player,police,collision,
                             state.publishedMode))return false;
    const auto& raw=*state.pursuit.RawFrame();
    constexpr float physicsToCamera[]{0,-1,0,0,0,0,1,0,1,0,0,0,0,0,0,1};
    float matrix[16];math::MultiplyMatricesBuffered(physicsToCamera,
        reinterpret_cast<const float*>(raw.unknown00),matrix);
    if(state.lastSceneCut!=7)state.frame.resetHistory=1;
    state.lastSceneCut=7;state.sceneCamera=true;state.trackCameraScene=true;
    state.frame.focusDistance=raw.focusDistance;state.frame.projectionAngle=raw.projectionAngle;
    state.frame.projectionBC=raw.projectionBC;state.frame.projectionC0=raw.projectionC0;
    state.frame.projectionCC=raw.projectionCC;
    state.frame.unknownB4=raw.unknownB4;state.frame.unknownB8=raw.unknownB8;
    const volatile unsigned step=std::bit_cast<unsigned>(seconds);
    // The internal mover publishes only its original-coordinate buffer.
    // This is the single publication into the live physical frame this tick.
    PublishCameraFrame(state.frame,matrix,step,state.publication);
    std::memcpy(state.eyePosition.data(),state.frame.unknown00+0x40,12);
    render::SceneView scene{};scene.index=1;scene.camera=&state.frame;
    render::ViewProjectionPrefix projection{};
    render::ProjectionConfiguration config;config.extractFrustum=false;config.farOverride=10000;
    render::ViewProjection::Configure(projection,scene,config,
        {ConfiguredGraphicsProfile()==GraphicsProfile::Xbox360,
        int(width),int(height),int(width),int(height),int(width),int(height)});
    state.projectionScale=scene.projectionScale;
    std::memcpy(state.view.data(),&projection.view,64);
    std::memcpy(state.viewProjection.data(),&projection.viewProjection,64);
    return true;
}
void NativeDrivingCamera::Update(float seconds,const float body[16],const float velocity[3],unsigned width,unsigned height,const world::WorldQueryScene* collision) {
    auto& state=*state_;
    if(!state.loaded || !width || !height) return;
    state.sceneCamera=false;state.trackCameraScene=false;
    state.frame.projectionCC=AdvanceSimulationTimeScale(seconds);
    state.publishedMode=state.mode;
    // CubicCameraMover's 47D3C0 frame step publishes the distance from the
    // preceding eye to the current anchor before refreshing its receivers.
    // PublishCameraFrame uses it to reconstruct the focus point at +0x60.
    float previousEye[3];
    std::memcpy(previousEye,state.frame.unknown00+0x40,sizeof previousEye);
    state.frame.focusDistance=math::StoreCalculation32(math::Distance3(previousEye,body+12));
    // CDActionDrive constructs its cubic mover with tag1 (481BD0).
    // 47D746..47D7C6 clears these DOF inputs for that owner in every POV.
    // Scene/NIS camera publications use the separate PublishSceneCamera path.
    state.frame.unknownB4=0;
    state.frame.unknownB8=0;
    const auto& setting=state.settings[state.mode];
    const float speed=std::sqrt(velocity[0]*velocity[0]+velocity[1]*velocity[1]+velocity[2]*velocity[2]);
    state.shakeSource.speed=speed;
    state.shakeSource.forward={body[10],-body[8],body[9]};
    CameraPoseBlock tuning{};SampleNativeDrivingCameraTuning(state.mode,speed,tuning);
    const bool mounted=state.mode<2;
    float eyeLocal[]{setting.distance,setting.lateral,setting.height};
    ScaleNativeDrivingCameraBasis(speed,state.speedRange,eyeLocal);
    const unsigned short turn=static_cast<unsigned short>(int(setting.pitch*65536.f)/360);
    const float sine=math::StoreCalculation32(math::SineOfPackedAngle(turn));
    float lookLocal[]{mounted?eyeLocal[0]+1.f:0.f,0.f,0.f};
    math::WithPrecision([&]<class Real>() {
        const auto r=[](math::Calculation value){return math::RoundCalculation<Real>(value);};
        const auto tangent=r(math::Calculation(sine)/math::CosineOfPackedAngle(turn));
        lookLocal[2]=math::StoreCalculation32(mounted?r(math::Calculation(eyeLocal[2])-tangent):
            r(r(tangent*eyeLocal[0])+eyeLocal[2]));
    });
    const unsigned worldTicks=static_cast<unsigned>(copy::publishedWorldClockTicks);
    const float incoming[]{velocity[2],-velocity[0],velocity[1]};
    const float axis[]{body[10],-body[8],body[9]};
    const float position[]{body[14],-body[12],body[13]};
    static constexpr float knots[]{8,0,13,1};
    const math::KeyedFloatTableView graph{knots,2};
    if(state.reset)state.aimRequestStamp=worldTicks-8000u;
    if(state.returningFromScene && !mounted) {
        // 481BD0 samples the construction durations at zero, refreshes the
        // new anchor, then seeds the receivers from the outgoing view.
        CameraPoseBlock initial{};SampleNativeDrivingCameraTuning(state.mode,0,initial);
        const volatile CameraMotionTag tag=1;
        const volatile unsigned eyeDuration=std::bit_cast<unsigned>(initial.primaryRow[0]);
        const volatile unsigned lookDuration=std::bit_cast<unsigned>(initial.primaryRow[1]);
        const volatile unsigned lensDuration=std::bit_cast<unsigned>(initial.primaryRow[2]);
        state.eye.InitializeUniform(tag,eyeDuration);
        state.look.InitializeUniform(tag,lookDuration);
        state.lens.Initialize(tag,lensDuration);
        state.up.InitializeXYZ(tag,initial.vectors[9].xyz);
        state.aim.InitializeXYZ(tag,initial.vectors[9].xyz);
        float direction[3],placement[16];
        BlendLinkedAim(direction,incoming,axis,speed,graph,worldTicks,state.aimRequestStamp);
        state.aim.PublishTargetVector(direction);state.aim.Rewind();
        BuildLinkedAimTransform(placement,direction,position);
        const float initialUp[]{0,0,1};
        state.up.PublishTargetVector(initialUp);state.eye.PublishTargetVector(eyeLocal);
        state.look.PublishTargetVector(lookLocal);
        const unsigned lens=std::bit_cast<unsigned>(float(setting.lens));
        state.lens.PublishTargetValue(lens);

        // The native renderer stores view history in physics axes. The
        // director constructor reads the same four vectors in camera axes.
        CameraFrame previous=state.frame;
        auto* const history=reinterpret_cast<unsigned char*>(&previous);
        for(unsigned offset:{0x40u,0x60u,0x200u,0x220u}) {
            float v[3];std::memcpy(v,history+offset,sizeof v);
            const float cameraVector[]{v[2],-v[0],v[1]};
            std::memcpy(history+offset,cameraVector,sizeof cameraVector);
        }
        if(SeedDrivingCameraFromView(previous,placement,incoming,state.eye,state.look,state.lens))
            state.accelerationHold=1.f;
        else {
            state.eye.Rewind();state.look.Rewind();state.up.Rewind();state.lens.Rewind();
        }
        state.reset=false;state.flushOnPublish=false;
        state.previousSpeed=speed;
        std::copy_n(body+12,3,state.previousAnchor.begin());
    }
    state.returningFromScene=false;
    if(state.shakeSource.flagC0)state.aimRequestStamp=worldTicks;
    // FeedCubics 47D628 advances the previous targets before 47CF00
    // publishes this frame's requests and constructs the receiver transform.
    const unsigned step=std::bit_cast<unsigned>(seconds);
    state.up.SetValueWord(std::bit_cast<unsigned>(tuning.primaryRow[3]));
    state.eye.SetValueWord(std::bit_cast<unsigned>(tuning.primaryRow[0]));
    state.look.SetValueWord(std::bit_cast<unsigned>(tuning.primaryRow[1]));
    state.lens.valueWord=std::bit_cast<unsigned>(tuning.primaryRow[2]);
    for(unsigned i=0;i<3;++i) {
        const float duration=math::StoreCalculation32(
            math::Calculation(tuning.vectors[9].xyz[i])+state.shakeSource.lean);
        state.aim.axis[i].valueWord=std::bit_cast<unsigned>(duration);
    }
    math::tCubic3D_Update(&state.up,seconds,0,0);
    math::tCubic1D_Update(&state.lens,seconds,0,0);
    math::tCubic3D_Update(&state.eye,seconds,0,0);
    math::tCubic3D_Update(&state.look,seconds,0,0);
    math::tCubic3D_Update(&state.aim,seconds,0,0);
    float mount[16],aimTransform[16],cameraUp[]{0.f,0.f,1.f};
    if(mounted) {
        const float forward[]{body[10],-body[8],body[9]};
        state.aim.PublishTargetVector(forward);
        state.aim.Rewind();
        math::PermuteMatrixAxes(mount,body);
        std::copy_n(mount+8,3,cameraUp);
        if(cameraUp[2]<0)for(unsigned i=4;i<12;++i)mount[i]=-mount[i];
    } else {
        float target[3];
        BlendLinkedAim(target,incoming,axis,speed,graph,worldTicks,state.aimRequestStamp);
        float aimed[3];
        PublishReceiver(state.aim,target,state.reset||state.flushOnPublish,aimed);
        BuildLinkedAimTransform(aimTransform,aimed,position);
    }
    float carried[3]{},upTarget[]{0.f,0.f,1.f};
    math::WithPrecision([&]<class Real>() {
        using math::Calculation;
        const auto r=[](Calculation value){return math::RoundCalculation<Real>(value);};
        const auto f=[&](Calculation value){return math::StoreCalculation32(r(value));};
        // CameraAnchor::UpdateRange468FA0 differentiates scalar speed,
        // rejects teleports above 300 m/s, then rotates {rate,0,0} by
        // the anchor basis. Its +40 cells are world-space acceleration.
        float rate=0;
        if(!state.reset&&seconds>0) {
            const auto inverse=r(Calculation(1)/seconds);
            const float travelled=math::StoreCalculation32(math::Distance3(state.previousAnchor.data(),body+12));
            if(r(Calculation(travelled)*inverse)<=300)
                rate=f(r(Calculation(speed)-state.previousSpeed)*inverse);
        }
        state.previousSpeed=speed;
        std::copy_n(body+12,3,state.previousAnchor.begin());
        // CameraAccelCurve47CDD0 samples 8EDE54 before multiplying by 30.
        static constexpr float keys[]{-1.f,-.1f,0.f,.1f,1.f};
        CubicCameraSampleTable table{5,-30,30,std::bit_cast<float>(0x3d888889u),keys};
        if(state.accelerationHold>0)state.accelerationHold=f(Calculation(state.accelerationHold)-seconds);
        float sample[3],sourceAcceleration[3];
        for(unsigned i=0;i<3;++i) {
            float value;
            sourceAcceleration[i]=f(Calculation(rate)*body[8+i]);
            CameraSampleArguments args{&value,sourceAcceleration[i]};
            table.SampleScalar(args);
            sample[i]=state.accelerationHold>0?0.f:f(Calculation(value)*30);
        }
        state.shakeSource.acceleration={sourceAcceleration[2],-sourceAcceleration[0],sourceAcceleration[1]};
        // PushAcceleration478B70: the original construction uses five
        // samples, a rounded running sum and the current fill count.
        auto& outgoing=state.accelerationSamples[state.accelerationCursor];
        if(state.accelerationCount<state.accelerationSamples.size())++state.accelerationCount;
        float averaged[3];
        const auto inverse=r(Calculation(1)/state.accelerationCount);
        for(unsigned i=0;i<3;++i) {
            state.accelerationSum[i]=f(Calculation(state.accelerationSum[i])-outgoing[i]);
            state.accelerationSum[i]=f(Calculation(sample[i])+state.accelerationSum[i]);
            outgoing[i]=sample[i];
            averaged[i]=f(inverse*state.accelerationSum[i]);
        }
        state.accelerationCursor=(state.accelerationCursor+1)%state.accelerationSamples.size();
        // 47CF00 carries world acceleration through the complete inverse
        // receiver frame, including its vertical aim and unnormalised crosses.
        float inverseTransform[16];
        InvertRigidTransform_6bde60(inverseTransform,mounted?mount:aimTransform);
        float local[]{averaged[2],-averaged[0],averaged[1],0.f};
        if(setting.useAcceleration) {
            for(unsigned i=0;i<3;++i) {
                const float component=f(Calculation(local[i])*tuning.vectors[0].xyz[i]);
                upTarget[i]=i==2?f(Calculation(component)+1):component;
            }
            math::ClampVectorBetween(upTarget,tuning.vectors[1].xyz,tuning.vectors[2].xyz);
        }
        math::eMulVector(local,inverseTransform,local);
        std::copy_n(local,3,carried);
    });
    const float sign=state.lookBack?-1.f:1.f;
    // 47CF00 applies the sampled pose's displacement scales and limits
    // before submitting eye/look targets to their existing cubic receivers.
    math::WithPrecision([&]<class Real>() {
        const auto r=[](math::Calculation value){return math::RoundCalculation<Real>(value);};
        for(unsigned axis=0;axis<3;++axis) {
            const auto displacement=[&](unsigned scale) {
                const auto product=r(math::Calculation(carried[axis])*tuning.vectors[scale].xyz[axis]);
                return std::clamp(math::StoreCalculation32(product),
                    tuning.vectors[scale+1].xyz[axis],tuning.vectors[scale+2].xyz[axis]);
            };
            float eyeDisplacement=displacement(3);
            if(axis==0&&state.mode>=2&&!state.lookBack&&eyeLocal[0]<0&&eyeDisplacement>0)eyeDisplacement=0;
            eyeLocal[axis]=math::StoreCalculation32(r(math::Calculation(eyeDisplacement)+eyeLocal[axis]));
            lookLocal[axis]=math::StoreCalculation32(r(math::Calculation(displacement(6))+lookLocal[axis]));
        }
    });
    float eyeOffset[3],lookOffset[3];
    const bool rewind=state.reset||state.flushOnPublish||mounted;
    PublishReceiver(state.eye,eyeLocal,rewind,eyeOffset);
    PublishReceiver(state.look,lookLocal,rewind,lookOffset);
    math::NormaliseThree(upTarget,upTarget);
    float sampledUp[3];
    PublishReceiver(state.up,upTarget,rewind,sampledUp);
    if(!mounted) {
        cameraUp[0]=sampledUp[0];
        cameraUp[1]=sampledUp[1];
    }
    float cameraEye[4],cameraLook[4];
    for(unsigned i=0;i<2;++i) {
        eyeOffset[i]*=sign;
        lookOffset[i]*=sign;
    }
    const float* const receiverTransform=mounted?mount:aimTransform;
    math::eMulVector3(cameraEye,receiverTransform,eyeOffset);
    math::eMulVector3(cameraLook,receiverTransform,lookOffset);
    // CubicCameraMover reconstructs the eye relative to the look point before BuildLookAt.
    math::WithPrecision([&]<class Real>() {
        const auto r=[](math::Calculation value){return math::RoundCalculation<Real>(value);};
        const auto dx=r(math::Calculation(cameraEye[0])-cameraLook[0]);
        const float dy=math::StoreCalculation32(r(math::Calculation(cameraEye[1])-cameraLook[1]));
        const float dz=math::StoreCalculation32(r(math::Calculation(cameraEye[2])-cameraLook[2]));
        cameraEye[0]=math::StoreCalculation32(r(dx+cameraLook[0]));
        cameraEye[1]=math::StoreCalculation32(r(math::Calculation(dy)+cameraLook[1]));
        cameraEye[2]=math::StoreCalculation32(r(math::Calculation(dz)+cameraLook[2]));
    });
    state.eyePosition={-cameraEye[1],cameraEye[2],cameraEye[0]};
    float cameraFrame[16];
    math::BuildLookAtMatrix(cameraFrame,cameraEye,cameraLook,cameraUp);
    // PublishRoll 47CF00 reads the packed NOS offset installed at 884F30.
    const auto targetLens=static_cast<unsigned short>(setting.lens+
        (!mounted&&state.shakeSource.flagBC&&speed>0?0x0666u:0u));
    const unsigned lensWord=std::bit_cast<unsigned>(static_cast<float>(targetLens));
    state.lens.PublishTargetValue(lensWord);
    if(rewind)state.lens.Rewind();
    const float currentLens=std::bit_cast<float>(unsigned(state.lens.currentValueWord));
    const auto projectionAngle=CubicCameraProjectionAngle(
        static_cast<unsigned short>(math::IntegerConversion::ToInt32(currentLens)));
    state.frame.projectionAngle=projectionAngle;
    // PublishFrame47DCA5: impact precedes the prepared oscillator banks,
    // then any outside-camera placement query. Never normalize this basis.
    ApplyNativeDrivingImpact(cameraFrame,1,state.simulationTimeScale);
    PrepareNativeDrivingShake(state.frame,state.shakeSource,1,1,state.mode>=2&&state.mode<=6);
    ApplyNativeDrivingShake(cameraFrame,state.frame,copy::publishedWorldClockTicks);
    if(collision && state.mode>=2) {
        const float anchor[]{body[14],-body[12],body[13]};
        const volatile unsigned short lens=projectionAngle;
        EyePlacementArguments placement{cameraFrame,anchor};
        PlaceCameraEyeInResidentScene(state.sweepHistory,lens,*collision,state.inTunnel,placement);
    }
    constexpr float physicsToCamera[]{0,-1,0,0, 0,0,1,0, 1,0,0,0, 0,0,0,1};
    float frame[16];
    math::MultiplyMatricesBuffered(physicsToCamera,cameraFrame,frame);
    state.frame.projectionBC=.5f;state.frame.projectionC0=10000;
    // The original construction seeds a placed frame before its first update.
    // A fresh native camera has no preceding world-space eye yet.
    if(state.reset)
        state.frame.focusDistance=math::StoreCalculation32(math::Distance3(state.eyePosition.data(),body+12));
    // RewindReceivers publishes725550 when the selected POV is consumed.
    if(state.flushOnPublish){render::AccumulationBuffer::RequestFlush();state.flushOnPublish=false;}
    PublishCameraFrame(state.frame,frame,step,state.publication);
    std::memcpy(state.eyePosition.data(),state.frame.unknown00+0x40,12);
    render::SceneView scene{};scene.index=1;scene.camera=&state.frame;
    render::ViewProjectionPrefix projection{};
    render::ProjectionConfiguration config;config.extractFrustum=false;config.farOverride=10000;
    render::ViewProjection::Configure(projection,scene,config,
        {ConfiguredGraphicsProfile()==GraphicsProfile::Xbox360,
         int(width),int(height),int(width),int(height),int(width),int(height)});
    state.projectionScale=scene.projectionScale;
    std::memcpy(state.view.data(),&projection.view,64);
    std::memcpy(state.viewProjection.data(),&projection.viewProjection,64);
    state.reset=false;
}
void NativeDrivingCamera::PublishSceneCamera(const nis::NativeActivityCameraFrame& frame,
                                            float seconds,unsigned width,unsigned height) {
    auto& state=*state_;
    float view[16],matrix[16];
    if(frame.hasAuthoredView)std::copy_n(frame.authoredView.data(),16,view);
    else{
        const float up[]{0,0,1};
        math::BuildLookAtMatrix(view,frame.eye,frame.look,up);
        const auto roll=math::WithPrecision([&]<class Real>() {
            return math::IntegerConversion::ToInt32(math::RoundCalculation<Real>(
                math::Calculation(frame.roll)*65536.f));
        });
        math::eRotateZ(view,view,unsigned(roll));
    }
    constexpr float physicsToCamera[]{0,-1,0,0,0,0,1,0,1,0,0,0,0,0,0,1};
    math::MultiplyMatricesBuffered(physicsToCamera,view,matrix);
    if(frame.accumulationReset)render::AccumulationBuffer::RequestFlush();
    if(state.lastSceneCut!=frame.cut)state.frame.resetHistory=1;
    state.lastSceneCut=frame.cut;
    state.frame.projectionAngle=frame.fieldOfView;
    state.frame.focusDistance=math::StoreCalculation32(math::Distance3(frame.eye,frame.look));
    state.frame.projectionCC=frame.timeScale;
    state.frame.projectionBC=.5f;
    state.frame.projectionC0=10000;
    const volatile unsigned step=std::bit_cast<unsigned>(math::StoreCalculation32(
        math::Calculation(seconds)*frame.stepScale));
    PublishCameraFrame(state.frame,matrix,step,state.publication);
    std::memcpy(state.eyePosition.data(),state.frame.unknown00+0x40,12);
    render::SceneView scene{};
    scene.index=1;
    scene.camera=&state.frame;
    render::ViewProjectionPrefix projection{};
    render::ProjectionConfiguration config;
    config.extractFrustum=false;
    config.farOverride=10000;
    render::ViewProjection::Configure(projection,scene,config,
        {ConfiguredGraphicsProfile()==GraphicsProfile::Xbox360,
         int(width),int(height),int(width),int(height),int(width),int(height)});
    state.projectionScale=scene.projectionScale;
    std::memcpy(state.view.data(),&projection.view,64);
    std::memcpy(state.viewProjection.data(),&projection.viewProjection,64);
    state.sceneCamera=true;state.trackCameraScene=false;
}
const std::array<float,16>& NativeDrivingCamera::View() const{return state_->view;}
const std::array<float,16>& NativeDrivingCamera::ViewProjection() const{return state_->viewProjection;}
const std::array<float,3>& NativeDrivingCamera::Eye() const{return state_->eyePosition;}
float NativeDrivingCamera::ProjectionScale() const{return state_->projectionScale;}
const CameraFrame& NativeDrivingCamera::Frame() const{return state_->frame;}
bool NativeDrivingCamera::RenderCar() const {
    // RenderCarPov46AFD0 hides the hood model while looking back.
    return state_->sceneCamera||state_->mode>=2||(state_->mode==1&&!state_->lookBack);
}
unsigned NativeDrivingCamera::Mode() const{return state_->mode;}
unsigned NativeDrivingCamera::AudioTargetPointOfView() const {
    // TunerCar4B9FE0 queries slot4 of the actual first mover. NIS uses
    // DefaultMoverSlot4 (null ->7); Track475150 returns its target anchor.
    if (state_->sceneCamera)
        return state_->trackCameraScene ? state_->pursuit.TargetPointOfView() : 7;
    return state_->publishedMode;
}
}
