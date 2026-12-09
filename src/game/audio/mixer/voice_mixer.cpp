#include "game/audio/voices/audio_voice_lane_storage.h"
#include "game/audio/mixer/mixer_lifecycle.h"
#include "game/audio/sources/word_sample_source.h"
#include "game/audio/mixer/voice_mixer.h"
#include "game/audio/formats/packed_integer.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

namespace nfs::math {
void AddWeightedRamp(float first, float last, const void* weights, void* totals);
}
namespace nfs::audio {
void ZeroFill_822050(void* buffer, int bytes);

namespace {
template<class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template<class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

using MixFn = void(int samples, float gain, void* source, void* destination);
using DriveFn = void(void* handler, int samples, void* first, void* second,
                     int channel);
} // namespace

// All gain/ramp/spill-map work remains within one stage. No new floating-point
// argument or return carries a partial expression across the stage boundary.
void VoiceMixer::MixVoiceChannels(void* voice, int samples, void* first,
                                  void* weights, void** buffers, int* taken) {
    const int channelCount =
        static_cast<int>(NFS_OBJ(bss_009C2319));

    for (int channel = 0; channel < channelCount; ++channel) {
        if (taken[channel] != 0) {
            continue;
        }

        const unsigned gainOffset =
            0x68u + static_cast<unsigned>(channel) * 4u;
        void* const handler =
            At<void**>(voice, 0x40)[channel + 1];
        if (handler == nullptr) {
            continue;
        }

        // 0x00820E92: a flat table, so the object goes on the stack.
        (*reinterpret_cast<DriveFn**>(handler))(
            handler, samples, first, weights, channel + 1);

        const float gain = At<float>(voice, gainOffset);
        if (At<int>(voice, 0x80) == 1) {
            ::nfs::math::AddWeightedRamp(
                At<float>(voice, gainOffset - 0x18), gain, weights,
                buffers[channel]);
            Global<MixFn*>(NFS_AT(bss_009C2524))(
                samples - 0x10, gain,
                static_cast<unsigned char*>(weights) + 0x40,
                static_cast<unsigned char*>(buffers[channel]) + 0x40);
        } else {
            Global<MixFn*>(NFS_AT(bss_009C2524))(samples, gain, weights,
                                        buffers[channel]);
        }

        taken[channel] = 1;

        // 0x00820F0B: six bytes a row.
        const int row =
            channel +
            6 * (channelCount + 6 * At<int>(voice, 0x48) - 7);
        const signed char* const map =
            reinterpret_cast<const signed char*>(
                NFS_ADDR(AudioVoiceLaneState().mixRoutes) + static_cast<unsigned>(row) * 6u);

        for (int step = 0; step < channelCount; ++step) {
            const int target = map[step];
            if (target < 0) {
                continue;
            }
            if (At<int>(voice, 0x80) == 1) {
                ::nfs::math::AddWeightedRamp(
                    At<float>(voice, gainOffset - 0x18), gain, weights,
                    buffers[target]);
                Global<MixFn*>(NFS_AT(bss_009C2524))(
                    samples - 0x10, gain,
                    static_cast<unsigned char*>(weights) + 0x40,
                    static_cast<unsigned char*>(buffers[map[step]]) +
                        0x40);
            } else {
                // The steady arm carries the gain of the slot it is
                // standing on, not the channel's own.
                Global<MixFn*>(NFS_AT(bss_009C2524))(
                    samples,
                    At<float>(voice,
                              0x68u + static_cast<unsigned>(step) * 4u),
                    weights, buffers[target]);
            }
            taken[map[step]] = 1;
        }

        // 0x00820FC3: the new gain becomes the old one, by word.
        if (At<int>(voice, 0x80) == 1) {
            unsigned bits;
            __builtin_memcpy(
                &bits,
                static_cast<unsigned char*>(voice) + gainOffset, 4);
            ::nfs::StoreWord(voice, gainOffset - 0x18, bits);
        }
    }
}

// 0x00820DA3: one scratch array for the entire pass, reset for each voice.
void VoiceMixer::Mix(int samples) {
    int taken[6];

    // 0x00820DAF: stepped first, tested after.
    Global<int>(NFS_AT(bss_009C22F8)) = Global<int>(NFS_AT(bss_009C22F8)) + 1;
    const bool spent = Global<int>(NFS_AT(bss_009C22F8)) >= 0xbb8;

    void* const first = Global<void*>(NFS_ADDR(MixerWorkingSetState().scratch.aligned[0]));
    void* const weights = Global<void*>(NFS_ADDR(MixerWorkingSetState().scratch.aligned[1]));
    if (spent) {
        return;
    }

    const int entryCount = Global<int>(NFS_ADDR(AudioVoiceLaneState().channelCount));
    // Keep the opaque base: GCC can rebase the indexed load by one word
    // before the buffer array, within the same working set.
    void** const buffers = ::nfs::OpaqueAt<void*>(NFS_ADDR(MixerWorkingSetState().voiceBuffers));

    for (int entry = 0; entry < entryCount; ++entry) {
        void* voice = Global<void**>(NFS_AT(bss_009C22FC))[entry];
        if (voice == nullptr) {
            continue;
        }

        do {
            void* const next = At<void*>(voice, 0x0);

            ZeroFill_822050(taken, 0x18);

            const unsigned char* const header =
                static_cast<unsigned char*>(voice) +
                static_cast<unsigned>(At<int>(voice, 0x48)) * 4u + 8u;
            if (ReadSignedBigEndian(header, 4) == 0) {
                At<int>(voice, 0x80) = 0;
                voice = next;
                continue;
            }

            // 0x00820E2B.
            WordSampleSource::Bind(
                At<void**>(voice, 0x3c)[At<int>(voice, 0x4c)],
                reinterpret_cast<unsigned>(Global<void**>(NFS_AT(bss_009C22F4))[entry]));

            MixVoiceChannels(voice, samples, first, weights, buffers, taken);

            At<int>(voice, 0x80) = 0;
            voice = next;
        } while (voice != nullptr);

        // 0x00820FFF.
        ZeroFill_822050(
            Global<void**>(NFS_AT(bss_009C22F4))[entry], samples * 4);
    }
}

} // namespace nfs::audio

NFS_BIND_CODE(0x00820da3, nfs::audio::VoiceMixer::Mix);
NFS_DIAGNOSTIC_CODE(0x00820da3, nfs::audio::VoiceMixer::Mix);
