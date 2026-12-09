#include "game/audio/vehicle/native_bottomout_audio.h"
#include "game/audio/vehicle/bottomout_sequence_counters.h"
#include "game/car/vehicles/native_driving_vehicle.h"
#include "game/math/precision_arithmetic.h"
#include "platform/fp_environment.h"
#include <algorithm>
#include <bit>
namespace nfs::audio {
bool NativeBottomOutAudio::Load(const std::filesystem::path& package,const std::filesystem::path& bank,
                                NativeStitchPlayback::RandomBelow random,std::string& error){
    if(!playback_.Load(package,bank,std::move(random),error))return false;
    runtime_={};telemetry_={};levels_={};packed_={};
    // The original static curve at885CB0: RangeCurve construction is code,
    // not an authored resource table. Each voice source owns its cache.
    InitializeRangeCurve(curve_,0.f,1.f,0.f,.65f);
    runtime_.flags[0]=runtime_.flags[1]=1;
    runtime_.telemetry=&telemetry_;runtime_.levels=levels_.data();
    runtime_.packedParameters=packed_.data();runtime_.counters=BottomOutSequenceCounters().data();
    runtime_.curve=&curve_;runtime_.services=&playback_;
    loaded_=true;error.clear();return true;
}
void NativeBottomOutAudio::UpdatePhysics(const car::DrivingState& state,float seconds,bool special,
                                         unsigned char& request,unsigned requestedStrength){
    if(!loaded_||playback_.Paused())return;
    std::copy(state.soundGrounded.begin(),state.soundGrounded.end(),telemetry_.grounded);
    std::copy_n(state.soundCompression.begin(),2,telemetry_.frontCompression);
    std::copy_n(state.soundCompression.begin()+2,2,telemetry_.rearCompression);
    // CarSoundConn copies the body's up vector in audio/scenery XYZ.
    telemetry_.orientation[0]=state.body[6];telemetry_.orientation[1]=-state.body[4];telemetry_.orientation[2]=state.body[5];
    telemetry_.special=special;telemetry_.requested=request;telemetry_.requestedLevel=requestedStrength;
    const auto previous=platform::NativeFpMode::Capture();platform::NativeFpMode::ApplyDeviceMode();
    try {
        const volatile unsigned step=std::bit_cast<unsigned>(seconds);
        UpdateBottomOutSound(runtime_,step);
        request=telemetry_.requested;
        previous.Apply();
    }catch(...){previous.Apply();throw;}
}
void NativeBottomOutAudio::Publish(std::span<const unsigned,2> packed){
    if(!loaded_)return;
    std::copy(packed.begin(),packed.end(),packed_.begin());
    const auto previous=platform::NativeFpMode::Capture();platform::NativeFpMode::ApplyDeviceMode();
    try{PublishBottomOutSound(runtime_);previous.Apply();}catch(...){previous.Apply();throw;}
}
void NativeBottomOutAudio::AdvancePlayers(){if(loaded_)playback_.Advance();}
void NativeBottomOutAudio::Render(std::span<std::int16_t> out,unsigned rate){if(loaded_)playback_.Render(out,rate);}
void NativeBottomOutAudio::SetPaused(bool value){playback_.SetPaused(value);}
void NativeBottomOutAudio::SetVolumeEnabled(bool value){playback_.SetVolumeEnabled(value);}
}
