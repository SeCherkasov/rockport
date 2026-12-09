#pragma once
namespace nfs::audio {
struct StitchEffectVoice { bool active; };
class StitchEffectServices {
public:
    virtual void* Fetch(unsigned group, unsigned index) = 0;
    // Successful construction supplies the wrapper consumed by Play/Publish.
    virtual StitchEffectVoice* Create(void* stitch) = 0;
    virtual void Play(StitchEffectVoice&, const unsigned (&parameters)[6]) = 0;
    virtual void Publish(StitchEffectVoice&, const unsigned (&parameters)[6]) = 0;
    virtual void Release(StitchEffectVoice*) = 0;
    virtual bool VolumeEnabled() = 0;
    virtual bool Paused() = 0;
    virtual ~StitchEffectServices() = default;
};
}
