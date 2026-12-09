#if defined(__x86_64__)
#include "game/anim/blending/value_sampler.h"
#include <bit>
namespace nfs::anim {
unsigned char Sample_4a3890(void* self, unsigned time, void* output, void* extra) {
    return SampleDeltaTriple(*static_cast<DeltaValueSampler*>(self),time,output,static_cast<const unsigned*>(extra));
}
}
#else
#include "game/anim/blending/reverse_sample_policy.h"
#include "game/math/scalar/integer_conversion.h"
// 0x004A3890 -- slot 6 of vtable_00895818, the three-value delta-coded clip
// walked without a channel filter. It stands to 0x00495DB0 (the filtered
// walk, src/game/anim/blending/filteredtripleblend.cpp) as 0x004A3190 stands to
// 0x00495110: a non-zero third argument sends the whole question there.
//
// The clip header, the frame stride, the row of starting values (six bytes a
// channel), the delta rows (three bytes a channel), the forty-eight-byte
// scale block at +0x2C and the decoded buffers at +0x18/+0x24 are the ones
// that file describes; every offset below was read again from this body's
// operands. Where this body differs from the filtered one:
//
// - the reuse test has a fourth part, the step inside the frame is not zero
//   (0x004A3A1F);
// - a step that lands in the frame already decoded (0x004A3F70) stores the
//   next frame first and then blends by reading it back,
//   `(second - first) * factor + first`, like the other two blends -- not
//   `delta * factor + first` as the filtered walk does;
// - the key +0x24 holds is published after the blend loop (0x004A3F64,
//   0x004A40A7), also when there are no channels at all.

#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/anim/legacy/class_00895818.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep39 {
void NFS_THISCALL EAGL4Anim_FnDeltaF3_InitBuffersAsRequired(void* self);
}  // namespace nfs::sweep39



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

constexpr auto kZero4a3890 = NFS_DATA_LOCATION(sharedFloatZero);  // 0.0f


inline unsigned LoadWord4a3890(void* base, unsigned offset) {
    unsigned value;
    __builtin_memcpy(&value, static_cast<unsigned char*>(base) + offset,
                     sizeof value);
    return value;
}

// `(((1 << width) + 1) * channels * 3 + 1) & ~1` (0x004A39A0..0x004A39B7).
inline unsigned FrameStride4a3890(int shift, int channels) {
    const unsigned rows = ((1u << shift) + 1u) *
                          static_cast<unsigned>(channels);
    return (rows * 3u + 1u) & ~1u;
}

inline unsigned char* AlignUp4a3890(unsigned char* cursor, unsigned added,
                                    unsigned mask) {
    const unsigned raw = reinterpret_cast<unsigned>(cursor) + added;
    return reinterpret_cast<unsigned char*>(raw & mask);
}

}  // namespace

// 0x004968E0 -- thiscall, no stack arguments, bare `ret` at 0x00496AD2.
using PrepareTriple4a3890Fn = void NFS_THISCALL(void* self);
// 0x00495DB0 -- thiscall, three stack arguments, `ret 0xC`; answers in al.
// The time is passed on as the word it arrived as (`push ecx`), never through
// the register stack.
using FilteredTriple4a3890Fn = unsigned char NFS_THISCALL(void* self,
                                                          unsigned time,
                                                          void* output,
                                                          void* table);

// 0x004A3890, 2441 bytes. Decodes the three-value delta clip at the key the
// time names into the output, keeping the decoded frames cached on the
// object. thiscall, three stack words, `ret 0xC` at 0x004A38C4 and
// 0x004A4216; answers 1 (or whatever 0x00495DB0 answers).
unsigned char NFS_THISCALL Sample_4a3890(void* self, unsigned timeWord,
                                         void* output, void* extra) {
    auto* const obj = static_cast<Class_00895818*>(self);
    // 0x004A3890..0x004A38C4: prepare the buffers, hand a filter away.
    if (At<void*>(self, 0x18) == nullptr) {
        ::nfs::Named<PrepareTriple4a3890Fn>(&::nfs::sweep39::EAGL4Anim_FnDeltaF3_InitBuffersAsRequired)(self);
    }

    if (extra != nullptr) {
        return ::nfs::CodeAt<FilteredTriple4a3890Fn>(0x00495db0u)(
            self, timeWord, output, extra);
    }

    float time;
    __builtin_memcpy(&time, &timeWord, sizeof time);

    // 0x004A38C7..0x004A38D7: a filter seen last time spoils both keys.
    if (obj->field_28 != 0) {
        obj->field_10 = -1;
        obj->field_1c = -1;
        obj->field_28 = 0;
    }

    // 0x004A38DA..0x004A3967: the key number, clamped or looked up in the
    // time table starting from the cached position.
    void* const clip = obj->field_c;
    const int key = ::nfs::math::IntegerConversion::ToInt32(static_cast<long double>(time));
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
            // 0x004A3951..0x004A3964: backwards.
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
            // 0x004A3932..0x004A394F: forwards.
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

    // 0x004A396B..0x004A39D3: frame, step and the frame's rows.
    const int shift = At<unsigned char>(clip, 0x10);
    const int fieldMask = static_cast<int>(0x7fffffffu >> (31 - shift));
    const int frame = index >> shift;
    const int step = fieldMask & index;
    const int cached = obj->field_10;
    const int cachedFrame = cached >> shift;
    const int channels = At<unsigned short>(clip, 0x0e);

    unsigned char* const rowBase = static_cast<unsigned char*>(clip) +
                                   FrameStride4a3890(shift, channels) * frame +
                                   channels * 36 + 0x14;

    // 0x004A39CC..0x004A39E6.
    bool rewound = false;
    if (index < cached) {
        rewound = ::nfs::anim::AllowCachedFrameWhenRewinding() == 0;
    }

    const int held = obj->field_1c;
    if (index == held) {
        // 0x004A39F1..0x004A3A07: the second buffer already holds the key.
        void* const first = At<void*>(self, 0x18);
        void* const second = At<void*>(self, 0x24);
        At<void*>(self, 0x18) = second;
        At<void*>(self, 0x24) = first;
        obj->field_10 = held;
        obj->field_1c = -1;
    } else {
        int from;
        if (cached != -1 && frame == cachedFrame && step != 0 && !rewound) {
            // 0x004A3A27.
            from = cached & fieldMask;
        } else {
            // 0x004A3A2E..0x004A3ABD: the row of starting values afresh.
            for (int channel = 0; channel < channels; ++channel) {
                unsigned short* const packed =
                    reinterpret_cast<unsigned short*>(rowBase + channel * 6);
                unsigned char* const scale =
                    obj->field_2c + channel * 0x30;
                unsigned char* const cell =
                    At<unsigned char*>(self, 0x18) + channel * 0x10;
                for (int part = 0; part < 3; ++part) {
                    volatile float out = static_cast<float>(
                        static_cast<long double>(packed[part]) *
                            static_cast<long double>(
                                At<float>(scale, 0x0c + part * 4)) +
                        static_cast<long double>(
                            At<float>(scale, part * 4)));
                    At<float>(cell, part * 4) = out;
                }
            }
            from = 0;
        }

        if (from < step) {
            // 0x004A3ACB..0x004A3BA1: forwards, adding the deltas. The first
            // two stay wide on the register stack, the third is spilled
            // through `fstp DWORD PTR [esp+0x3c]`.
            unsigned char* delta = rowBase + (from + 2) * channels * 3;
            int left = step - from;
            do {
                for (int channel = 0; channel < channels; ++channel) {
                    unsigned char* const bytes = delta + channel * 3;
                    unsigned char* const scale =
                        obj->field_2c + channel * 0x30;
                    const long double wide0 =
                        static_cast<long double>(bytes[0]) *
                            static_cast<long double>(At<float>(scale, 0x24)) +
                        static_cast<long double>(At<float>(scale, 0x18));
                    const long double wide1 =
                        static_cast<long double>(bytes[1]) *
                            static_cast<long double>(At<float>(scale, 0x28)) +
                        static_cast<long double>(At<float>(scale, 0x1c));
                    volatile float spill = static_cast<float>(
                        static_cast<long double>(bytes[2]) *
                            static_cast<long double>(At<float>(scale, 0x2c)) +
                        static_cast<long double>(At<float>(scale, 0x20)));
                    const float narrow2 = spill;
                    unsigned char* const cell =
                        At<unsigned char*>(self, 0x18) + channel * 0x10;
                    volatile float out0 = static_cast<float>(
                        wide0 + static_cast<long double>(At<float>(cell, 0)));
                    At<float>(cell, 0) = out0;
                    volatile float out1 = static_cast<float>(
                        wide1 + static_cast<long double>(At<float>(cell, 4)));
                    At<float>(cell, 4) = out1;
                    volatile float out2 = static_cast<float>(
                        static_cast<long double>(narrow2) +
                        static_cast<long double>(At<float>(cell, 8)));
                    At<float>(cell, 8) = out2;
                }
                delta += channels * 3;
                --left;
            } while (left != 0);
        } else if (from > step) {
            // 0x004A3BAC..0x004A3CA6: backwards, subtracting them.
            unsigned char* delta = rowBase + (from + 1) * channels * 3;
            const int lowest = from - 1;
            if (lowest >= step) {
                int left = lowest - step + 1;
                do {
                    for (int channel = 0; channel < channels; ++channel) {
                        unsigned char* const bytes = delta + channel * 3;
                        unsigned char* const scale =
                            obj->field_2c + channel * 0x30;
                        const long double wide0 =
                            static_cast<long double>(bytes[0]) *
                                static_cast<long double>(
                                    At<float>(scale, 0x24)) +
                            static_cast<long double>(At<float>(scale, 0x18));
                        const long double wide1 =
                            static_cast<long double>(bytes[1]) *
                                static_cast<long double>(
                                    At<float>(scale, 0x28)) +
                            static_cast<long double>(At<float>(scale, 0x1c));
                        volatile float spill = static_cast<float>(
                            static_cast<long double>(bytes[2]) *
                                static_cast<long double>(
                                    At<float>(scale, 0x2c)) +
                            static_cast<long double>(At<float>(scale, 0x20)));
                        const float narrow2 = spill;
                        unsigned char* const cell =
                            At<unsigned char*>(self, 0x18) + channel * 0x10;
                        volatile float out0 = static_cast<float>(
                            static_cast<long double>(At<float>(cell, 0)) -
                            wide0);
                        At<float>(cell, 0) = out0;
                        volatile float out1 = static_cast<float>(
                            static_cast<long double>(At<float>(cell, 4)) -
                            wide1);
                        At<float>(cell, 4) = out1;
                        volatile float out2 = static_cast<float>(
                            static_cast<long double>(At<float>(cell, 8)) -
                            static_cast<long double>(narrow2));
                        At<float>(cell, 8) = out2;
                    }
                    delta -= channels * 3;
                    --left;
                } while (left != 0);
            }
        }
    }

    // 0x004A3CAC..0x004A3D58: the blend factor. Each `fucompp` is followed
    // by `test ah,0x44; jnp`, which only "equal" takes, so an unordered time
    // is measured.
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
                     static_cast<long double>(Global<float>(NFS_LOCATION_ADDRESS(kZero4a3890))));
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
        // 0x004A3D76..0x004A3DA1: the rows of the next key's frame.
        const int nextFrame = nextIndex >> shift;
        unsigned char* const nextRow =
            static_cast<unsigned char*>(clip) +
            FrameStride4a3890(At<unsigned char>(clip, 0x10),
                              At<unsigned short>(clip, 0x0e)) *
                nextFrame +
            At<unsigned short>(clip, 0x0e) * 36 + 0x14;

        if (nextIndex == obj->field_1c) {
            // 0x004A3DB2..0x004A3E39: the second buffer holds the next key.
            for (int channel = 0; channel < channels; ++channel) {
                unsigned char* const ahead =
                    At<unsigned char*>(self, 0x24) + channel * 0x10;
                unsigned char* const cell =
                    At<unsigned char*>(self, 0x18) + channel * 0x10;
                const unsigned id = identifiers[channel];
                for (int part = 0; part < 3; ++part) {
                    volatile float out = static_cast<float>(
                        (static_cast<long double>(At<float>(ahead, part * 4)) -
                         static_cast<long double>(At<float>(cell, part * 4))) *
                            static_cast<long double>(factor) +
                        static_cast<long double>(At<float>(cell, part * 4)));
                    At<float>(sink, id * 4 + part * 4) = out;
                }
            }
        } else {
            if (nextFrame != frame) {
                // 0x004A3E57..0x004A3F5E: decode the next frame's starting
                // row into the second buffer, then blend.
                for (int channel = 0; channel < channels; ++channel) {
                    unsigned short* const packed =
                        reinterpret_cast<unsigned short*>(nextRow +
                                                          channel * 6);
                    unsigned char* const ahead =
                        At<unsigned char*>(self, 0x24) + channel * 0x10;
                    unsigned char* const scale =
                        obj->field_2c + channel * 0x30;
                    for (int part = 0; part < 3; ++part) {
                        volatile float out = static_cast<float>(
                            static_cast<long double>(packed[part]) *
                                static_cast<long double>(
                                    At<float>(scale, 0x0c + part * 4)) +
                            static_cast<long double>(
                                At<float>(scale, part * 4)));
                        At<float>(ahead, part * 4) = out;
                    }
                    const unsigned id = identifiers[channel];
                    for (int part = 0; part < 3; ++part) {
                        unsigned char* const second =
                            At<unsigned char*>(self, 0x24) + channel * 0x10;
                        unsigned char* const cell =
                            At<unsigned char*>(self, 0x18) + channel * 0x10;
                        volatile float out = static_cast<float>(
                            (static_cast<long double>(
                                 At<float>(second, part * 4)) -
                             static_cast<long double>(
                                 At<float>(cell, part * 4))) *
                                static_cast<long double>(factor) +
                            static_cast<long double>(
                                At<float>(cell, part * 4)));
                        At<float>(sink, id * 4 + part * 4) = out;
                    }
                }
            } else {
                // 0x004A3F70..0x004A40A1: one delta step past the current
                // one into the second buffer, then blend it read back.
                unsigned char* const delta =
                    nextRow + (step + 2) * channels * 3;
                for (int channel = 0; channel < channels; ++channel) {
                    unsigned char* const bytes = delta + channel * 3;
                    unsigned char* const scale =
                        obj->field_2c + channel * 0x30;
                    const long double wide0 =
                        static_cast<long double>(bytes[0]) *
                            static_cast<long double>(At<float>(scale, 0x24)) +
                        static_cast<long double>(At<float>(scale, 0x18));
                    const long double wide1 =
                        static_cast<long double>(bytes[1]) *
                            static_cast<long double>(At<float>(scale, 0x28)) +
                        static_cast<long double>(At<float>(scale, 0x1c));
                    volatile float spill = static_cast<float>(
                        static_cast<long double>(bytes[2]) *
                            static_cast<long double>(At<float>(scale, 0x2c)) +
                        static_cast<long double>(At<float>(scale, 0x20)));
                    const float narrow2 = spill;

                    const unsigned offset = channel * 0x10;
                    volatile float ahead0 = static_cast<float>(
                        wide0 + static_cast<long double>(At<float>(
                                    At<void*>(self, 0x18), offset)));
                    At<float>(At<void*>(self, 0x24), offset) = ahead0;
                    volatile float ahead1 = static_cast<float>(
                        wide1 + static_cast<long double>(At<float>(
                                    At<void*>(self, 0x18), offset + 4)));
                    At<float>(At<void*>(self, 0x24), offset + 4) = ahead1;
                    volatile float ahead2 = static_cast<float>(
                        static_cast<long double>(narrow2) +
                        static_cast<long double>(At<float>(
                            At<void*>(self, 0x18), offset + 8)));
                    At<float>(At<void*>(self, 0x24), offset + 8) = ahead2;

                    const unsigned id = identifiers[channel];
                    for (int part = 0; part < 3; ++part) {
                        unsigned char* const second =
                            At<unsigned char*>(self, 0x24) + offset;
                        unsigned char* const cell =
                            At<unsigned char*>(self, 0x18) + offset;
                        volatile float out = static_cast<float>(
                            (static_cast<long double>(
                                 At<float>(second, part * 4)) -
                             static_cast<long double>(
                                 At<float>(cell, part * 4))) *
                                static_cast<long double>(factor) +
                            static_cast<long double>(
                                At<float>(cell, part * 4)));
                        At<float>(sink, id * 4 + part * 4) = out;
                    }
                }
            }
            // 0x004A3F64 / 0x004A40A7.
            obj->field_1c = nextIndex;
        }
    } else {
        // 0x004A40B0..0x004A40F8: the first buffer as it stands, word by
        // word.
        for (int channel = 0; channel < channels; ++channel) {
            const unsigned id = identifiers[channel];
            unsigned char* const cell =
                At<unsigned char*>(self, 0x18) + channel * 0x10;
            ::nfs::StoreWord(sink, id * 4, LoadWord4a3890(cell, 0));
            ::nfs::StoreWord(sink, id * 4 + 4, LoadWord4a3890(cell, 4));
            ::nfs::StoreWord(sink, id * 4 + 8, LoadWord4a3890(cell, 8));
        }
    }

    // 0x004A40FA..0x004A420B: the trailing constant values after all
    // frames, three words each to three consecutive outputs. The original
    // computes the identifiers' address twice (0x004A4105, 0x004A4166).
    const int trailing = At<unsigned char>(clip, 0x11);
    if (trailing != 0) {
        const int keys = At<unsigned short>(clip, 0x0c);
        const int width = At<unsigned char>(clip, 0x10);
        const int lanes = At<unsigned short>(clip, 0x0e);

        unsigned char* cursor =
            static_cast<unsigned char*>(clip) +
            FrameStride4a3890(width, lanes) *
                static_cast<unsigned>(keys >> width) +
            lanes * 36 + 0x14;

        const int spare = static_cast<int>(0x7fffffffu >> (31 - width)) & keys;
        if (spare > 0) {
            cursor = AlignUp4a3890(
                cursor,
                static_cast<unsigned>((spare + 1) *
                                      At<unsigned short>(clip, 0x0e) * 3) +
                    1u,
                ~1u);
        }
        if (At<unsigned short>(clip, 0x0e) == 0) {
            cursor = AlignUp4a3890(cursor, 1u, ~1u);
        }

        unsigned char* values = AlignUp4a3890(
            cursor, static_cast<unsigned>(trailing * 2) + 3u, ~3u);

        int taken = 0;
        do {
            unsigned id = *reinterpret_cast<unsigned short*>(cursor);
            cursor += 2;
            ::nfs::StoreWord(sink, id * 4u, LoadWord4a3890(values, 0));
            ++id;
            ::nfs::StoreWord(sink, id * 4u, LoadWord4a3890(values, 4));
            ::nfs::StoreWord(sink, id * 4u + 4u, LoadWord4a3890(values, 8));
            values += 12;
            ++taken;
        } while (taken < static_cast<int>(At<unsigned char>(clip, 0x11)));
    }

    return 1;
}

}  // namespace nfs::anim

NFS_BIND_CODE(0x004a3890, nfs::anim::Sample_4a3890);
NFS_DIAGNOSTIC_CODE(0x004a3890, nfs::anim::Sample_4a3890);

#endif
