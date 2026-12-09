#include "game/audio/voices/audio_voice_lane_storage.h"
#include "game/audio/mixer/mixer_lifecycle.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
int RampChannelSettings_822990(void* record);
void ZeroFill_822050(void*, int);
}  // namespace nfs::audio



// 0x00823104, 696 bytes, cdecl -- `push ebp; mov ebp,esp` and a bare `ret`,
// so nothing is cleaned by the callee. Two stack words are read, `[ebp+0x8]`
// (an array of pointers, one per output channel) and `[ebp+0xc]` (a count of
// samples). One caller, 0x008233BC.
//
// Five passes over the mixer's tables, in this order.
//
// 1. 0x0082310A. For every live entry of the table at 0x009C2324 -- the count
//    is the signed int at 0x0090BD18 -- the matching float of the array the
//    pointer at 0x009C2444 leads to is spread down its ramp by 0x008226B4,
//    unless it is exactly zero. The test is `fucompp` with mask 0x44 and `jnp`
//    (0x00823133), so only "equal" skips the call and a not-a-number is spread
//    like any other value, which is what `!= 0.0f` does in C++ as well.
//
// 2. 0x0082315F. For every channel -- the count is the byte at 0x009C2319 --
//    the buffer at 0x009C2410[i] is zeroed for `samples * 4` bytes by
//    0x00822050, and the float at 0x009C242C[i], when not zero, is spread down
//    the same buffer's ramp.
//
// 3. 0x008231B1. Over the records at the pointer in 0x009C2520, stride 0x5C,
//    as many as the byte at 0x009C2318 counts. A record whose first byte is not
//    2 is skipped. A record whose second byte is set is first asked, through
//    0x00822990, how many samples it has already delivered; that many are taken
//    off this call's count and the byte is cleared. With samples left to do,
//    the record's source at `+0x40` is driven through the first slot of its own
//    flat table (`call DWORD PTR [ecx]` at 0x00823203, and ecx is pushed as the
//    first argument too, so the table is flat and the object goes on the
//    stack). A negative answer retires the record through 0x008230F4 and a zero
//    answer just ends it; a positive answer is a sample count, and the last of
//    the samples is remembered at the record's `+0x3C`. Then the record's own
//    per-channel gains at `+0x1C` and its per-entry gains through `+0x38` are
//    mixed into the same output buffers by the routine whose address stands in
//    0x009C2524, each with the buffer advanced by the samples already
//    delivered. Both gain loops use the same mask 0x44 / `jnp` zero test.
//
//    MSVC reduces the two inner walks to base differences -- `[ebp-0xc]` is
//    0x009C23F4 less the record and the index rides in edi (0x0082323E) -- and
//    the address that comes out is 0x009C2410 plus four times the channel, that
//    is the same array pass 2 walks. It is written that way here.
//
// 4. 0x00823308. The hook at 0x009C2320, when set, is called with the sample
//    count; then every channel's output is handed to its two consumers. The
//    entry at 0x009C2460[i], when set, gets one call of its own before the
//    consumer at 0x009C2448[i] gets a second; with nothing there, the consumer
//    is called once and with the caller's own buffer as the fourth argument
//    instead of the shared one. Both take five stack words -- the fifth, a
//    zero, is pushed once at 0x00823348 above the branch and serves both arms,
//    which is why the two `add esp` differ by one word and not by five.
//
// 5. 0x00823397. When either flag at 0x009C2251 or 0x009C2254 is set, the pair
//    of arguments is passed on to whatever stands in 0x009C2530.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x008226B4, bare `ret`, cdecl, two stack words. Ours as
// nfs::math::SpreadValueDownRamp, hence CodeAt.
using SpreadFn = void(void* source, void* destination);

// 0x00822050, cdecl, two stack words. Ours as nfs::audio::ZeroFill_822050,
// hence CodeAt.
using ZeroFillFn = void(void* buffer, int bytes);

// 0x00822990, bare `ret`, cdecl, one stack word, an int. Not restored.
using DeliveredFn = int(void* record);

// The first slot of the source's flat table (0x00823203): five stack words, the
// object among them, and the answer is a sample count.
using DriveFn = int(void* source, int samples, void* first, void* second,
                    int zero);

// 0x009C2524: the mixer's accumulate step, five... four stack words -- a sample
// count, a gain pushed as a float into a reserved slot, the shared buffer and
// the destination.
using MixFn = void(int samples, float gain, void* shared, void* destination);

// The consumer slots of pass 4 (0x0082335A, 0x0082336D, 0x00823380): five stack
// words each, the object first and also in the register the table is read
// through, so the table is flat.
using ConsumeFn = void(void* consumer, int samples, void* first, void* second,
                       int zero);

// 0x009C2530: two stack words, the two the body was given.
using TailFn = void(void* channels, int samples);

}  // namespace

void SpreadFrame_823104(void* channels, int samples) {
    // 1. 0x0082310A.
    for (int entry = 0; entry < Global<int>(NFS_ADDR(AudioVoiceLaneState().channelCount)); ++entry) {
        if (Global<int*>(NFS_AT(bss_009C2324))[entry] == 0) {
            continue;
        }
        float* const level = Global<float*>(NFS_ADDR(MixerWorkingSetState().streamLevels)) + entry;
        if (*level != 0.0f) {
            ::nfs::CodeAt<SpreadFn>(0x008226b4u)(
                level, Global<void**>(NFS_AT(bss_009C22F4))[entry]);
        }
    }

    const int channelCount =
        static_cast<int>(NFS_OBJ(bss_009C2319));

    // 2. 0x0082315F.
    void** const buffers = reinterpret_cast<void**>(NFS_ADDR(MixerWorkingSetState().voiceBuffers));
    float* const gains = reinterpret_cast<float*>(NFS_ADDR(MixerWorkingSetState().gains));
    for (int channel = 0; channel < channelCount; ++channel) {
        ::nfs::Named<ZeroFillFn>(&::nfs::audio::ZeroFill_822050)(buffers[channel], samples * 4);
        if (gains[channel] != 0.0f) {
            ::nfs::CodeAt<SpreadFn>(0x008226b4u)(&gains[channel],
                                                 buffers[channel]);
        }
    }

    // 3. 0x008231B1.
    const int recordCount =
        static_cast<int>(NFS_OBJ(bss_009C2318));
    for (int slot = 0; slot < recordCount; ++slot) {
        void* const record = Global<unsigned char*>(NFS_ADDR(MixerWorkingSetState().recordTable)) +
                             static_cast<unsigned>(slot) * 0x5cu;
        if (At<unsigned char>(record, 0x0) != 2) {
            continue;
        }

        int done = 0;
        int wanted = samples;
        if (At<unsigned char>(record, 0x1) != 0) {
            done = ::nfs::Named<DeliveredFn>(&::nfs::audio::RampChannelSettings_822990)(record);
            wanted = samples - done;
            At<unsigned char>(record, 0x1) = 0;
        }
        if (wanted == 0) {
            continue;
        }

        void* const source = At<void*>(record, 0x40);
        const int made = (*reinterpret_cast<DriveFn**>(source))(
            source, wanted, Global<void*>(NFS_ADDR(MixerWorkingSetState().scratch.aligned[0])),
            Global<void*>(NFS_ADDR(MixerWorkingSetState().scratch.aligned[1])), 0);
        if (made < 0) {
            MixerLifecycle::RetireRecord(slot);
            continue;
        }
        if (made == 0) {
            continue;
        }

        // 0x00823225.
        At<float>(record, 0x3c) =
            Global<float*>(NFS_ADDR(MixerWorkingSetState().scratch.aligned[1]))[made - 1];

        // 0x0082323E: the record's own gain per channel.
        for (int channel = 0; channel < channelCount; ++channel) {
            const float gain =
                At<float>(record, 0x1c + static_cast<unsigned>(channel) * 4u);
            if (gain == 0.0f) {
                continue;
            }
            void* const destination =
                static_cast<unsigned char*>(buffers[channel]) + done * 4;
            Global<MixFn*>(NFS_AT(bss_009C2524))(made, gain,
                                        Global<void*>(NFS_ADDR(MixerWorkingSetState().scratch.aligned[1])),
                                        destination);
        }

        // 0x00823291: the same again for the live entries of pass 1.
        for (int entry = 0; entry < Global<int>(NFS_ADDR(AudioVoiceLaneState().channelCount)); ++entry) {
            if (Global<int*>(NFS_AT(bss_009C2324))[entry] == 0) {
                continue;
            }
            const float gain = At<float*>(record, 0x38)[entry];
            if (gain == 0.0f) {
                continue;
            }
            void* const destination =
                static_cast<unsigned char*>(
                    Global<void**>(NFS_AT(bss_009C22F4))[entry]) + done * 4;
            Global<MixFn*>(NFS_AT(bss_009C2524))(made, gain,
                                        Global<void*>(NFS_ADDR(MixerWorkingSetState().scratch.aligned[1])),
                                        destination);
            Global<int>(NFS_AT(bss_009C22F8)) = 0;
        }
    }

    // 4. 0x00823308.
    void (*const hook)(int) = Global<void (*)(int)>(NFS_AT(bss_009C2320));
    if (hook != nullptr) {
        hook(samples);
    }

    void** const seconds = reinterpret_cast<void**>(NFS_ADDR(MixerWorkingSetState().voiceLists));
    void** const firsts = reinterpret_cast<void**>(NFS_ADDR(MixerWorkingSetState().channelFilters));
    for (int channel = 0; channel < channelCount; ++channel) {
        void* const owned = static_cast<void**>(channels)[channel];
        void* const consumer = seconds[channel];
        if (firsts[channel] != nullptr) {
            void* const front = firsts[channel];
            (*reinterpret_cast<ConsumeFn**>(front))(
                front, samples, buffers[channel],
                Global<void*>(NFS_ADDR(MixerWorkingSetState().scratch.aligned[0])), 0);
            (*reinterpret_cast<ConsumeFn**>(consumer))(
                consumer, samples, Global<void*>(NFS_ADDR(MixerWorkingSetState().scratch.aligned[0])), owned, 0);
        } else {
            (*reinterpret_cast<ConsumeFn**>(consumer))(
                consumer, samples, buffers[channel], owned, 0);
        }
    }

    // 5. 0x00823397.
    if (Global<unsigned char>(NFS_AT(bss_009C2251)) != 0 ||
        Global<int>(NFS_AT(bss_009C2254)) != 0) {
        Global<TailFn*>(NFS_AT(bss_009C2530))(channels, samples);
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00823104, nfs::audio::SpreadFrame_823104);
NFS_DIAGNOSTIC_CODE(0x00823104, nfs::audio::SpreadFrame_823104);
