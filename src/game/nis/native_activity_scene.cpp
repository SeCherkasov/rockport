#include "game/nis/native_activity_scene.h"
#include "game/nis/native_ice_follow.h"
#include "game/nis/native_ice_view.h"
#include "game/nis/native_ice_shake.h"
#include "game/camera/controllers/camera_track_connectivity.h"
#include "game/anim/skeleton/skeleton_pose.h"
#include "game/world/render/matrix_multiply.h"
#include "game/anim/character_entity/character_entity_ground_clearance.h"
#include "game/nis/native_activity_resources.h"
#include "game/nis/activity_playback.h"
#include "game/anim/banks/native_animation_bank.h"
#include "game/anim/controllers/character_controller.h"
#include "game/camera/controllers/camera_cut_track.h"
#include "game/camera/controllers/camera_track_node.h"
#include "game/camera/controllers/camera_track_point.h"
#include "game/camera/controllers/camera_collision.h"
#include "game/math/legacy/best_aligned_link.h"
#include "game/math/geometry/native_legacy_geometry.h"
#include "game/math/quaternions/quaternion_math.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/math/scalar/tableangle.h"
#include "game/string/string.h"
#include "game/time/published_clock_ticks.h"
#include "game/sim/clock.h"
#include "platform/game_directory.h"
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstring>
#include <fstream>
#include <sstream>
#include <new>
#include <utility>

namespace nfs::math {void* eMulVector3(void*,const void*,const void*);}

namespace nfs::nis {
namespace {
using Bytes=std::span<const std::uint8_t>;
unsigned Word(Bytes b,std::size_t p){unsigned v;std::memcpy(&v,b.data()+p,4);return v;}
unsigned Half(Bytes b,std::size_t p){unsigned short v;std::memcpy(&v,b.data()+p,2);return v;}
float Number(Bytes b,std::size_t p){return std::bit_cast<float>(Word(b,p));}
bool Fail(std::string& e,const char* m){e=m;return false;}
// Start6F51F0's code guards, rather than a replacement scene catalogue.
bool RequiresRetailSkipFlag(std::string_view name){
    const std::string sceneName(name);
    const auto begins=[&](std::string_view prefix){
        return name.size()>=prefix.size() &&
            str::CompareNoCaseN(sceneName.c_str(),prefix.data(),int(prefix.size()))==0;
    };
    return begins("IntroNisBL")||begins("IntroNisDD")||begins("IntroNis10")||begins("EndingNIS");
}
void TransformCameraPoint(float* point,const float* matrix){
    // Vec3Transform publishes XYZW. The camera frame owns only XYZ; its
    // next cells belong to look/roll and must survive the point transform.
    float transformed[4];
    math::eMulVector3(transformed,matrix,point);
    std::copy_n(transformed,3,point);
}
template<class F>bool Visit(Bytes b,F&& f,std::string& e){
    for(std::size_t p=0;p<b.size();){if(b.size()-p<8||Word(b,p+4)>b.size()-p-8)return Fail(e,"invalid NIS ICE chunk run");
        unsigned n=Word(b,p+4);if(!f(Word(b,p),b.subspan(p+8,n)))return false;p+=8+n;}
    return true;
}
float Curve(float a,float da,float b,float db,float t,bool cubic){
    return math::WithPrecision([&]<class R>{
        auto round=[](math::Calculation x){return math::RoundCalculation<R>(x);};
        if(!cubic)return math::StoreCalculation32(round(round((math::Calculation(1)-t)*a)+round(math::Calculation(t)*b)));
        const auto delta=round(math::Calculation(b)-a);
        const float p=math::StoreCalculation32(round(round(math::Calculation(db)+da)-round(delta+delta)));
        const float q=math::StoreCalculation32(round(round(round(delta*3)-db)-round(math::Calculation(da)+da)));
        return math::StoreCalculation32(round(round(round(round(round(math::Calculation(t)*p)+q)*t)+da)*t+a));
    });
}
unsigned short Fov(float focal){return static_cast<unsigned short>(unsigned(math::TableAngle(focal,std::bit_cast<float>(0x417f5c2au)))<<1);}
float FovSlope(float focal,float slope){
    return math::WithPrecision([&]<class R>{
        const float moved=math::StoreCalculation32(math::RoundCalculation<R>(math::RoundCalculation<R>(math::Calculation(slope)*.01f)+focal));
        const auto a=static_cast<short>(Fov(focal)),b=static_cast<short>(Fov(moved));
        return math::StoreCalculation32(math::RoundCalculation<R>(math::Calculation(int(b)-int(a))*100.0f));
    });
}
struct Actor {
    std::string name;
    unsigned translate{},rotate{},scale{},bank{};
    anim::CAnimCtrl controller{};
};
}
struct NativeActivityScene::State {
    NativeActivityResources resources;
    std::vector<anim::NativeAnimationBank> banks;
    std::vector<anim::NativeAnimationSkeleton> skeletons;
    struct Character {
        unsigned bank{}, skeleton{}, channel{};
        anim::CAnimCtrl controller{};
        std::vector<float> pose;
        std::vector<std::array<float, 16>> posed;
        std::array<float, 16> authoredTransform{};
        float groundHeight{};
        bool groundKnown{}, groundConfigured{};
    };
    std::vector<Character> characters;
    std::vector<Actor> actors;
    NativeActivitySceneFrame frame;
    std::unique_ptr<std::uint8_t[]> trackStorage;
    camera::CameraCutTrack* track{};
    volatile unsigned char suppress{},loading{};
    volatile float elapsed{};
    // UpdateLoading6F7230 has completed synchronously; OnTask6F58D0 owns admission.
    volatile unsigned state{3},loadingFrames{};
    volatile unsigned char ready{1};
    volatile int finishEnabled{},playbackState{1},mode{4};
    bool playbackStarted{};
    unsigned carsEnabled=1,stopCarsAtEnd=0;
    bool carUpdatePending=false;
    unsigned carUpdateStep=0;
    volatile unsigned char skipRequiresFlag{},limitSkipTime{},skippedEarly{};
    volatile float skipTimeLimit{};
    bool skipped{};
    std::optional<unsigned> pendingFade;
    volatile unsigned time{},previousStep{};
    volatile float startTime{},endTime{};
    volatile unsigned char pendingStart{1},bound{};
    math::Matrix4 initial{},offset{};
    NativeActivityScenePlacement placement;
    bool hasPlacement{};
    unsigned trackChoice{};
    unsigned lastPresentedCut{~0u};
    std::array<float,16> cachedFollow{};
    NativeIceFollow follow,pendingFollow;
    NativeIceShake shake;
    std::array<float,3> sourceAcceleration{};
    float cameraStep{};
    volatile float sweepHistory{},pendingSweepHistory{};
    bool cameraInTunnel=false;
    volatile int flowState{6},heightHold{};
    volatile float referenceHeight{};
    volatile unsigned char directionFlip{};
    anim::PlaybackEntity entities{};
    std::unique_ptr<anim::ScenePlayback> scene;
    std::unique_ptr<ActivityPlayback> activity;
    bool pendingFrame{},finished{};
    bool screenFaded=false;
    bool motionBlurAllowed{};
    bool namedPlayback{},namedStarted{},namedWallClock{};
    float namedStart{},namedProgress{};
    std::uint64_t serial{};
    struct ViewServices final:camera::CameraTrackViewServices {
        State* state{};
        const void* CinematicWorld()override{return state;}
        const void* View(const void*)override{return state;}
        bool Ready(const void*)override{return state->hasPlacement;}
        const float* Matrix(const void*)override{return state->placement.origin.data();}
    } viewServices;
    void AdjustPoint(float* point){
        if(!hasPlacement||!placement.collision)return;
        viewServices.state=this;
        camera::CameraTrackPointEnvironment environment{viewServices,*placement.collision,
            flowState,heightHold,referenceHeight,directionFlip};
        float* const volatile borrowed=point;
        camera::AdjustCameraTrackPoint(environment,borrowed);
    }
    static State& Self(ActivityPlayback& p){return *static_cast<State*>(p.owner);}
    static State& Self(anim::ScenePlayback& p){return *static_cast<State*>(p.owner);}
    static inline const ActivityPlaybackCalls calls{
        [](ActivityPlayback& p)->unsigned char{return Self(p).screenFaded;},
        [](ActivityPlayback&,unsigned n)->void*{return ::operator new(n);},
        [](ActivityPlayback&,void* p,unsigned){::operator delete(p);},
        [](ActivityPlayback& playback,void* allocation,unsigned kind,const char*){
            auto& state=Self(playback);
            if(kind==0) {
                // UpdateActivityPlayback6EA750 -> EFadeScreenOff621E80.
                state.frame.fadeScreenScript=0x0161a918u;
                state.screenFaded=false;
            } else if(kind==4) {
                // Skip6EA960 posts EFadeScreenOn(kind0), separately from
                // ScriptRaceStartup's following FadeScreenOff0161A918.
                state.pendingFade=0x5079c8f8u;
            }
            ::operator delete(allocation);
        },
        [](ActivityPlayback& p){Self(p).playbackState=0;},
        [](ActivityPlayback& p){auto& s=Self(p);s.finished=true;s.playbackState=0;s.carsEnabled=0;},
        [](const char* s){return int(std::strlen(s));}
    };
    void InitializePlayback(){
        entities.next=&entities;entities.previous=&entities;
        // InitPlayback447950(mode0) / SetupCars44EA30 publish properties2/1.
        stopCarsAtEnd=mode==0?1u:0u;carsEnabled=1;
        anim::ScenePlaybackCalls services{
            [](anim::ScenePlayback& s){return s.playbackState==2;},
            [](anim::ScenePlayback& s)->math::Calculation{return s.endTime;},
            [](anim::ScenePlayback& s)->math::Calculation{return std::bit_cast<float>(unsigned(s.elapsedWord));},
            [](anim::ScenePlayback&)->unsigned char{return 1;},
            [](anim::ScenePlayback& p,unsigned key)->const volatile unsigned*{
                auto& s=Self(p);return key==1?&s.carsEnabled:key==2?&s.stopCarsAtEnd:nullptr;},
            [](anim::ScenePlayback& p){Self(p).carsEnabled=0;},nullptr,nullptr,nullptr,
            [](anim::ScenePlayback& p,unsigned step){auto& s=Self(p);s.carUpdatePending=true;s.carUpdateStep=step;}
        };
        scene=std::make_unique<anim::ScenePlayback>(anim::ScenePlayback{this,services,entities,nullptr,0,
            playbackState,time,previousStep,endTime,pendingStart,mode,initial,offset});
        activity=std::make_unique<ActivityPlayback>(ActivityPlayback{this,&calls,suppress,elapsed,loading,nullptr,
            scene.get(),"",state,heightHold,finishEnabled});
    }
    bool LoadShakeNodes(Bytes directory,std::string& error){
        std::vector<unsigned> wanted;
        for(int i=0;i<track->count;++i){const auto* row=track->RecordAt(i);
            unsigned hash;std::memcpy(&hash,reinterpret_cast<const unsigned char*>(row)+12,4);
            if(hash&&std::find(wanted.begin(),wanted.end(),hash)==wanted.end())wanted.push_back(hash);
        }
        if(wanted.empty())return true;
        const auto scan=[&](auto&& self,Bytes bytes)->bool{
            return Visit(bytes,[&](unsigned kind,Bytes payload){
                if(kind==0x3b211u)return shake.AddNodeBlock(payload,wanted,error);
                if(kind>=0x8003b200u&&kind<=0x8003b203u)return self(self,payload);
                return true;
            },error);
        };
        if(!scan(scan,directory))return false;
        for(const auto& chunk:resources.Chunks()){
            if(chunk.kind==0x3b211u){if(!shake.AddNodeBlock(resources.Bytes(chunk),wanted,error))return false;}
            else if(chunk.kind>=0x8003b200u&&chunk.kind<=0x8003b203u)
                if(!scan(scan,resources.Bytes(chunk)))return false;
        }
        return true;
    }
    bool ReadTrack(Bytes directory,unsigned key,std::string& error,
                   unsigned kind=0x8003b200u,std::string_view trackName={}){
        struct Candidate {float duration;unsigned cuts;std::vector<std::uint8_t> rows;};
        std::vector<Candidate> candidates;
        if(!Visit(directory,[&](unsigned id,Bytes group){
            if(id!=kind)return true;
            return Visit(group,[&](unsigned child,Bytes data){
                if(child!=0x3b210u||data.size()<8||Word(data,0)!=key)return true;
                const unsigned count=Word(data,4);std::size_t p=8;
                for(unsigned i=0;i<count;++i){
                    if(data.size()-p<40)return Fail(error,"truncated NIS ICE track");
                    const unsigned cuts=Half(data,p+20);const std::size_t size=40+std::size_t(cuts)*132;
                    if(!cuts||size>data.size()-p)return Fail(error,"invalid NIS ICE cut count");
                    const char* name=reinterpret_cast<const char*>(data.data()+p+23);
                    if(!std::memchr(name,0,17))return Fail(error,"unterminated NIS ICE track name");
                    if(trackName.empty()||str::CompareNoCase(name,std::string(trackName).c_str())==0){
                        const float duration=Number(data,p+16);
                        if(!(duration>0)||!std::isfinite(duration))return Fail(error,"invalid NIS ICE track duration");
                        Candidate candidate{duration,cuts,{data.begin()+p+40,data.begin()+p+size}};
                        float previous=-1;
                        for(unsigned n=0;n<cuts;++n){auto* row=reinterpret_cast<camera::CameraTrackNode*>(candidate.rows.data()+n*132);
                            const float mark=Number(candidate.rows,n*132+16);
                            if(row->eyeKind>3||row->lookKind>3||row->unk_01[0]&1||!std::isfinite(mark)||mark<previous||mark>1)
                                return Fail(error,"unsupported NIS ICE cut space or key");
                            previous=mark;
                        }
                        candidates.push_back(std::move(candidate));
                    }
                    p+=size;
                }
                return true;
            },error);
        },error))return false;
        if(candidates.empty())return Fail(error,"scene has no native ICE tracks");
        if(!trackName.empty()&&candidates.size()!=1)return Fail(error,"named ICE track is ambiguous");
        if(hasPlacement&&candidates.size()>1){
            if(!placement.collision)return Fail(error,"NIS track selection requires resident collision");
            std::vector<math::AlignedCameraLink> links(candidates.size());
            math::AlignedCameraLink sentinel{};sentinel.next=links.data();
            for(unsigned i=0;i<links.size();++i)links[i]={i+1<links.size()?&links[i+1]:&sentinel,
                static_cast<short>(candidates[i].cuts),candidates[i].rows.data()};
            math::AlignedCameraGroup group{key,int(links.size()),sentinel};volatile int count=1;
            viewServices.state=this;
            camera::CameraTrackPointEnvironment adjustment{viewServices,*placement.collision,
                flowState,heightHold,referenceHeight,directionFlip};
            math::AlignedCameraGroups groups{&group,count,adjustment};
            trackChoice=unsigned(math::PickBestAlignedCameraLink(groups,key,placement.origin.data(),placement.followedCar.data()));
        }
        const auto& selected=candidates.at(trackChoice);
        trackStorage=std::make_unique<std::uint8_t[]>(sizeof(camera::CameraCutTrack)+selected.rows.size());
        track=::new(trackStorage.get())camera::CameraCutTrack{};
        track->duration=selected.duration;track->count=static_cast<short>(selected.cuts);
        std::memcpy(trackStorage.get()+sizeof(camera::CameraCutTrack),selected.rows.data(),selected.rows.size());
        // ReadPoint47B300 adjusts the height of scene-space endpoints before
        // their tangent sampling. Retain the serialized track separately.
        for(unsigned n=0;n<selected.cuts;++n){auto* row=reinterpret_cast<camera::CameraTrackNode*>(track->RecordAt(int(n)));
            for(unsigned side=0;side<2;++side){
                if(row->eyeKind==3)AdjustPoint(row->eye[side]);
                if(row->lookKind==3)AdjustPoint(row->look[side]);
            }
        }
        return true;
    }
    void SampleCamera(){
        const float progress=namedPlayback?namedProgress:math::WithPrecision([&]<class R>{
            return math::StoreCalculation32(math::RoundCalculation<R>(math::Calculation(frame.sceneTime)/track->duration));});
        motionBlurAllowed=progress>=1.f;
        const volatile float place=std::clamp(progress,0.0f,1.0f);
        const int index=track->FindSegment(place);
        auto* row=reinterpret_cast<camera::CameraTrackNode*>(track->RecordAt(index));
        float low=0,high=1;track->PublishKey(index,&low);track->PublishKey(index+1,&high);
        const float t=math::WithPrecision([&]<class R>{return math::StoreCalculation32(math::RoundCalculation<R>(
            math::RoundCalculation<R>(math::Calculation(place)-low)/math::RoundCalculation<R>(math::Calculation(high)-low)));});
        float eyeSlope[2][4]{},lookSlope[2][4]{},rollSlope[2]{},lensSlope[2]{};
        for(unsigned side=0;side<2;++side){
            camera::CameraTrackSampleIncoming sample{eyeSlope[side],lookSlope[side],&rollSlope[side],&lensSlope[side],row,side,track};
            camera::CameraTrackNode::SampleWorldSide(sample);
        }
        auto& out=frame.camera;out.cut=unsigned(index);out.overlay=row->unk_06[4];
        out.accumulationReset=false;
        if(unsigned(index)!=lastPresentedCut) {
            const auto* previous=lastPresentedCut==~0u?nullptr:track->RecordAt(int(lastPresentedCut));
            // SelectCut482160 requests725550 only for a restarted sequence.
            out.accumulationReset=previous?!camera::CameraTrackSidesJoined(previous,1,row,0):
                (reinterpret_cast<const unsigned char*>(row)[1]&1u)==0;
        }
        const auto* bytes=reinterpret_cast<const unsigned char*>(row);
        const float percent=Curve(float(bytes[0x80]),0,float(bytes[0x81]),0,t,true);
        // 482EC0 publishes the nonnegative channel before clamping the
        // smoothing step to .01. A negative channel retains publication.
        if(percent>=0)out.timeScale=std::min(percent,100.f)*.01f;
        out.stepScale=percent<0?.01f:std::max(.01f,out.timeScale);
        auto followed=placement.followedCar;
        if(namedPlayback){
            // PrepareCut482160 retains a sequence frame separately from the
            // incoming player frame. Joined cuts keep its motion histories.
            pendingFollow=follow;
            if(unsigned(index)!=lastPresentedCut){
                const auto* previous=lastPresentedCut==~0u?nullptr:track->RecordAt(int(lastPresentedCut));
                if(previous&&!camera::CameraTrackSidesJoined(previous,1,row,0))
                    pendingFollow.Restart(placement.followedCar);
            }
            followed=pendingFollow.CarFrame(placement.followedCar,row->unk_06[2]!=0,row->unk_06[3]!=0,progress);
        }else{
            if(unsigned(index)!=lastPresentedCut)cachedFollow=placement.followedCar;
            if(row->unk_06[2])std::copy_n(cachedFollow.data(),12,followed.begin());
        }
        for(unsigned axis=0;axis<3;++axis){
            out.eye[axis]=Curve(row->eye[0][axis],eyeSlope[0][axis],row->eye[1][axis],eyeSlope[1][axis],t,row->unk_01[1]!=0);
            out.look[axis]=Curve(row->look[0][axis],lookSlope[0][axis],row->look[1][axis],lookSlope[1][axis],t,row->unk_01[2]!=0);
        }
        out.roll=Curve(row->width[0],rollSlope[0],row->width[1],rollSlope[1],t,row->unk_01[1]!=0);
        const float angle=Curve(float(Fov(row->height[0])),FovSlope(row->height[0],lensSlope[0]),
            float(Fov(row->height[1])),FovSlope(row->height[1],lensSlope[1]),t,row->unk_01[1]!=0);
        out.fieldOfView=static_cast<unsigned short>(math::IntegerConversion::ToInt32FromFloat(angle));
        // NISCameraMover::ApplyPointModes4833F3: car frame, world, translated
        // car position, or the activity's selected scene frame.
        const auto apply=[&](float* point,unsigned kind){
            if(kind==0){
                TransformCameraPoint(point,followed.data());
            }
            else if(kind==2)for(unsigned axis=0;axis<3;++axis)point[axis]=math::StoreCalculation32(
                math::Calculation(point[axis])+placement.followedCar[12+axis]);
            else if(kind==3){
                TransformCameraPoint(point,placement.origin.data());
            }
        };
        if(hasPlacement){apply(out.eye,row->eyeKind);apply(out.look,row->lookKind);}
        if(namedPlayback&&row->unk_06[3])
            pendingFollow.Smooth(out.eye,out.look,sourceAcceleration.data(),cameraStep,out.stepScale);
        const auto payload=Bytes(reinterpret_cast<const unsigned char*>(row),sizeof(*row));
        const float amplitude=Curve(Number(payload,0x64),0,Number(payload,0x68),0,t,true);
        const float frequency=Curve(Number(payload,0x6c),0,Number(payload,0x70),0,t,true);
        const unsigned shakeHash=Word(payload,0xc);
        const bool proceduralZeroShake=!shakeHash&&!(amplitude>0);
        BuildNativeIceView(out,proceduralZeroShake);
        if(!proceduralZeroShake)
            shake.Apply(out.authoredView.data(),out.fieldOfView,track->duration,progress,
                amplitude,frequency,shakeHash);
        if(namedPlayback){
            // Named playback mode0 permits the cut+7 placement query. Its
            // sweep history belongs to this presentation, across cut changes.
            if(placement.unplacedViewTrace)*placement.unplacedViewTrace=out.authoredView;
            pendingSweepHistory=sweepHistory;
            PlaceNativeIceView(out,placement.followedCar.data()+12,row->unk_06[1]!=0,
                placement.collision,cameraInTunnel,pendingSweepHistory);
        }else out.hasAuthoredView=true;
    }
};
NativeActivityScene::NativeActivityScene()=default;
NativeActivityScene::~NativeActivityScene()=default;
NativeActivityScene::NativeActivityScene(NativeActivityScene&&) noexcept=default;
NativeActivityScene& NativeActivityScene::operator=(NativeActivityScene&&) noexcept=default;
bool NativeActivityScene::Load(const std::filesystem::path& root,Bytes directory,
                               std::string_view name,std::string& error,const NativeActivityScenePlacement* placement){
    auto next=std::make_unique<State>();
    if(!next->resources.Load(root,directory,name,error))return false;
    next->skipRequiresFlag=RequiresRetailSkipFlag(name);
    const auto& definition=next->resources.Definition();
    if(definition.mode!=0&&definition.mode!=2&&definition.mode!=4)return Fail(error,"unsupported authored NIS scene mode");
    if(placement){next->placement=*placement;next->hasPlacement=true;}
    else for(unsigned i=0;i<16;++i)next->placement.origin[i]=next->placement.followedCar[i]=i%5==0?1.f:0.f;

    for(const auto& c:next->resources.Chunks())if(c.kind==0xe34010u){
        const auto payload=next->resources.Bytes(c);const std::size_t aligned=(c.offset+15u)&~std::size_t(15);
        if(aligned<c.offset||aligned-c.offset>payload.size())return Fail(error,"invalid NIS animation alignment");
        next->banks.emplace_back();
        if(!next->banks.back().Load(payload.subspan(aligned-c.offset),error))return false;
    }
    if(next->banks.empty())return Fail(error,"scene has no animation bank");
    for (const auto& chunk : next->resources.Chunks()) {
        if (chunk.kind != 0xe34009u) continue;
        const auto payload = next->resources.Bytes(chunk);
        const std::size_t skip = ((chunk.offset + 15u) & ~std::size_t(15)) - chunk.offset;
        if (skip > payload.size()) return Fail(error, "invalid NIS skeleton alignment");
        next->skeletons.emplace_back();
        if (!next->skeletons.back().Load(payload.subspan(skip), error)) return false;
    }
    if(!next->ReadTrack(directory,next->resources.SceneKey(),error)||!next->LoadShakeNodes(directory,error))return false;
    const std::string prefix(name);
    for(unsigned bankIndex=0;bankIndex<next->banks.size();++bankIndex)for(const auto& c:next->banks[bankIndex].Channels()){
        if(!c.name.starts_with(prefix)||!c.name.ends_with("_q"))continue;
        const std::string base=c.name.substr(0,c.name.size()-2);Actor actor;actor.bank=bankIndex;
        actor.name=base.substr(prefix.size());actor.rotate=c.key;actor.translate=str::Hash((base+"_t").c_str());
        actor.scale=str::Hash((base+"_s").c_str());actor.controller.flags=8;actor.controller.speed=.5f;actor.controller.length=float(c.frames);
        if(std::none_of(next->banks[bankIndex].Channels().begin(),next->banks[bankIndex].Channels().end(),
                [&](const auto& channel){return channel.key==actor.scale;}))actor.scale=0;
        next->actors.push_back(std::move(actor));
    }
    if(next->actors.empty())return Fail(error,"scene animation bank contains no vehicle actors");
    next->frame.actors.resize(next->actors.size());
    for (const auto& chunk : next->resources.Chunks()) {
        if (chunk.kind != 0x80037020u) continue;
        const auto bytes = next->resources.Bytes(chunk);
        std::size_t offset = 0;
        while (offset < bytes.size()) {
            if (bytes.size() - offset < 8 || Word(bytes, offset + 4) > bytes.size() - offset - 8)
                return Fail(error, "invalid NIS character chunk run");
            const auto size = Word(bytes, offset + 4);
            const auto kind = Word(bytes, offset);
            if (kind == 0x37040u) {
                const auto at = chunk.offset + offset + 8;
                const auto skip = ((at + 15) & ~std::size_t(15)) - at;
                if (skip > size) return Fail(error, "invalid NIS character alignment");
                const auto record = bytes.subspan(offset + 8 + skip, size - skip);
                if (record.size() < 0x88 || Word(record, 0) != 1)
                    return Fail(error, "unsupported NIS character definition");
                const unsigned skeletonKey = Word(record, 0x70);
                const auto skeleton = std::find_if(next->skeletons.begin(), next->skeletons.end(),
                    [&](const auto& candidate) { return candidate.key == skeletonKey; });
                if (skeleton == next->skeletons.end()) return Fail(error, "NIS character skeleton is absent");
                State::Character character;
                character.skeleton = unsigned(skeleton - next->skeletons.begin());
                character.channel = Word(record, 0x6c);
                bool found = false;
                for (unsigned index = 0; index < next->banks.size(); ++index) {
                    for (const auto& channel : next->banks[index].Channels()) {
                        if (channel.key != character.channel) continue;
                        character.bank = index;
                        character.controller.length = float(channel.frames);
                        found = true;
                    }
                }
                if (!found) return Fail(error, "NIS character animation is absent");
                if (next->banks[character.bank].PoseWords(character.channel) > skeleton->count * 12)
                    return Fail(error, "NIS character channel exceeds its skeleton");
                const unsigned options = Word(record, 0x0c);
                const unsigned range = options & 0x40u ? 0x60u : options & 0x20u ? 0x20u : 0u;
                character.controller.flags = range | (options & 0x10u ? 0x10u : 8u) | (options & 0x780u) | 1u;
                if (options & 0x40u) {
                    character.controller.rangeStart = float(std::bit_cast<int>(Word(record, 0x80)));
                    character.controller.rangeEnd = float(std::bit_cast<int>(Word(record, 0x84)));
                }
                // BindChannels applies half speed to the authored initial channel.
                character.controller.speed = Number(record, 0x74) * .5f;
                character.pose.resize(skeleton->count * 12);
                character.posed.resize(skeleton->count);
                std::memcpy(character.authoredTransform.data(), record.data() + 0x10, 64);
                NativeActivityCharacterFrame output;
                output.key = Word(record, 4);
                output.modelKey = Word(record, 0x50);
                output.skeletonKey = skeletonKey;
                output.matrices.resize(skeleton->count);
                next->characters.push_back(std::move(character));
                next->frame.characters.push_back(std::move(output));
            }
            offset += size + 8;
        }
    }
    next->mode=definition.mode;
    volatile int first=definition.firstFrame,last=definition.lastFrame;
    anim::ScenePlaybackRange range{first,last,next->startTime,next->endTime,next->bound,next->pendingStart,nullptr,[](void*){}};
    anim::BindScenePlaybackRange(range);
    next->time=std::bit_cast<unsigned>(float(next->startTime));
    next->InitializePlayback();state_=std::move(next);return true;
}
bool NativeActivityScene::LoadNamedCameraPlayback(Bytes directory,std::string_view group,
        std::string_view name,const NativeActivityScenePlacement& placement,std::string& error){
    if(group.empty()||name.empty()||name.size()>13)return Fail(error,"invalid named ICE playback request");
    auto next=std::make_unique<State>();
    next->placement=placement;next->hasPlacement=true;next->namedPlayback=true;
    if(!next->ReadTrack(directory,str::Hash(std::string(group).c_str()),error,0x8003b203u,name)||!next->LoadShakeNodes(directory,error))return false;
    next->motionBlurAllowed=false;
    state_=std::move(next);error.clear();return true;
}
bool NativeActivityScene::LoadNamedCameraPlayback(const std::filesystem::path& root,
        std::string_view group,std::string_view name,const NativeActivityScenePlacement& placement,
        std::string& error) {
    std::ifstream manifest(platform::BundledAssetPath("manifests/activity-resources.txt"));
    std::string line,path;
    while(std::getline(manifest,line)){
        if(line.empty()||line[0]=='#')continue;
        std::istringstream row(line);
        std::string kind;
        if(!(row>>kind>>path)||kind!="directory")return Fail(error,"invalid ICE activity manifest");
    }
    if(path.empty())return Fail(error,"ICE activity manifest has no directory");
    file::ResourceBundle directory;
    return directory.Read(root/path,error)&&LoadNamedCameraPlayback(directory.Bytes(),group,name,placement,error);
}
bool NativeActivityScene::StartNamedCameraPlayback(std::string& error,bool useWallClock){
    if(!state_||!state_->namedPlayback||state_->namedStarted)
        return Fail(error,"named ICE playback is not ready to start");
    // StampTime4785F0 and Progress47B030 select the same published clock.
    // PhotoFinish::BeginCinematic sets ICEManager+78 to use wall time while
    // simulation is paused; ordinary named playback keeps world time.
    state_->namedWallClock=useWallClock;
    const int ticks=useWallClock?copy::publishedWallClockTicks:copy::publishedWorldClockTicks;
    state_->namedStart=math::WithPrecision([&]<class Real>{return math::StoreCalculation32(
        math::IntegerFloatProduct<Real>(ticks,.00025f));});
    state_->follow.Restart(state_->placement.followedCar);
    state_->namedStarted=true;error.clear();return true;
}
bool NativeActivityScene::Skip(int kind,unsigned retailSkipMovies,const std::function<void()>& stopPlayback){
    if(!state_||state_->namedPlayback||state_->pendingFrame||state_->finished)return false;
    auto& s=*state_;
    const unsigned clock=std::bit_cast<unsigned>(sim::SimulationClock::ElapsedSeconds());
    ActivitySkip request{*s.activity,s.skipRequiresFlag,retailSkipMovies,kind,
        s.limitSkipTime,s.skipTimeLimit,s.skippedEarly,
        stopPlayback?const_cast<std::function<void()>*>(&stopPlayback):nullptr,clock,
        [](void* owner,unsigned,unsigned,unsigned){(*static_cast<const std::function<void()>*>(owner))();},
        [](){},[](unsigned)->void*{return nullptr;},
        [](void*){},[](){},[](anim::ScenePlayback& scene){
            const unsigned last=std::bit_cast<unsigned>(float(scene.endTime));
            anim::SeekSceneTime(scene,last);
            auto& owner=State::Self(scene);
            // These resource controllers are not linked to ScenePlayback's
            // legacy entity list. Seek through their actual time conversion.
            for(auto& actor:owner.actors){
                actor.controller.cursorWord=0;
                actor.controller.AdvanceWord(0);
                actor.controller.AdvanceWord(last);
            }
            for(auto& character:owner.characters)character.controller.SetFrameCursor(scene.endTime);
        }};
    // The renderer lends its playback stop callback synchronously. This native
    // owner has no additional movie/effect module to query or complete.
    if(!SkipActivityPlayback(request))return false;
    s.skipped=true;return true;
}
bool NativeActivityScene::Advance(float step,std::string& error,bool screenFaded,unsigned taskSteps,
        const NativeActivitySceneTasks& tasks){
    if(!state_)return Fail(error,"native NIS scene has not been loaded");
    auto& s=*state_;
    if(s.pendingFrame)return Fail(error,"previous NIS frame has not been presented");
    if(s.finished)return true;
    s.frame.fadeScreenScript=std::exchange(s.pendingFade,{});s.screenFaded=screenFaded;
    s.frame.resetActorPlacement=s.skipped;
    if(!std::isfinite(step)||step<0)return Fail(error,"invalid NIS frame step");
    if(s.namedPlayback){
        if(!s.namedStarted)return Fail(error,"named ICE playback has not started");
        for(unsigned task=0;task<taskSteps;++task){
            if(tasks.begin)tasks.begin(step);
            if(tasks.animating)tasks.animating(false);
            if(tasks.cars&&!tasks.cars({},0.f,false))return false;
        }
        s.cameraStep=step;
        const int ticks=s.namedWallClock?copy::publishedWallClockTicks:copy::publishedWorldClockTicks;
        math::WithPrecision([&]<class Real>{
            const auto elapsed=math::RoundCalculation<Real>(
                math::IntegerFloatProduct<Real>(ticks,.00025f)-s.namedStart);
            s.frame.sceneTime=math::StoreCalculation32(elapsed);
            s.namedProgress=math::StoreCalculation32(math::RoundCalculation<Real>(elapsed/s.track->duration));
        });
        // NISCameraMover482EC0 clears the named request and permits blur at
        // rounded progress>=1; the director then publishes ICECameraFinished.
        s.SampleCamera();s.frame.serial=++s.serial;
        s.frame.terminal=s.namedProgress>=1.f;
        s.pendingFrame=true;return true;
    }
    const auto sampleActors=[&]()->bool {
        for(std::size_t i=0;i<s.actors.size();++i){auto& actor=s.actors[i];auto& out=s.frame.actors[i];
            // CAnimCtrl::AcquireChannel leaves an absent scale channel unbound;
            // UpdatePose skips it. Rigid car roots retain their unit bind scale.
            float pose[24]{};pose[12]=pose[13]=pose[14]=1;pose[19]=1;
            if(!s.banks[actor.bank].Sample(actor.translate,actor.controller.cursor,pose,error)){error+=" ("+actor.name+" translation)";return false;}
            if(!s.banks[actor.bank].Sample(actor.rotate,actor.controller.cursor,pose,error)){error+=" ("+actor.name+" rotation)";return false;}
            if(actor.scale&&!s.banks[actor.bank].Sample(actor.scale,actor.controller.cursor,pose,error)){error+=" ("+actor.name+" scale)";return false;}
            out.name=actor.name;
            std::copy_n(pose+12,3,out.scale);std::copy_n(pose+16,4,out.rotation);std::copy_n(pose+20,3,out.position);
            math::ScaledQuaternionArgsToAffine(out.worldTransform.data(),out.scale[0],out.scale[1],out.scale[2],
                out.rotation[0],out.rotation[1],out.rotation[2],out.rotation[3],
                std::bit_cast<int>(out.position[0]),std::bit_cast<int>(out.position[1]),std::bit_cast<int>(out.position[2]));
            if((s.mode==0||s.mode==2)&&s.hasPlacement){
                float world[16];math::MultiplyMatricesBuffered(out.worldTransform.data(),s.placement.origin.data(),world);
                std::copy_n(world,16,out.worldTransform.begin());
            }
        }
        return true;
    };
    // Seek/ReleaseSceneCars has already reset controllers to the endpoint.
    // Its final placement is submitted separately by the presentation owner.
    bool sampled=false;
    if(s.skipped){if(!sampleActors())return false;sampled=true;}
    // Constructor6FD3A0 registers period1/flags0: one OnTask per simulation
    // substep, including zero-time paused placement, never per GPU submission.
    for(unsigned task=0;task<taskSteps;++task){
        if(tasks.begin)tasks.begin(step);
        // Physics for this task belongs to the owner selected on entry.
        // UpdatePlaying may unbind the animation later in this same task;
        // that changes the following task, independently of pose publication.
        const bool animatingAtTaskStart=s.carsEnabled!=0;
        s.carUpdatePending=false;
        if(s.skipped){
            if(s.state==7&&!s.finished)s.activity->calls->finished(*s.activity);
            if(tasks.animating)tasks.animating(s.carsEnabled!=0);
            if(tasks.cars&&!tasks.cars(s.frame.actors,0.f,false))return false;
            continue;
        }
        const unsigned characterStep=s.previousStep;
        unsigned poseStep=0,characterPoseStep=0;

        if(s.state==3){
            if(s.ready&&!s.suppress&&std::bit_cast<int>(unsigned(s.loadingFrames))>30){
                // Begin6F5750 returns before UpdatePlaying. The scene resumes
                // here; its first nonzero time payload belongs to the next task.
                s.elapsed=0;
                s.state=5;s.playbackState=2;s.playbackStarted=true;
                if(tasks.animating)tasks.animating(s.carsEnabled!=0);
                if(tasks.cars&&!tasks.cars(s.frame.actors,0.f,false))return false;
                continue;
            }else{
                s.loadingFrames=s.loadingFrames+1u;
                const unsigned zero=0;anim::UpdateSceneTime(*s.scene,zero);
            }
        }else if(s.state==5){
            ActivityStep argument{std::bit_cast<unsigned>(step)};
            if(!s.resources.Update(*s.activity,argument,error))return false;
            characterPoseStep=characterStep;
        }else if(s.state==7&&!s.finished){
            s.activity->calls->finished(*s.activity);
        }
        const bool updateCars=s.carUpdatePending;
        poseStep=s.carUpdatePending?s.carUpdateStep:0u;
        if(updateCars)for(auto& actor:s.actors)actor.controller.AdvanceWord(poseStep);
        for(auto& character:s.characters)character.controller.AdvanceWord(characterPoseStep);
        // OnTask6F58D0 -> UpdatePlaying6EA750 -> UpdateCars44FF50 ->
        // PlaceCar44B040/691110 publishes each sampled task pose immediately.
        if(updateCars){if(!sampleActors())return false;sampled=true;}
        if(tasks.animating)tasks.animating(updateCars||animatingAtTaskStart);
        if(tasks.cars&&!tasks.cars(s.frame.actors,std::bit_cast<float>(poseStep),updateCars))return false;
    }
    if(!sampled&&!sampleActors())return false;
    s.frame.playbackStarted=s.playbackStarted;
    s.frame.sceneTime=std::bit_cast<float>(unsigned(s.time));
    for (unsigned index = 0; index < s.characters.size(); ++index) {
        auto& character = s.characters[index];
        auto& output = s.frame.characters[index];
        const auto& skeleton = s.skeletons[character.skeleton];
        const volatile int count = int(skeleton.count);
        const unsigned* const volatile scales = skeleton.scales.empty() ? nullptr : skeleton.scales.data();
        anim::PoseMatrixComposer* const volatile compose = [](void* out, const void* left, const void* right) -> void* {
            world::eMulMatrix(out, right, left);
            return out;
        };
        anim::SkeletonPoseView view{count, skeleton.records.data(), scales, compose};
        anim::SkeletonPose::GetStillPoseView(view, character.pose.data(), nullptr);
        if (!s.banks[character.bank].Sample(character.channel, character.controller.cursor, character.pose, error)) return false;
        anim::SkeletonPose::PoseKeyedView(view, character.pose.data(), character.posed.data(), nullptr);
        // CAnimCtrl::UpdatePose445FA0 applies each inverse bind directly.
        // MaterialSetMatrixArray owns the shader's later constant layout.
        for (unsigned bone = 0; bone < skeleton.count; ++bone) {
            const auto* bind = reinterpret_cast<const float*>(skeleton.records.data() + bone * 0x70 + 0x30);
            world::eMulMatrix(output.matrices[bone].data(), bind, character.posed[bone].data());
        }
        output.worldTransform = character.authoredTransform;
        if (s.hasPlacement) {
            const auto place = [&] {
                world::eMulMatrix(output.worldTransform.data(), character.authoredTransform.data(), s.placement.origin.data());
            };
            place();
            if (s.placement.collision && skeleton.count > 1) {
                const auto ground = [&](bool update) {
                    // FindWorldBonePosition/ConfigureGround reconstruct bone1
                    // from its inverse bind and the current palette.
                    const auto* bind = skeleton.records.data() + 0x70 + 0x30;
                    float inverse[16], bone[16], point[4];
                    math::InvertAffine(inverse, bind);
                    world::eMulMatrix(bone, inverse, output.matrices[1].data());
                    math::eMulVector3(point, output.worldTransform.data(), bone + 12);
                    const float query[]{-point[1], point[2] + (update ? 2.f : 0.f), point[0]};
                    float height;
                    if (!world::WorldHeightAtPoint(*s.placement.collision, query, &height, nullptr)) return;
                    math::WithPrecision([&]<class Real> {
                        const auto round = [](math::Calculation value) { return math::RoundCalculation<Real>(value); };
                        character.groundHeight = character.groundKnown && update
                            ? math::StoreCalculation32(round(round(Real(height) * .5f) + round(Real(character.groundHeight) * .5f))) : height;
                        character.groundKnown = true;
                        const auto correction = round(Real(character.groundHeight) - output.worldTransform[14]);
                        character.authoredTransform[14] = math::StoreCalculation32(round(
                            round(correction + character.authoredTransform[14]) + anim::detail::GroundClearance()));
                    });
                    place();
                };
                if (!character.groundConfigured) {
                    ground(false);
                    character.groundConfigured = true;
                }
                ground(true);
            }
        }
    }
    s.SampleCamera();s.frame.serial=++s.serial;
    // This is an authored scene endpoint, subsequently confirmed by the
    // presentation owner. No ActivityPlaybackTimer is created.
    s.frame.terminal=s.frame.sceneTime>=s.endTime&&s.frame.camera.cut+1u==unsigned(s.track->count);
    s.pendingFrame=true;return true;
}
const NativeActivitySceneFrame* NativeActivityScene::Frame() const{return state_&&state_->pendingFrame?&state_->frame:nullptr;}
std::span<const NativeActivityCharacterFrame> NativeActivityScene::Characters() const {
    return state_ ? std::span<const NativeActivityCharacterFrame>(state_->frame.characters) : std::span<const NativeActivityCharacterFrame>{};
}
bool NativeActivityScene::Presented(std::uint64_t serial,std::string& error){
    if(!state_||!state_->pendingFrame||serial!=state_->frame.serial)return Fail(error,"stale NIS presentation acknowledgement");
    auto& s=*state_;s.pendingFrame=false;s.lastPresentedCut=s.frame.camera.cut;
    s.frame.fadeScreenScript.reset();s.screenFaded=false;
    if(s.namedPlayback){s.follow=s.pendingFollow;s.sweepHistory=s.pendingSweepHistory;}
    if(s.frame.terminal&&s.namedPlayback){s.finished=true;return true;}
    // ICE completion is latched by the director. OnTask6F58D0 consumes it
    // on its next real task; presentation does not manufacture Update(0).
    if(s.frame.terminal)s.finishEnabled=1;
    return true;
}
bool NativeActivityScene::Finished() const{return state_&&state_->finished;}
unsigned NativeActivityScene::CameraTrackChoice()const{return state_?state_->trackChoice:0;}
int NativeActivityScene::Mode()const{return state_?int(state_->mode):-1;}
bool NativeActivityScene::MotionBlurAllowed()const{return state_&&state_->motionBlurAllowed;}
bool NativeActivityScene::RefreshFollowedCar(const float* matrix,std::string& error,const float* acceleration,bool cameraInTunnel){
    if(!state_||!matrix)return Fail(error,"NIS followed car is absent");
    std::copy_n(matrix,16,state_->placement.followedCar.begin());
    if(acceleration)std::copy_n(acceleration,3,state_->sourceAcceleration.begin());
    state_->cameraInTunnel=cameraInTunnel;
    if(state_->pendingFrame)state_->SampleCamera();return true;
}
}
