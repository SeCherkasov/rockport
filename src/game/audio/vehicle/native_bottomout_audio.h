#pragma once
#include "game/audio/vehicle/bottomout_sound_computation.h"
#include "game/audio/voices/native_stitch_playback.h"
#include <array>
#include <span>
namespace nfs::car {struct DrivingState;}
namespace nfs::audio {
// Player-car BottomOut: original physical source, effect kernel and cSTICH
// consumer. MixMap owns the packed input; this owner never invents gain/pan.
class NativeBottomOutAudio final {
public:
    bool Load(const std::filesystem::path& package,const std::filesystem::path& bank,
              NativeStitchPlayback::RandomBelow,std::string&);
    // EffectUpdate4DE670 precedes MixMap processing. The script request is a
    // separate real publisher and remains explicit instead of being inferred.
    void UpdatePhysics(const car::DrivingState&,float seconds,bool special,
                       unsigned char& request,unsigned requestedStrength);
    // EffectPublish4F0110 follows the authored MixMap output publication.
    void Publish(std::span<const unsigned,2> packed);
    void AdvancePlayers();
    void Render(std::span<std::int16_t>,unsigned sampleRate);
    void SetPaused(bool);
    void SetVolumeEnabled(bool);
    // The existing player MixMap consumes 400200D1/D3, before Publish clears1.
    std::span<const unsigned,4> Levels() const{return levels_;}
private:
    NativeStitchPlayback playback_;
    BottomOutRuntime runtime_{};
    BottomOutTelemetry telemetry_{};
    RangeCurve curve_{};
    std::array<unsigned,4> levels_{};
    std::array<unsigned,2> packed_{};
    bool loaded_=false;
};
}
