#pragma once
#include "game/audio/nis/native_nis_start_stream.h"
#include <algorithm>
#include <array>
#include "game/audio/streams/native_moment_mix.h"
#include "game/audio/vehicle/native_siren_stereo.h"
namespace nfs::attrib {class NativeDrivingAttributes;}
namespace nfs::world {struct NativeSceneryMomentStream;}
namespace nfs::audio {
class NativeRaceSirens;
// The authored EMomentStrm mode0 path. It shares PCM output with NIS streams,
// but selects SoundFX_Select and has its own mode5 playback lifetime.
class NativeMomentStreamAudio final {
public:
    bool Initialize(const std::filesystem::path& root,std::string& error) {
        return mix_.Initialize(root/"SOUND/MIXMAPS/MAPOUTPUT.mxb",error);
    }
    NativeMomentMixParameters& MixParameters(){return parameters_;}
    bool Offer(const std::filesystem::path&,const world::NativeSceneryMomentStream&,
               const attrib::NativeDrivingAttributes&,std::string& error);
    // ResetMomentStream469EC0: GamePlayMoment(MomentStrm,0x88bff834), then MMiscSound1.
    bool EndGameplayMoment(const std::filesystem::path&,const attrib::NativeDrivingAttributes&,std::string&);
    bool Update(float seconds,const float listener[3],bool paused,NativeRaceSirens&,std::string& error);
    bool GameBreaker(const std::filesystem::path&,bool enabled,bool interactiveMusic,
                     const attrib::NativeDrivingAttributes&,std::string& error);
    void SetVolumes(std::span<const float,7> gains){std::copy(gains.begin(),gains.end(),gains_.begin());}
    void Stop() {
        player_.Stop();mix_={};parameters_={};stereo_={};level_=1;
        useAzimuth_=pendingStart_=following_=completed_=gameBreaker_=false;
        point_={};playing_=0;rank_=0;retrigger_=0;
    }
private:
    bool OfferHash(const std::filesystem::path&,const world::NativeSceneryMomentStream&,unsigned,
                   const attrib::NativeDrivingAttributes&,std::string&);
    NativeNisCountdownAudio player_;
    NativeMomentMix mix_;
    NativeMomentMixParameters parameters_;
    NativeSirenStereo stereo_;
    std::array<float,7> gains_{1,1,1,1,1,1,1};
    float level_=1;
    bool useAzimuth_=false,pendingStart_=false;
    std::array<float,3> point_{};
    unsigned playing_=0;
    signed char rank_=0;
    float retrigger_=0;
    bool following_=false,completed_=false;
    bool gameBreaker_=false;
};
}
