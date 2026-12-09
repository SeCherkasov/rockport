#pragma once
#include <cstdint>
#include <filesystem>
#include <memory>
#include <span>
#include <string>
namespace nfs::audio {
// Common and transient FE UI sounds follow 4AE8F0's separate bank routes.
// Persistent car effects and music retain their own lifecycle owners.
class NativeFrontendSound final {
public:
    NativeFrontendSound();
    ~NativeFrontendSound();
    bool Load(const std::filesystem::path& root,std::string& error);
    void Message(std::uint32_t message);
    void Play(unsigned code);
    bool Pump(float gain,std::string& error);
    void Stop();
private:
    void PlayFrontend(unsigned code);
    struct State;
    std::unique_ptr<State> state_;
};
// Frontend master/channel calculation from MasterVolumeSoundController (4B59F0).
float NativeFrontendChannelGain(float master,float channel);
}
