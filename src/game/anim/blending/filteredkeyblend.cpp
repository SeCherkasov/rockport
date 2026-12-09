#if defined(__x86_64__)
#include "game/anim/blending/value_sampler.h"
#include <bit>
namespace nfs::anim {
unsigned char Sample_495110(void* self, float time, void* output, void* extra) {
    return SampleDeltaValue(*static_cast<DeltaValueSampler*>(self),time,output,static_cast<const unsigned*>(extra));
}
}
#else
#include "game/anim/blending/reverse_sample_policy.h"
#include "game/math/scalar/integer_conversion.h"
// 0x00495110 -- the delta-coded clip walked with a channel filter. thiscall,
// three stack arguments, `ret 0xC` at 0x00495934; the answer is a byte and on
// that one exit it is always one.
//
// This is 0x004A3190 with a fourth word of state. That body sends the whole
// question here whenever its own third argument is not zero, and the argument
// it hands over is a bit table: one bit a slot, tested as
// `table[slot >> 5] & (1 << (slot & 0x1F))`, and a slot is an output
// identifier divided by twelve. Nothing that the table refuses is decoded at
// all -- the filter sits inside every loop, not over the answer.
//
// The clip is the one 0x004A3190 describes: a key count as a word at +0x0C, a
// channel count as a word at +0x0E, the fraction width as a byte at +0x10, a
// trailing count as a byte at +0x11, the output identifiers as words at +0x04,
// and an optional table of key times at +0x08. Keys are packed from +0x14: a
// row of sixteen-bit starting values, then (1 << width) rows of one byte a
// channel, the whole frame padded to an even length. The object keeps the
// decoded frame at +0x18, the one after it at +0x24, the key it stands on at
// +0x10, the key +0x24 holds at +0x1C and the per-channel scale pairs at +0x2C,
// sixteen bytes a channel.
//
// What +0x28 holds differs, and that is the whole of the state this body adds:
// 0x004A3190 keeps a zero there and clears it, while here the table itself is
// kept, and a table that is not the one last seen throws both cached keys away
// (0x0049511E..0x00495130). The two bodies therefore invalidate each other
// through the same field, which is what lets a caller alternate between them.
//
// The slot numbers are read once, before any decoding, into a byte apiece of
// the eighty-byte area the original keeps at [esp+0x40] (0x00495242). Every
// later test reads that area, and in three of the loops MSVC walks it by the
// difference between its base and the row cursor -- the same byte either way.
//
// Two readings were chosen here and are worth naming.
//
// The first is that the reuse test at 0x0049529E has three parts, not four:
// the cached key is not -1, its frame is the frame asked for, and the walk is
// not a rewind. 0x004A3190 has a fourth -- the step inside the frame is not
// zero -- and this body does not; a step of zero therefore continues from the
// buffer instead of decoding the starting row afresh. The instruction is
// simply absent between 0x004952AB and 0x004952AD, so the shorter test is what
// is written.
//
// The second is the rewind gate itself: `dl` is set only when the key asked
// for is below the cached one and 0x008EE4E4 reads zero (0x0049526A), and the
// original computes it before the swap test even though only the branch past
// the swap uses it.
//
// The blend factor is measured between the two keys around the time, and the
// three comparisons behind it are all `test ah,0x44` with `jnp` (0x004954EF,
// 0x0049551D, 0x0049555A): of the four answers of `fucompp` only "equal"
// leaves one bit in the mask, so only "equal" takes the jump. An unordered
// time is therefore measured, not skipped, and the factor it produces is the
// factor the original produces.
//
// Without a factor, or on the last key, the first buffer is copied over as it
// stands -- and the original copies it as a word (0x004957D9), which is why
// that goes through StoreWord.
//
// The trailing values sit after every frame. The original computes the address
// of their identifiers twice with the same arithmetic, at 0x004957FB and at
// 0x00495854; it is written once here. Their slot number is the same
// identifier divided by twelve, but taken from the word itself rather than
// from the byte area.

#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/anim/legacy/class_008957c8.h"
#include "core/original_data/shared/objects.h"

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

constexpr auto kZero = NFS_DATA_LOCATION(sharedFloatZero);  // 0.0f

// The area the original keeps at [esp+0x40]: what is left of the frame the
// prologue reserves with `sub esp,0x80`, one byte a channel.
constexpr unsigned kSlotArea = 80u;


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

inline bool Wanted(const unsigned* table, unsigned slot) {
    return (table[slot >> 5] & (1u << (slot & 0x1fu))) != 0u;
}

}  // namespace

unsigned char NFS_THISCALL Sample_495110(void* self, float time, void* output,
                                         const unsigned* table) {
    auto* const obj = static_cast<Class_008957C8*>(self);
    if (obj->field_28 != table) {
        obj->field_10 = -1;
        obj->field_1c = -1;
        obj->field_28 = table;
    }

    void* const clip = obj->field_c;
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
        int cursor = obj->field_10;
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
            const int last =
                static_cast<int>(At<unsigned short>(clip, 0x0c)) - 2;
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
    const int cached = obj->field_10;
    const int cachedFrame = cached >> shift;
    const int channels = At<unsigned short>(clip, 0x0e);

    unsigned char* const rowBase = static_cast<unsigned char*>(clip) +
                                   FrameStride(shift, channels) * frame +
                                   channels * 12 + 0x14;

    unsigned char slots[kSlotArea];
    for (int channel = 0; channel < channels; ++channel) {
        const unsigned identifier =
            At<unsigned short*>(clip, 0x04)[channel];
        slots[channel] = static_cast<unsigned char>(identifier / 12u);
    }

    bool rewound = false;
    if (index < cached) {
        rewound = ::nfs::anim::AllowCachedFrameWhenRewinding() == 0;
    }

    const int held = obj->field_1c;
    if (index == held) {
        void* const first = obj->field_18;
        void* const second = obj->field_24;
        obj->field_18 = second;
        obj->field_24 = first;
        obj->field_10 = held;
        obj->field_1c = -1;
    } else {
        int from;
        if (cached != -1 && frame == cachedFrame && !rewound) {
            from = cached & fieldMask;
        } else {
            for (int channel = 0; channel < channels; ++channel) {
                if (Wanted(table, slots[channel])) {
                    const int packed = *reinterpret_cast<unsigned short*>(
                        rowBase + channel * 2);
                    unsigned char* const scale =
                        obj->field_2c + channel * 0x10;
                    volatile float out = static_cast<float>(
                        static_cast<long double>(packed) *
                            static_cast<long double>(At<float>(scale, 0x04)) +
                        static_cast<long double>(At<float>(scale, 0x00)));
                    At<float>(obj->field_18, channel * 4) = out;
                }
            }
            from = 0;
        }

        if (from < step) {
            unsigned char* delta = rowBase + (from + 2) * channels;
            int left = step - from;
            do {
                for (int channel = 0; channel < channels; ++channel) {
                    if (Wanted(table, slots[channel])) {
                        const int packed = delta[channel];
                        unsigned char* const scale =
                            obj->field_2c + channel * 0x10;
                        float* const cell =
                            &At<float>(obj->field_18, channel * 4);
                        volatile float out = static_cast<float>(
                            static_cast<long double>(packed) *
                                static_cast<long double>(
                                    At<float>(scale, 0x0c)) +
                            static_cast<long double>(At<float>(scale, 0x08)) +
                            static_cast<long double>(*cell));
                        *cell = out;
                    }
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
                        if (Wanted(table, slots[channel])) {
                            const int packed = delta[channel];
                            unsigned char* const scale =
                                obj->field_2c + channel * 0x10;
                            float* const cell =
                                &At<float>(obj->field_18, channel * 4);
                            volatile float out = static_cast<float>(
                                static_cast<long double>(*cell) -
                                (static_cast<long double>(packed) *
                                     static_cast<long double>(
                                         At<float>(scale, 0x0c)) +
                                 static_cast<long double>(
                                     At<float>(scale, 0x08))));
                            *cell = out;
                        }
                    }
                    delta -= channels;
                    --left;
                } while (left != 0);
            }
        }
    }

    obj->field_10 = index;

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

        if (nextIndex == obj->field_1c) {
            for (int channel = 0; channel < channels; ++channel) {
                if (Wanted(table, slots[channel])) {
                    float* const cell =
                        &At<float>(obj->field_18, channel * 4);
                    const float ahead =
                        At<float>(obj->field_24, channel * 4);
                    const unsigned id = identifiers[channel];
                    volatile float out = static_cast<float>(
                        (static_cast<long double>(ahead) -
                         static_cast<long double>(*cell)) *
                            static_cast<long double>(factor) +
                        static_cast<long double>(*cell));
                    At<float>(sink, id * 4) = out;
                }
            }
        } else {
            if (nextFrame != frame) {
                for (int channel = 0; channel < channels; ++channel) {
                    if (!Wanted(table, slots[channel])) {
                        continue;
                    }
                    const int packed = *reinterpret_cast<unsigned short*>(
                        nextRow + channel * 2);
                    unsigned char* const scale =
                        obj->field_2c + channel * 0x10;
                    volatile float ahead = static_cast<float>(
                        static_cast<long double>(packed) *
                            static_cast<long double>(At<float>(scale, 0x04)) +
                        static_cast<long double>(At<float>(scale, 0x00)));
                    At<float>(obj->field_24, channel * 4) = ahead;

                    float* const cell =
                        &At<float>(obj->field_18, channel * 4);
                    const float second =
                        At<float>(obj->field_24, channel * 4);
                    const unsigned id = identifiers[channel];
                    volatile float out = static_cast<float>(
                        (static_cast<long double>(second) -
                         static_cast<long double>(*cell)) *
                            static_cast<long double>(factor) +
                        static_cast<long double>(*cell));
                    At<float>(sink, id * 4) = out;
                }
            } else {
                unsigned char* const delta = nextRow + (step + 2) * channels;
                for (int channel = 0; channel < channels; ++channel) {
                    if (!Wanted(table, slots[channel])) {
                        continue;
                    }
                    const int packed = delta[channel];
                    unsigned char* const scale =
                        obj->field_2c + channel * 0x10;
                    volatile float ahead = static_cast<float>(
                        static_cast<long double>(packed) *
                            static_cast<long double>(At<float>(scale, 0x0c)) +
                        static_cast<long double>(At<float>(scale, 0x08)) +
                        static_cast<long double>(
                            At<float>(obj->field_18, channel * 4)));
                    At<float>(obj->field_24, channel * 4) = ahead;

                    float* const cell =
                        &At<float>(obj->field_18, channel * 4);
                    const float second =
                        At<float>(obj->field_24, channel * 4);
                    const unsigned id = identifiers[channel];
                    volatile float out = static_cast<float>(
                        (static_cast<long double>(second) -
                         static_cast<long double>(*cell)) *
                            static_cast<long double>(factor) +
                        static_cast<long double>(*cell));
                    At<float>(sink, id * 4) = out;
                }
            }
            obj->field_1c = nextIndex;
        }
    } else {
        for (int channel = 0; channel < channels; ++channel) {
            if (Wanted(table, slots[channel])) {
                const unsigned id = identifiers[channel];
                ::nfs::StoreWord(sink, id * 4,
                                 LoadWord(obj->field_18, channel * 4));
            }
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
            if (Wanted(table, id / 12u)) {
                ::nfs::StoreWord(sink, id * 4, LoadWord(values, 0));
            }
            cursor += 2;
            values += 4;
            ++taken;
        } while (taken < static_cast<int>(At<unsigned char>(clip, 0x11)));
    }

    return 1;
}

}  // namespace nfs::anim

NFS_BIND_CODE(0x00495110, nfs::anim::Sample_495110);
NFS_DIAGNOSTIC_CODE(0x00495110, nfs::anim::Sample_495110);

#endif
