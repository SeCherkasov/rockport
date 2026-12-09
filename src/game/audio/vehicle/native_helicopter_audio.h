#pragma once
#include <array>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <span>
#include <string>
namespace nfs::audio {
// HeliSoundConn4B1A10 -> SFXCTL_Helicopter4BFA30 -> FX_Helicopter4F0840.
// This voice mixes into the existing engine device; it owns no audio device.
class NativeHelicopterAudio final {
public:
    NativeHelicopterAudio();~NativeHelicopterAudio();
    bool Load(const std::filesystem::path&,std::string&);
    void SetVolumes(std::span<const float,7>);
    bool Update(bool active,const float pose[16],const float velocity[3],
                const float listener[3],std::array<unsigned,16> position,std::string&);
    void Render(std::span<std::int16_t>,unsigned sampleRate);
private:
    struct State;std::unique_ptr<State> state_;
};
}
