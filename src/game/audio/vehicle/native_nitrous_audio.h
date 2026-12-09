#pragma once
#include <filesystem>
#include <memory>
#include <span>
#include <string>
namespace nfs::audio {
class NativeNitrousAudio final {
public:
    NativeNitrousAudio();
    ~NativeNitrousAudio();
    bool Load(const std::filesystem::path& bank,std::string&);
    // These are actual vehicle-state events, independent of the NOS button.
    void Update(bool active,bool purge=false);
    void SetAzimuth(unsigned angle);
    void SetPitchCents(unsigned packedCents);
    void Render(std::span<short>,unsigned sampleRate,float gain);
private:
    struct State;
    std::unique_ptr<State> state_;
};
}
