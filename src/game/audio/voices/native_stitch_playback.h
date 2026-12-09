#pragma once
#include "game/audio/vehicle/stitch_effect_services.h"
#include <cstdint>
#include <filesystem>
#include <functional>
#include <memory>
#include <span>
#include <string>
namespace nfs::audio {
// Actual cSTICH bank0 queue. The caller supplies the existing game RNG owner;
// no new global generator or per-voice seed is introduced.
class NativeStitchPlayback final:public StitchEffectServices {
public:
    using RandomBelow=std::function<unsigned(unsigned)>;
    NativeStitchPlayback();
    ~NativeStitchPlayback();
    bool Load(const std::filesystem::path& package,const std::filesystem::path& bank,
              RandomBelow,std::string& error);
    void SetPaused(bool);
    void SetVolumeEnabled(bool);
    // One ordinary AudioUpdateRate step, after effects have published packets.
    void Advance();
    void Render(std::span<std::int16_t> stereo,unsigned sampleRate);
    void* Fetch(unsigned group,unsigned index) override;
    StitchEffectVoice* Create(void* stitch) override;
    void Play(StitchEffectVoice&,const unsigned (&parameters)[6]) override;
    void Publish(StitchEffectVoice&,const unsigned (&parameters)[6]) override;
    void Release(StitchEffectVoice*) override;
    bool VolumeEnabled() override;
    bool Paused() override;
private:
    struct State;
    std::unique_ptr<State> state_;
};
}
