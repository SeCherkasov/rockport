#include "game/camera/controllers/native_pursuit_camera.h"
#include "game/camera/controllers/camera_curve_transform.h"
#include "game/camera/movers/track_camera_start.h"
#include "game/camera/movers/track_camera_runtime.h"
#include "game/ai/pursuit/native_police_population.h"
#include "core/hash.h"
#include "game/math/matrices/matrix.h"
#include "game/math/precision_arithmetic.h"
#include <bit>
#include <cstring>
#include <vector>

namespace nfs::camera {
namespace {
constexpr float physicsToScene[]{0,-1,0,0,0,0,1,0,1,0,0,0,0,0,0,1};
constexpr float sceneToPhysics[]{0,0,1,0,-1,0,0,0,0,1,0,0,0,0,0,1};
}
struct NativePursuitCamera::State {
    float countdown=0;
    unsigned carriedWord=0;
    bool selected=false,held=false;
    struct Runner {
        struct Candidate {unsigned index;const car::NativeDrivingVehicle* target;};
        struct Services final:TrackCameraCandidateServices {
            Runner& owner;
            explicit Services(Runner& value):owner(value){}
            Candidate& Entry(void* value){return *static_cast<Candidate*>(value);}
            bool Active(void* value)override{return Entry(value).index<owner.police.Count();}
            unsigned Kind(void*)override{return HashString("CAR");}
            void* Interface(void* value)override{return value;}
            void* Record(void* value)override{return value;}
            bool RecordEnabled(void* value)override{return Entry(value).target!=nullptr;}
            void* RecordOwner(void* value)override{return const_cast<car::NativeDrivingVehicle*>(Entry(value).target);}
            // The native registry bridge compares the actual target object.
            // Key1 labels this owned director only after that pointer match;
            // it is not a truncation of a64-bit pointer or a copied retail ID.
            int OwnerId(void* value)override{return value==&owner.player?1:0;}
            bool Part(void* value,void*& out)override{out=value;return true;}
            bool PartActive(void* value)override{return owner.police.IsPursuing(Entry(value).index);}
            math::Calculation PartRate(void* value)override{return owner.police.SirenLevel(Entry(value).index);}
            const float* Position(void* value)override{return owner.police.State(Entry(value).index).body.data()+12;}
        } services;
        State& owner;
        const ai::NativePolicePopulation& police;
        const car::NativeDrivingVehicle& player;
        const world::WorldQueryScene& scene;
        std::vector<Candidate> entries;
        std::vector<void*> pointers;
        void* emptyCandidate=nullptr;
        void* const volatile* candidateData=nullptr;
        int candidateCount=0;
        volatile unsigned kind=HashString("CAR"); //8873F0 hashes897D2C="CAR".
        unsigned zero=0,published=0;
        volatile unsigned char started=0;
        FramePublicationEnvironment publication{zero,zero,zero,published,nullptr};
        TrackCameraNearestContext nearest{candidateData,candidateCount,kind,services,scene};
        TrackCameraStartRuntime startRuntime{started,this,
            [](void*){},
            [](void* context,unsigned key)->float*{
                auto& self=*static_cast<Runner*>(context);
                return key==self.anchorId?&self.owner.countdown:nullptr;
            },nearest,publication};
        TrackCameraRuntime updateRuntime{this,
            [](void* context){return static_cast<Runner*>(context)->owner.held;},publication};
        CameraFrame raw{};
        TrackCameraMover mover{};
        std::array<float,16> targetMatrix{};
        volatile unsigned anchorId=1;
        volatile unsigned targetPointOfView=0;
        TrackCameraTargetView target{targetMatrix.data()+12,targetMatrix.data(),&anchorId,
                                    &targetPointOfView};
        Runner(State& state,const ai::NativePolicePopulation& population,
               const car::NativeDrivingVehicle& subject,const world::WorldQueryScene& collision)
            :services(*this),owner(state),police(population),player(subject),scene(collision) {
            CameraFrame::Initialize(&raw);
            for(auto* channel:{&mover.eye,&mover.aim,&mover.lens}) {
                reinterpret_cast<CameraCurveTransform*>(channel)->InitializeBasis();
                channel->phase=0;
            }
            mover.renderer=&raw;mover.target=&target;
            mover.kind=7;mover.active=1;
            mover.trackRate=std::bit_cast<unsigned>(1.f);mover.trackMode=1;
            mover.enabled=1;mover.publishRoll=0;
        }
        ~Runner(){ClearTrackCameraStartRuntime(startRuntime);ClearTrackCameraRuntime(updateRuntime);}
        void RefreshTarget(const float body[16], unsigned pointOfView) {
            targetPointOfView=pointOfView;
            float intermediate[16];
            math::MultiplyMatricesBuffered(sceneToPhysics,body,intermediate);
            math::MultiplyMatricesBuffered(intermediate,physicsToScene,targetMatrix.data());
        }
        void Seed(const CameraFrame& drive) {
            entries.clear();pointers.clear();entries.reserve(police.Count());
            for(unsigned index=0;index<police.Count();++index)
                entries.push_back({index,police.PursuitTarget(index)});
            for(auto& entry:entries)pointers.push_back(&entry);
            candidateData=pointers.empty()?&emptyCandidate:pointers.data();candidateCount=int(pointers.size());
            raw.focusDistance=drive.focusDistance;raw.projectionAngle=drive.projectionAngle;
            raw.projectionBC=drive.projectionBC;raw.projectionC0=drive.projectionC0;
            raw.projectionCC=drive.projectionCC;
            float originalView[16];
            math::MultiplyMatricesBuffered(sceneToPhysics,
                reinterpret_cast<const float*>(drive.unknown00),originalView);
            const volatile unsigned step=0;
            PublishCameraFrame(raw,originalView,step,publication);
            SetTrackCameraStartRuntime(startRuntime);SetTrackCameraRuntime(updateRuntime);
            mover.StartTrack();
        }
        void Update(float seconds) {
            SetTrackCameraStartRuntime(startRuntime);SetTrackCameraRuntime(updateRuntime);
            const volatile unsigned step=std::bit_cast<unsigned>(seconds);
            mover.UpdateArgument(step);
        }
    };
    std::unique_ptr<Runner> runner;
};
NativePursuitCamera::NativePursuitCamera():state_(std::make_unique<State>()){}
NativePursuitCamera::~NativePursuitCamera()=default;
bool NativePursuitCamera::Request(const NativePursuitCameraAdmission& gate,
        void* context,void(*postMomentEndAndSound)(void*)) {
    auto& state=*state_;
    if(gate.iceActive||!gate.momentsAllowed||gate.cinematicActive)return false;
    if(gate.raceParameters&&(gate.pursuitRace||gate.raceClock<1.f))return false;
    if(gate.dragster||!gate.playerOwner||gate.secondaryBlendActive)return false;
    if(!(state.countdown<=0))return false;
    postMomentEndAndSound(context);
    state.countdown=2.5f;state.carriedWord=0x3f000000;
    return true;
}
void NativePursuitCamera::Advance(float seconds,bool frontendHeld) {
    auto& state=*state_;state.held=frontendHeld;
    if(!frontendHeld&&state.countdown>0)
        state.countdown=math::WithPrecision([&]<class Real>(){
            return math::StoreCalculation32(math::RoundCalculation<Real>(math::Calculation(state.countdown)-seconds));
        });
    if(state.countdown<0){state.countdown=0;state.carriedWord=0;state.selected=false;state.runner.reset();}
    if(state.countdown>0&&state.countdown<2){state.selected=true;state.carriedWord=0;}
}
bool NativePursuitCamera::TrackSelected()const{return state_->selected;}
bool NativePursuitCamera::HudHidden()const{return state_->runner&&state_->runner->started;}
float NativePursuitCamera::CarriedDriveBlendDuration()const{return state_->selected?0:std::bit_cast<float>(state_->carriedWord);}
void NativePursuitCamera::Suspend(){state_->runner.reset();}
bool NativePursuitCamera::Update(float seconds,const CameraFrame& drive,
        const float body[16],const car::NativeDrivingVehicle& player,
        const ai::NativePolicePopulation& police,const world::WorldQueryScene& scene,
        unsigned targetPointOfView) {
    auto& state=*state_;if(!state.selected)return false;
    if(!state.runner) {
        state.runner=std::make_unique<State::Runner>(state,police,player,scene);
        state.runner->RefreshTarget(body,targetPointOfView);state.runner->Seed(drive);
    }
    state.runner->RefreshTarget(body,targetPointOfView);state.runner->Update(seconds);
    return true;
}
const CameraFrame* NativePursuitCamera::RawFrame()const{return state_->runner?&state_->runner->raw:nullptr;}
unsigned NativePursuitCamera::TargetPointOfView() const {
    if (!state_->runner) return 7;
    const auto* target=static_cast<const TrackCameraTargetView*>(state_->runner->mover.target);
    return target && target->pointOfView ? *target->pointOfView : 7;
}
}
