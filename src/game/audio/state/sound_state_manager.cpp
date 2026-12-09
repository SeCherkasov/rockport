#if defined(__x86_64__)
#include "game/audio/state/sound_state_manager.h"
namespace nfs::audio {
void SoundStateManager::Update(unsigned elapsed) { UpdateSoundState(*this,elapsed); }
void SoundStateManager::ReadinessFlags(char* flags) const { ReadSoundStateReadiness(*this,flags); }
void SoundStateManager::SelectState() { SelectSoundState(*this); }
void SoundStateManager::PushState(unsigned state) { PushSoundState(*this,state); }
}
#else
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/audio/state/sound_state_manager.h"
#include "game/audio/state/sound_state_computation.h"

#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
using Word = unsigned __attribute__((may_alias));
void StoreBits(float& target, unsigned word) {
    *reinterpret_cast<volatile Word*>(&target) = word;
}

unsigned RawBits(const float& value) { return *reinterpret_cast<const Word*>(&value); }
template<class T> T Read(const void* base, int offset) {
    T value;
    __builtin_memcpy(&value, static_cast<const unsigned char*>(base) + offset, sizeof value);
    return value;
}
template<class T> T At(const void* base, unsigned offset) { return Read<T>(base, offset); }
template<class T> T ReadAt(unsigned address) {
    unsigned where = address;
    asm("" : "+r"(where));
    return Read<T>(reinterpret_cast<const void*>(where), 0);
}
template<class T> T& Global(unsigned address) { return *::nfs::OpaqueAt<T>(address); }
float Constant(unsigned address) { return *reinterpret_cast<const float*>(address); }
float SquareRoot(float value) {
    float result;
    asm("fsqrt" : "=t"(result) : "0"(value));
    return result;
}
}

void SoundStateManager::Initialize(unsigned ownerWord) {

    owner = reinterpret_cast<void*>(ownerWord);

    StoreBits(triggers[0].releaseThreshold, __builtin_bit_cast(unsigned, 1.0f));
    StoreBits(triggers[0].activationThreshold, __builtin_bit_cast(unsigned, 3.0f));
    StoreBits(triggers[0].activationDelay, __builtin_bit_cast(unsigned, 0.5f));
    StoreBits(triggers[0].releaseDelay, __builtin_bit_cast(unsigned, 0.5f));
    StoreBits(triggers[0].gain, __builtin_bit_cast(unsigned, 1.0f));
    {
        const unsigned capacity = 0xf;
        triggers[0].samples.Resize(capacity);
    }
    triggers[0].samples.Reset(0);
    StoreBits(triggers[0].delayRemaining, RawBits(triggers[0].activationDelay));

    StoreBits(triggers[1].releaseThreshold, __builtin_bit_cast(unsigned, -1.0f));
    StoreBits(triggers[1].activationThreshold, __builtin_bit_cast(unsigned, -3.0f));
    StoreBits(triggers[1].activationDelay, __builtin_bit_cast(unsigned, 0.5f));
    StoreBits(triggers[1].releaseDelay, __builtin_bit_cast(unsigned, 0.5f));
    StoreBits(triggers[1].gain, __builtin_bit_cast(unsigned, -1.0f));
    {
        const unsigned capacity = 0xf;
        triggers[1].samples.Resize(capacity);
    }
    triggers[1].samples.Reset(0);
    StoreBits(triggers[1].delayRemaining, RawBits(triggers[1].activationDelay));

    StoreBits(triggers[2].releaseThreshold, 0u);
    StoreBits(triggers[2].activationThreshold, __builtin_bit_cast(unsigned, 1.0f));
    StoreBits(triggers[2].activationDelay, __builtin_bit_cast(unsigned, 0.4f));
    StoreBits(triggers[2].releaseDelay, __builtin_bit_cast(unsigned, 0.5f));
    StoreBits(triggers[2].gain, __builtin_bit_cast(unsigned, 1.0f));
    {
        const unsigned capacity = 3;
        triggers[2].samples.Resize(capacity);
    }
    triggers[2].samples.Reset(0);
    StoreBits(triggers[2].delayRemaining, RawBits(triggers[2].activationDelay));

    StoreBits(triggers[3].releaseThreshold, __builtin_bit_cast(unsigned, -0.1f));
    StoreBits(triggers[3].activationThreshold, __builtin_bit_cast(unsigned, -1.0f));
    StoreBits(triggers[3].activationDelay, __builtin_bit_cast(unsigned, 0.1f));
    StoreBits(triggers[3].releaseDelay, __builtin_bit_cast(unsigned, 0.5f));
    StoreBits(triggers[3].gain, __builtin_bit_cast(unsigned, -1.0f));
    {
        const unsigned capacity = 3;
        triggers[3].samples.Resize(capacity);
    }
    triggers[3].samples.Reset(0);
    StoreBits(triggers[3].delayRemaining, RawBits(triggers[3].activationDelay));

    StoreBits(triggers[4].releaseDelay, __builtin_bit_cast(unsigned, 0.5f));
    StoreBits(triggers[4].releaseThreshold, __builtin_bit_cast(unsigned, 80.0f));
    StoreBits(triggers[4].activationThreshold, __builtin_bit_cast(unsigned, 30.0f));
    StoreBits(triggers[4].activationDelay, __builtin_bit_cast(unsigned, 0.2f));
    StoreBits(triggers[4].gain, __builtin_bit_cast(unsigned, -1.0f));
    {
        const unsigned capacity = 2;
        triggers[4].samples.Resize(capacity);
    }
    triggers[4].samples.Reset(0);
    StoreBits(triggers[4].delayRemaining, RawBits(triggers[4].activationDelay));
}


// 0x004c4380: the shared arithmetic keeps both FSQRT results wide through
// subtraction. Resolve the borrowed motion fields anew after each trigger call.
void SoundStateManager::Update(unsigned carried) {
    struct Source final : SoundStateUpdateSource {
        SoundStateManager& state;
        explicit Source(SoundStateManager& value):state(value) {}
        const unsigned char* Record() const {
            return Read<const unsigned char*>(Read<const unsigned char*>(state.owner,0x14),0x34);
        }
        unsigned short Heading() override {return Read<unsigned short>(Record(),0x1cc);}
        SoundStateMotion Motion() override {
            const auto* record=Record();
            return {reinterpret_cast<const float*>(record+0x50),
                    reinterpret_cast<const float*>(record+0x70)};
        }
        unsigned SlipBits() override {return Read<unsigned>(state.owner,0x48);}
    } source(*this);
    UpdateSoundStateTriggers(triggers,source,carried);
    SelectState();
}

void SoundStateManager::PushState(unsigned state) {
    const unsigned stamp = Global<unsigned>(NFS_AT(bss_009142DC));
    const unsigned previous = currentState;
    stateTimestampBits = stamp;
    previousState = previous;
    currentState = state;
    stateChanged = 1;
}

void SoundStateManager::ReadinessFlags(char* result) const {
    result[1] = 0;

    const void* const measured = At<const void*>(
        At<const void*>(owner, 0x14), 0x34);
    const float x = At<float>(measured, 0x50);
    const float y = At<float>(measured, 0x54);
    const float z = At<float>(measured, 0x58);
    const float speed =
        SquareRoot(x * x + y * y + z * z) * Constant(NFS_AT_INT(sharedMilesPerHourPerMetrePerSecond));

    result[2] = speed < Constant(NFS_AT_INT(earlySharedFloatFive)) ? 1 : 0;
    result[3] = triggers[2].active != 0 ? 1 : 0;
    result[4] = triggers[3].active != 0 ? 1 : 0;
    result[5] = triggers[3].active != 0 && triggers[0].active != 0 ? 1 : 0;
    result[6] = triggers[3].active != 0 && triggers[1].active != 0 ? 1 : 0;
}

void SoundStateManager::SelectState() {
    char flags[8];
    stateChanged = 0u;
    ReadinessFlags(flags);

    const unsigned state = currentState;
    const float now = Global<float>(NFS_AT(bss_009142DC));
    const float since = __builtin_bit_cast(float, stateTimestampBits);

    switch (state) {
        case 0u:
            PushState(flags[1] != 0 ? 1 : 3);
            return;
        case 1u:
            if (flags[1] == 0) {
                PushState(3);
            }
            return;
        case 2u:
            if (flags[3] != 0) {
                PushState(3);
            }
            return;
        case 3u:
            // The state has to have stood for a second before anything can
            // take it. On the unordered outcome the original falls through,
            // which is what a plain less-than does here as well.
            if (now - 1.0f < since) {
                return;
            }
            if (flags[5] != 0) {
                PushState(5);
            } else if (flags[6] != 0) {
                PushState(6);
            } else if (flags[4] != 0) {
                PushState(4);
            } else if (flags[2] != 0) {
                PushState(2);
            }
            return;
        case 4u:
            if (now - 0.5f < since) {
                return;
            }
            if (flags[5] != 0) {
                PushState(5);
            } else if (flags[6] != 0) {
                PushState(6);
            } else if (flags[3] != 0 && flags[4] == 0) {
                PushState(3);
            }
            return;
        case 5u:
        case 6u: {
            // Both states selected this delay at 0x004BA8DC.
            constexpr float kTransitionWaitSeconds = 0.5f;
            if (now - kTransitionWaitSeconds < since) {
                return;
            }
            if (flags[4] != 0) {
                PushState(4);
            } else if (flags[3] != 0) {
                PushState(3);
            }
            return;
        }
        default:
            return;
    }
}

}  // namespace nfs::audio
#endif
