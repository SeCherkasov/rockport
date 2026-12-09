#pragma once
#include <cstdint>
#include <filesystem>
#include <memory>
#include <span>
#include <string>
namespace nfs::audio {
// SFX_Common4EBD90's FX_Camera one-shot. Its device clock continues while
// the driving mixer is paused for PhotoFinish; resources belong to this owner.
class NativeCameraSoundAudio final {
public:
    NativeCameraSoundAudio();
    ~NativeCameraSoundAudio();
    bool Load(const std::filesystem::path&,std::string&);
    // A held slot ignores a repeated request, as the original +24 node does.
    void Request(int cameraLevel);
    bool Pump(int cameraLevel,std::string&);
    void Release();
    void Stop();
    bool Active() const;
    // The device and bounded CPU control use the same graph/PCM path.
    void Render(std::span<std::int16_t> stereo,unsigned sampleRate);
private:
    struct State;
    std::unique_ptr<State> state_;
};
}
