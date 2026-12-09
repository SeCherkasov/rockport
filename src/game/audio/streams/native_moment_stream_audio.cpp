#include "game/audio/streams/native_moment_stream_audio.h"
#include "game/attrib/images/native_driving_attributes.h"
#include "game/world/collision/native_scenery_physics.h"
#include "game/math/legacy/rawmath.h"
#include "game/audio/vehicle/native_race_sirens.h"
#include "core/hash.h"
#include "core/log.h"
#include <algorithm>
#include <cmath>
namespace nfs::audio {
bool NativeMomentStreamAudio::GameBreaker(const std::filesystem::path& root,bool enabled,
    bool interactiveMusic,const attrib::NativeDrivingAttributes& attributes,std::string& error) {
    if(enabled==gameBreaker_)return true;
    // MasterVolume4B59F0 -> MPursuitBreaker -> ReceiveBreaker4F0FB0.
    // These are authored moment events; they share priority and the real stream
    // with scenery moments instead of starting an independent audio channel.
    if(enabled) {
        world::NativeSceneryMomentStream request;
        request.name=interactiveMusic?"purs_break_start_music":"purs_break_start_fx";
        if(!Offer(root,request,attributes,error))return false;
    } else if(playing_==0x14d32c41u || playing_==0x2df96f7du) {
        // ReceiveBreaker stops only its own two events. A higher-priority
        // moment may have taken ownership since the activation.
        player_.Stop();
        playing_=0;
        pendingStart_=completed_=false;
    }
    // ReceiveBreaker4F0FB0 also delivers MsgPlayMiscSound(3/4), even when
    // its moment did not replace a higher-priority stream. Common's pulse
    // drives the authored external envelopes before RefreshLevels clears it.
    parameters_.MiscSound(enabled?3u:4u);
    gameBreaker_=enabled;
    return true;
}
bool NativeMomentStreamAudio::Offer(const std::filesystem::path& root,
    const world::NativeSceneryMomentStream& request,const attrib::NativeDrivingAttributes& attributes,
    std::string& error) {
    return OfferHash(root,request,HashString(request.name.c_str()),attributes,error);
}
bool NativeMomentStreamAudio::EndGameplayMoment(const std::filesystem::path& root,
    const attrib::NativeDrivingAttributes& attributes,std::string& error) {
    world::NativeSceneryMomentStream request;
    request.name="GamePlayMoment:88bff834"; // Diagnostic text; the message carries the raw key.
    const bool result=OfferHash(root,request,0x88bff834u,attributes,error);
    // Hermes delivery continues to MMiscSound even when OfferResult declines.
    parameters_.MiscSound(1);
    return result;
}
bool NativeMomentStreamAudio::OfferHash(const std::filesystem::path& root,
    const world::NativeSceneryMomentStream& request,unsigned name,
    const attrib::NativeDrivingAttributes& attributes,std::string& error) {
    // ReceiveMoment4F0BA0 offers authored events with mode0. CanInterrupt's
    // separate mode1 marker-search rule does not apply to this path.
    if(playing_==name && retrigger_>0 && name!=0x5aefc6a8u && name!=0xa80f0e08u)return true;
    const auto& image=attributes.Image();
    const auto* collection=image.Find(0xd2410816u,name);
    if(!collection || !image.Range(collection->base,16)) {
        error="authored moment has no installed aud_moment_strm base: "+request.name;
        return false;
    }
    const auto rank=static_cast<signed char>(image.bytes[collection->base+12]);
    if(playing_ && rank_>rank)return true;
    NativeNisStreamSelection selection;
    if(!ReadNativeSoundEffectSelection(root,image.Word(collection->base),
        image.Word(collection->base+4),selection,error) || !player_.LoadSelection(selection,error) ||
        !mix_.Load(root/"SOUND/MIXMAPS/MAPOUTPUT.mxb",image.Word(collection->base+8),error))return false;
    const auto spatial=attributes.Value(0xd2410816u,name,0xc4e7f7c2u);
    useAzimuth_=!spatial.empty() && spatial[0]!=0;
    pendingStart_=true;
    playing_=name;
    rank_=rank;
    completed_=false;
    point_=request.position;
    const float length=std::sqrt(point_[0]*point_[0]+point_[1]*point_[1]+point_[2]*point_[2]);
    following_=length<1.f;
    LogInfo("Native moment audio: name=%s row=%u offset=%llu bytes=%llu rank=%d",
        request.name.c_str(),selection.row,static_cast<unsigned long long>(selection.offset),
        static_cast<unsigned long long>(selection.end-selection.offset),int(rank));
    return true;
}
bool NativeMomentStreamAudio::Update(float seconds,const float listener[3],bool paused,NativeRaceSirens& sirens,std::string& error) {
    if(paused)return player_.Pump(true,error);
    if(!mix_.AdvanceExternal(seconds,parameters_,error))return false;
    parameters_.EndCommonUpdate();
    retrigger_=std::max(0.f,retrigger_-seconds);
    if(completed_) {
        // 4E8260 changes the real stream's mode to2; 4F0CF0 then forgets its id.
        playing_=0;
        completed_=false;
    }
    if(playing_ && !following_) {
        // StartPlayback4F09C0 publishes {z,-x,y}; the coordinate change preserves
        // the nearest listener distance tested by UpdateParams4F0CF0.
        const float dx=point_[2]-listener[2],dy=-point_[0]+listener[0],dz=point_[1]-listener[1];
        if(math::SquareRootRaw(dx*dx+dy*dy+dz*dz)>120.f) {
            player_.Stop();
            playing_=0;
            return true;
        }
    }
    if(playing_) {
        const float* point=following_?listener:point_.data();
        auto position=sirens.MomentPosition(point);
        unsigned azimuth=0;
        const int value=mix_.Level(position,gains_,0,azimuth);
        // SpeechModule::UpdateStreamState -> SoundStreamBuffer::SetVolume
        // clamps to100 and requests SpreadOverChannels81BDB2's250ms ramp.
        const int percent=std::clamp(value>>8,0,100);
        const float target=float(percent*127/100)*(1.f/127.f);
        level_+=std::clamp(seconds/.25f,0.f,1.f)*(target-level_);
        const auto pan=stereo_.Levels(useAzimuth_?azimuth:0);
        player_.SetStereoLevels(pan[0],pan[1]);
        player_.SetVolume(level_);
        if(pendingStart_) {
            pendingStart_=false;
            if(!player_.Start(error))return false;
        }
    }
    if(!player_.Pump(false,error))return false;

    if(playing_ && player_.Finished()) {
        retrigger_=2.f;
        completed_=true;
        LogInfo("Native moment audio completed: name=%08x",playing_);
    }
    return true;
}
}
