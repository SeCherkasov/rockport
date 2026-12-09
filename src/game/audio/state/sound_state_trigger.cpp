#if defined(__x86_64__)
#include "game/audio/state/sound_state_computation.h"
#include <cstring>
namespace nfs::audio {
SoundStateTrigger* SoundStateTrigger::Construct() {
    samples.InitializeEmpty(); releaseThreshold=activationThreshold=activationDelay=releaseDelay=0;
    active=0; delayRemaining=holdRemaining=lastValue=-1; gain=1; return this;
}
void SoundStateTrigger::Initialize(const unsigned& capacity) { samples.Resize(capacity); samples.Reset(0); std::memcpy(&delayRemaining,&activationDelay,4); }
void SoundStateTrigger::Activate() { active=1; std::memcpy(&holdRemaining,&releaseDelay,4); }
void SoundStateTrigger::Deactivate() { active=0; std::memcpy(&delayRemaining,&activationDelay,4); }
void SoundStateTrigger::Update(unsigned sample,unsigned elapsed) { UpdateSoundStateTrigger(*this,sample,elapsed); }
}
#else
#include "game/audio/state/sound_state_trigger.h"

#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
using Word = unsigned __attribute__((may_alias));
void StoreBits(float& target, unsigned word) {
    *reinterpret_cast<volatile Word*>(&target) = word;
}

float Zero() { return *reinterpret_cast<const float*>(NFS_AT(sharedFloatZero)); }
using RefreshFn = void NFS_THISCALL(void*);
}

SoundStateTrigger* SoundStateTrigger::Construct() {
    samples.InitializeEmpty();
    StoreBits(releaseThreshold, 0);
    StoreBits(activationDelay, 0);
    StoreBits(activationThreshold, 0);
    StoreBits(releaseDelay, 0);
    static_cast<volatile SoundStateTrigger*>(this)->active = 0;
    StoreBits(delayRemaining, 0xbf800000u);
    StoreBits(holdRemaining, 0xbf800000u);
    StoreBits(lastValue, 0xbf800000u);
    StoreBits(gain, 0x3f800000u);
    return this;
}

void SoundStateTrigger::Initialize(const unsigned& capacityWord) {
    samples.Resize(capacityWord);
    samples.Reset(0);
    StoreBits(delayRemaining, *reinterpret_cast<const Word*>(&activationDelay));
}

void SoundStateTrigger::Activate() {
    active = 1;
    StoreBits(holdRemaining, *reinterpret_cast<const Word*>(&releaseDelay));
}

void SoundStateTrigger::Deactivate() {
    active = 0;
    StoreBits(delayRemaining, *reinterpret_cast<const Word*>(&activationDelay));
}

void SoundStateTrigger::Update(unsigned sampleBits, unsigned elapsedBits) {
    auto* const average = &samples;
    average->Record(sampleBits);
    const float elapsed = __builtin_bit_cast(float, elapsedBits);
    reinterpret_cast<RefreshFn*>(reinterpret_cast<const unsigned*>(average->vtable)[1])(average);
    const float mean = samples.mean;
    lastValue = mean;
    const long double level =
        static_cast<long double>(mean) * gain;
    if (active == 0) {
        if (level > static_cast<long double>(activationThreshold) *
                        gain) {
            active = 1;
            holdRemaining = releaseDelay;
            return;
        }
        if (!(level > static_cast<long double>(gain) *
                          releaseThreshold)) {
            delayRemaining = activationDelay;
            return;
        }
        const long double left =
            static_cast<long double>(delayRemaining) - elapsed;
        delayRemaining = static_cast<float>(left);
        if (left < Zero()) {
            active = 1;
            holdRemaining = releaseDelay;
        }
        return;
    }
    if (static_cast<long double>(gain) *
            releaseThreshold <
        level) {
        holdRemaining = releaseDelay;
        return;
    }
    const long double left =
        static_cast<long double>(holdRemaining) - elapsed;
    holdRemaining = static_cast<float>(left);
    if (left < Zero()) {
        active = 0;
        delayRemaining = activationDelay;
    }
}

}  // namespace nfs::audio
#endif
