#if defined(__x86_64__)
#include "game/anim/blending/value_sampler.h"
#include <bit>
namespace nfs::anim {
unsigned char Sample_4a3190(void* self, float time, void* output, void* extra) {
    return SampleDeltaValue(*static_cast<DeltaValueSampler*>(self),time,output,static_cast<const unsigned*>(extra));
}
}
#else
#include "game/anim/blending/reverse_sample_policy.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/anim/legacy/class_008957c8.h"
#include "game/anim/blending/scalar_delta_track_tables.h"
#include "core/original_data/shared/objects.h"




// 0x004A3190 -- slot 6 of vtable_008957C8. thiscall, three stack arguments,
// `ret 0xC` at 0x004A31C0 and 0x004A37D2; the answer is a byte, and on the
// second of those it is always one.
//
// This is the delta-coded clip. The clip at +0x0C carries a key count as a
// word at +0x0C, a channel count as a word at +0x0E, the fraction width as a
// byte at +0x10, a trailing count as a byte at +0x11, the output ids as words
// at +0x04, and an optional table of key times at +0x08. The keys are packed
// from +0x14: one frame holds a row of sixteen-bit starting values followed by
// (1 << width) rows of one byte a channel, and the whole frame is padded to an
// even length -- `((((1 << width) + 1) * channels + 1) & ~1)` is the stride the
// original multiplies the frame number by at 0x004A32C0.
//
// The object keeps the decoded frame in the buffer at +0x18, the one after it
// in +0x24, the key it last stood on in +0x10, the key +0x24 holds in +0x1C,
// and the per-channel scale pairs in +0x2C -- sixteen bytes a channel, the
// starting pair at +0x00/+0x04 and the delta pair at +0x08/+0x0C.
//
// Walking is the same shape as the other clips: the key number is _ftol of the
// time, clamped or looked up in the time table from the cached position, and
// it splits at the fraction width into a frame and a step inside it. When
// +0x1C already names the key the two buffers swap. When the frame is the same
// one, the step is not zero, and 0x008EE4E4 does not forbid reusing it, the
// decoding starts from the step the buffer already stands on; otherwise the
// row of starting values is decoded afresh and the steps run from zero. Steps
// forwards add the byte deltas, steps backwards subtract them.
//
// The factor is the time measured between the two keys around it, one when
// there is no distance to measure. With it, the two buffers are blended into
// the output; without it, or on the last key, the first buffer is copied over
// as it stands -- and the original copies it as a word, which is why that goes
// through StoreWord.
//
// Blending has three shapes: +0x1C already naming the next key, the next key
// landing in a different frame (its starting row is decoded into +0x24), and
// the next key landing in the same frame (one more delta step into +0x24).
//
// The trailing values sit after every frame: their ids are words and their
// values are whole four-byte patterns, the two separated by a four-byte
// alignment. The original computes the address of the ids twice with the same
// arithmetic; it is written once here.
//
// A non-zero third argument sends the whole question to 0x00495110 instead,
// and the answer is whatever that leaves behind.

namespace nfs::anim {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x00495110 -- thiscall, three stack arguments, `ret 0xC`; answers in al.
using FilteredFn = unsigned char NFS_THISCALL(void* self, float time,
                                              void* output, void* extra);

constexpr auto kZero = NFS_DATA_LOCATION(sharedFloatZero);  // 0.0f


inline unsigned LoadWord(void* base, unsigned offset) {
    unsigned value;
    __builtin_memcpy(&value, static_cast<unsigned char*>(base) + offset,
                     sizeof value);
    return value;
}

inline unsigned FrameStride(int shift, int channels) {
    return (((1u << shift) + 1u) * static_cast<unsigned>(channels) + 1u) & ~1u;
}

inline unsigned char* AlignUp(unsigned char* cursor, unsigned added,
                              unsigned mask) {
    const unsigned raw = reinterpret_cast<unsigned>(cursor) + added;
    return reinterpret_cast<unsigned char*>(raw & mask);
}

}  // namespace

unsigned char NFS_THISCALL Sample_4a3190(void* self, float time, void* output,
                                         void* extra) {
    auto* const blend = static_cast<::nfs::anim::Class_008957C8*>(self);
    if (blend->field_18 == nullptr) {
        ScalarDeltaTrackTables::InitializeBuffers(self);
    }

    if (extra != nullptr) {
        return ::nfs::CodeAt<FilteredFn>(0x00495110u)(self, time, output, extra);
    }

    if (At<int>(self, 0x28) != 0) {
        At<int>(self, 0x10) = -1;
        At<int>(self, 0x1c) = -1;
        At<int>(self, 0x28) = 0;
    }

    void* const clip = At<void*>(self, 0x0c);
    const int key = ::nfs::math::IntegerConversion::ToInt32FromFloat(static_cast<float>(time));
    unsigned short* const times = At<unsigned short*>(clip, 0x08);

    int index;
    if (times == nullptr) {
        if (key < 0) {
            index = 0;
        } else {
            const int keys = At<unsigned short>(clip, 0x0c);
            index = (key < keys) ? key : (keys - 1);
        }
    } else if (key < static_cast<int>(times[0])) {
        index = 0;
    } else {
        int cursor = At<int>(self, 0x10);
        cursor = (cursor < 1) ? 0 : (cursor - 1);
        unsigned short* walk = times + cursor;
        if (static_cast<int>(*walk) > key) {
            if (cursor > 0) {
                unsigned short* back = walk;
                for (;;) {
                    if (static_cast<int>(*back) <= key) {
                        break;
                    }
                    --cursor;
                    --back;
                    if (cursor <= 0) {
                        break;
                    }
                }
            }
        } else {
            const int last = static_cast<int>(At<unsigned short>(clip, 0x0c)) - 2;
            if (cursor < last) {
                ++walk;
                for (;;) {
                    if (static_cast<int>(*walk) > key) {
                        break;
                    }
                    ++cursor;
                    ++walk;
                    if (cursor >= last) {
                        break;
                    }
                }
            }
        }
        index = cursor + 1;
    }

    const int shift = At<unsigned char>(clip, 0x10);
    const int fieldMask = static_cast<int>(0x7fffffffu >> (31 - shift));
    const int frame = index >> shift;
    const int step = fieldMask & index;
    const int cached = At<int>(self, 0x10);
    const int cachedFrame = cached >> shift;
    const int channels = At<unsigned short>(clip, 0x0e);

    unsigned char* const rowBase = static_cast<unsigned char*>(clip) +
                                   FrameStride(shift, channels) * frame +
                                   channels * 12 + 0x14;

    bool rewound = false;
    if (index < cached) {
        rewound = ::nfs::anim::AllowCachedFrameWhenRewinding() == 0;
    }

    const int held = At<int>(self, 0x1c);
    if (index == held) {
        void* const first = blend->field_18;
        void* const second = blend->field_24;
        blend->field_18 = second;
        blend->field_24 = first;
        At<int>(self, 0x10) = held;
        At<int>(self, 0x1c) = -1;
    } else {
        int from;
        if (cached != -1 && frame == cachedFrame && step != 0 && !rewound) {
            from = cached & fieldMask;
        } else {
            for (int channel = 0; channel < channels; ++channel) {
                const int packed =
                    *reinterpret_cast<unsigned short*>(rowBase + channel * 2);
                unsigned char* const scale =
                    At<unsigned char*>(self, 0x2c) + channel * 0x10;
                volatile float out = static_cast<float>(
                    static_cast<long double>(packed) *
                        static_cast<long double>(At<float>(scale, 0x04)) +
                    static_cast<long double>(At<float>(scale, 0x00)));
                At<float>(blend->field_18, channel * 4) = out;
            }
            from = 0;
        }

        if (from < step) {
            unsigned char* delta = rowBase + (from + 2) * channels;
            int left = step - from;
            do {
                for (int channel = 0; channel < channels; ++channel) {
                    const int packed = delta[channel];
                    unsigned char* const scale =
                        At<unsigned char*>(self, 0x2c) + channel * 0x10;
                    float* const cell =
                        &At<float>(blend->field_18, channel * 4);
                    volatile float out = static_cast<float>(
                        static_cast<long double>(packed) *
                            static_cast<long double>(At<float>(scale, 0x0c)) +
                        static_cast<long double>(At<float>(scale, 0x08)) +
                        static_cast<long double>(*cell));
                    *cell = out;
                }
                delta += channels;
                --left;
            } while (left != 0);
        } else if (from > step) {
            unsigned char* delta = rowBase + (from + 1) * channels;
            const int lowest = from - 1;
            if (lowest >= step) {
                int left = lowest - step + 1;
                do {
                    for (int channel = 0; channel < channels; ++channel) {
                        const int packed = delta[channel];
                        unsigned char* const scale =
                            At<unsigned char*>(self, 0x2c) + channel * 0x10;
                        float* const cell =
                            &At<float>(blend->field_18, channel * 4);
                        volatile float out = static_cast<float>(
                            static_cast<long double>(*cell) -
                            (static_cast<long double>(packed) *
                                 static_cast<long double>(At<float>(scale, 0x0c)) +
                             static_cast<long double>(At<float>(scale, 0x08))));
                        *cell = out;
                    }
                    delta -= channels;
                    --left;
                } while (left != 0);
            }
        }
    }

    At<int>(self, 0x10) = index;

    const int nextIndex = index + 1;
    float factor = 1.0f;
    bool measured;
    if (times == nullptr) {
        measured =
            !(static_cast<long double>(time) == static_cast<long double>(key));
        if (measured) {
            volatile float rounded = static_cast<float>(
                static_cast<long double>(time) - static_cast<long double>(key));
            factor = rounded;
        }
    } else if (index == 0) {
        measured = !(static_cast<long double>(time) ==
                     static_cast<long double>(Global<float>(NFS_LOCATION_ADDRESS(kZero))));
        if (measured) {
            const int first = times[0];
            volatile float rounded = static_cast<float>(
                static_cast<long double>(time) /
                static_cast<long double>(first));
            factor = rounded;
        }
    } else {
        const int low = times[index - 1];
        measured =
            !(static_cast<long double>(time) == static_cast<long double>(low));
        if (measured) {
            const int high = times[index];
            volatile float rounded = static_cast<float>(
                (static_cast<long double>(time) -
                 static_cast<long double>(low)) /
                (static_cast<long double>(high) -
                 static_cast<long double>(low)));
            factor = rounded;
        }
    }

    unsigned short* const identifiers = At<unsigned short*>(clip, 0x04);
    unsigned char* const sink = static_cast<unsigned char*>(output);

    if (measured &&
        index < static_cast<int>(At<unsigned short>(clip, 0x0c)) - 1) {
        const int nextFrame = nextIndex >> shift;
        unsigned char* const nextRow =
            static_cast<unsigned char*>(clip) +
            FrameStride(At<unsigned char>(clip, 0x10),
                        At<unsigned short>(clip, 0x0e)) *
                nextFrame +
            At<unsigned short>(clip, 0x0e) * 12 + 0x14;

        if (nextIndex == At<int>(self, 0x1c)) {
            for (int channel = 0; channel < channels; ++channel) {
                float* const cell =
                    &At<float>(blend->field_18, channel * 4);
                const float ahead = At<float>(blend->field_24, channel * 4);
                const unsigned id = identifiers[channel];
                volatile float out = static_cast<float>(
                    (static_cast<long double>(ahead) -
                     static_cast<long double>(*cell)) *
                        static_cast<long double>(factor) +
                    static_cast<long double>(*cell));
                At<float>(sink, id * 4) = out;
            }
        } else {
            if (nextFrame != frame) {
                for (int channel = 0; channel < channels; ++channel) {
                    const int packed = *reinterpret_cast<unsigned short*>(
                        nextRow + channel * 2);
                    unsigned char* const scale =
                        At<unsigned char*>(self, 0x2c) + channel * 0x10;
                    volatile float ahead = static_cast<float>(
                        static_cast<long double>(packed) *
                            static_cast<long double>(At<float>(scale, 0x04)) +
                        static_cast<long double>(At<float>(scale, 0x00)));
                    At<float>(blend->field_24, channel * 4) = ahead;

                    float* const cell =
                        &At<float>(blend->field_18, channel * 4);
                    const float held2 =
                        At<float>(blend->field_24, channel * 4);
                    const unsigned id = identifiers[channel];
                    volatile float out = static_cast<float>(
                        (static_cast<long double>(held2) -
                         static_cast<long double>(*cell)) *
                            static_cast<long double>(factor) +
                        static_cast<long double>(*cell));
                    At<float>(sink, id * 4) = out;
                }
            } else {
                unsigned char* const delta = nextRow + (step + 2) * channels;
                for (int channel = 0; channel < channels; ++channel) {
                    const int packed = delta[channel];
                    unsigned char* const scale =
                        At<unsigned char*>(self, 0x2c) + channel * 0x10;
                    volatile float ahead = static_cast<float>(
                        static_cast<long double>(packed) *
                            static_cast<long double>(At<float>(scale, 0x0c)) +
                        static_cast<long double>(At<float>(scale, 0x08)) +
                        static_cast<long double>(
                            At<float>(blend->field_18, channel * 4)));
                    At<float>(blend->field_24, channel * 4) = ahead;

                    float* const cell =
                        &At<float>(blend->field_18, channel * 4);
                    const float held2 =
                        At<float>(blend->field_24, channel * 4);
                    const unsigned id = identifiers[channel];
                    volatile float out = static_cast<float>(
                        (static_cast<long double>(held2) -
                         static_cast<long double>(*cell)) *
                            static_cast<long double>(factor) +
                        static_cast<long double>(*cell));
                    At<float>(sink, id * 4) = out;
                }
            }
            At<int>(self, 0x1c) = nextIndex;
        }
    } else {
        for (int channel = 0; channel < channels; ++channel) {
            const unsigned id = identifiers[channel];
            ::nfs::StoreWord(sink, id * 4,
                             LoadWord(blend->field_18, channel * 4));
        }
    }

    const int trailing = At<unsigned char>(clip, 0x11);
    if (trailing != 0) {
        const int keys = At<unsigned short>(clip, 0x0c);
        const int width = At<unsigned char>(clip, 0x10);
        const int lanes = At<unsigned short>(clip, 0x0e);

        unsigned char* cursor =
            static_cast<unsigned char*>(clip) +
            FrameStride(width, lanes) * static_cast<unsigned>(keys >> width) +
            lanes * 12 + 0x14;

        const int spare = static_cast<int>(0x7fffffffu >> (31 - width)) & keys;
        if (spare > 0) {
            cursor = AlignUp(
                cursor,
                static_cast<unsigned>((spare + 1) *
                                      At<unsigned short>(clip, 0x0e)) + 1u,
                ~1u);
        }
        if (At<unsigned short>(clip, 0x0e) == 0) {
            cursor = AlignUp(cursor, 1u, ~1u);
        }

        unsigned char* values =
            AlignUp(cursor, static_cast<unsigned>(trailing * 2) + 3u, ~3u);

        int taken = 0;
        do {
            const unsigned id = *reinterpret_cast<unsigned short*>(cursor);
            ::nfs::StoreWord(sink, id * 4, LoadWord(values, 0));
            cursor += 2;
            values += 4;
            ++taken;
        } while (taken < static_cast<int>(At<unsigned char>(clip, 0x11)));
    }

    return 1;
}

}  // namespace nfs::anim

NFS_BIND_CODE(0x004a3190, nfs::anim::Sample_4a3190);
NFS_DIAGNOSTIC_CODE(0x004a3190, nfs::anim::Sample_4a3190);

#endif
