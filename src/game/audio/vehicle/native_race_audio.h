#pragma once

#include <cstdint>
#include "game/audio/vehicle/native_player_sound_audio.h"
#include <filesystem>
#include <memory>
#include <span>
#include <string>
#include <string_view>

namespace nfs::attrib {class NativeDrivingAttributes;}
namespace nfs::car { struct DrivingState; struct DrivingControls; }
namespace nfs::audio {
class NativeSirenPlaybackAdapter;
class NativeHelicopterAudio;
class NativeRaceAudio final {
public:
    NativeRaceAudio();
    ~NativeRaceAudio();
    NativeRaceAudio(const NativeRaceAudio&)=delete;
    NativeRaceAudio& operator=(const NativeRaceAudio&)=delete;
    bool Load(const std::filesystem::path& root,std::uint32_t carCollectionKey,std::string& error);
    bool Load(const std::filesystem::path& root,std::uint32_t carCollectionKey,std::string& error,
              const attrib::NativeDrivingAttributes*);
    bool Load(const std::filesystem::path& root,std::string_view model,std::string& error);
    bool Update(float seconds,const car::DrivingState&,const car::DrivingControls&,
                const NativePlayerSoundFrame&,std::string& error);
    bool UpdatePlayerSound(float seconds,const car::DrivingState&,
                           const NativePlayerSoundFrame&,std::string& error);
    void SetPlayerSoundSettings(std::span<const float,7>,unsigned spatialEnabled);
    void ChannelFlag(bool enable,unsigned bit);
    int CommonCameraLevel() const;
    void SetVolume(float gain);
    void SetNitrousVolume(float gain);
    bool AttachSirenPlayback(std::shared_ptr<NativeSirenPlaybackAdapter>,std::string& error);
    void AttachHelicopterPlayback(std::shared_ptr<NativeHelicopterAudio>);
    void Pause(bool paused);
    // Device output and bounded CPU verification share the same stream.
    void Render(std::span<std::int16_t> stereo,unsigned sampleRate);
    void Stop();
    bool Loaded() const;
private:
    struct State;
    std::unique_ptr<State> state_;
};
}
