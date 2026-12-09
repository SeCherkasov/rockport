#if defined(__x86_64__)
#include "game/anim/blending/value_sampler.h"
#include <bit>
namespace nfs::anim {
unsigned char Sample_495db0(void* self, float time, void* output, void* extra) {
    return SampleDeltaTriple(*static_cast<DeltaValueSampler*>(self),std::bit_cast<unsigned>(time),output,static_cast<const unsigned*>(extra));
}
}
#else
#include "game/anim/blending/reverse_sample_policy.h"
#include "game/math/scalar/integer_conversion.h"
// 0x00495DB0 -- the three-value delta-coded clip walked with a channel filter.
// thiscall, three stack arguments, `ret 0xC` at 0x00496898; the answer is a
// byte and on that one exit it is always one.
//
// This stands to 0x004A3890 exactly as 0x00495110 stands to 0x004A3190: the
// owner sends the whole question here whenever its third argument is not zero,
// and that argument is a bit table -- one bit a slot, tested as
// `table[slot >> 5] & (1 << (slot & 0x1F))`, a slot being an output identifier
// divided by twelve. Nothing the table refuses is decoded at all.
//
// The clip has the same header as the one-value form: a key count as a word at
// +0x0C, a channel count as a word at +0x0E, the fraction width as a byte at
// +0x10, a trailing count as a byte at +0x11, the output identifiers as words
// at +0x04 and an optional table of key times at +0x08. What differs is that a
// channel carries three values instead of one, and every size follows from
// that: a frame is `(((1 << width) + 1) * channels * 3 + 1) & ~1` bytes
// (0x00495EAA..0x00495EC0), the row of starting values takes six bytes a
// channel and the rows after it three, the keys begin at `channels * 36 + 0x14`
// (0x00495EB1), the decoded frame holds sixteen bytes a channel of which
// twelve are used, and the scale block at +0x2C is forty-eight bytes a channel:
// three starting bases at +0x00, +0x04, +0x08 with their scales at +0x0C,
// +0x10, +0x14, and three delta bases at +0x18, +0x1C, +0x20 with their scales
// at +0x24, +0x28, +0x2C. That grouping is not the interleaving the one-value
// form uses, and it is read from the operands, not assumed.
//
// The object keeps the decoded frame at +0x18, the one after it at +0x24, the
// key it stands on at +0x10 and the key +0x24 holds at +0x1C. +0x28 holds the
// bit table last seen, and a table that is not that one throws both cached
// keys away (0x00495DBF..0x00495DD0).
//
// Three readings were chosen here and are worth naming.
//
// The first is the reuse test at 0x00495F38, which has three parts: the cached
// key is not -1, its frame is the frame asked for, and the walk is not a
// rewind. The owner 0x004A3890 has a fourth -- the step inside the frame is
// not zero -- and this body does not.
//
// The second is the rounding, which is one-sided. In both delta loops the
// third value goes out through `fstp DWORD PTR [esp+0x40]` (0x004960B1 and
// 0x004961D1) and comes back rounded, while the first two stay on the register
// stack at full width. The same spill carries the third value into the blend
// at 0x00496605. The first two are therefore written wide and the third
// through a slot.
//
// The third is the blend of a step that lands in the frame already decoded
// (0x00496590). The other two blends read the second buffer back after storing
// it and take the difference -- `(second - first) * factor + first` -- but this
// one multiplies the delta it just computed, wide, by the factor and adds the
// first buffer: `delta * factor + first`. The two are the same number in
// exact arithmetic and not the same number here, and what is written is what
// the original does.
//
// The blend factor is measured between the two keys around the time, and the
// three comparisons behind it are `test ah,0x44` with `jnp` (0x0049626E,
// 0x00496299, 0x004962D6): of the four answers of `fucompp` only "equal"
// leaves one bit in the mask, so only "equal" takes the jump and an unordered
// time is measured rather than skipped.
//
// Where a blend cannot be made, the first buffer is copied over as it stands,
// three words at a time (0x004966F4), which is why that goes through
// StoreWord.
//
// The trailing values sit after every frame, three four-byte patterns apiece
// going to three consecutive outputs. The original computes the address of
// their identifiers twice with the same arithmetic, at 0x0049672B and at
// 0x0049678C; it is written once here.
//
// One place is written as the original leaves it rather than as it reads: in
// the blend that decodes the next frame (0x004964C9) and in the one that steps
// into the frame already decoded (0x004965FF) the key held by +0x24 is
// published inside the filter, so a channel set the table refuses everywhere
// leaves +0x1C alone. The one-value form publishes it after the loop instead.

#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/anim/legacy/class_00895818.h"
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

// The area the original keeps at [esp+0x48]: what is left of the frame the
// prologue reserves with `sub esp,0x88`, one byte a channel.
constexpr unsigned kSlotArea = 80u;


inline unsigned LoadWord(void* base, unsigned offset) {
    unsigned value;
    __builtin_memcpy(&value, static_cast<unsigned char*>(base) + offset,
                     sizeof value);
    return value;
}

inline unsigned FrameStride(int shift, int channels) {
    const unsigned rows = ((1u << shift) + 1u) *
                          static_cast<unsigned>(channels);
    return (rows * 3u + 1u) & ~1u;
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

unsigned char NFS_THISCALL Sample_495db0(void* self, float time, void* output,
                                         const unsigned* table) {
    auto* const obj = static_cast<::nfs::anim::Class_00895818*>(self);
    if (At<const unsigned*>(self, 0x28) != table) {
        obj->field_10 = -1;
        obj->field_1c = -1;
        At<const unsigned*>(self, 0x28) = table;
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
                                   channels * 36 + 0x14;

    unsigned char slots[kSlotArea];
    for (int channel = 0; channel < channels; ++channel) {
        const unsigned identifier = At<unsigned short*>(clip, 0x04)[channel];
        slots[channel] = static_cast<unsigned char>(identifier / 12u);
    }

    bool rewound = false;
    if (index < cached) {
        rewound = ::nfs::anim::AllowCachedFrameWhenRewinding() == 0;
    }

    const int held = obj->field_1c;
    if (index == held) {
        void* const first = At<void*>(self, 0x18);
        void* const second = At<void*>(self, 0x24);
        At<void*>(self, 0x18) = second;
        At<void*>(self, 0x24) = first;
        obj->field_10 = held;
        obj->field_1c = -1;
    } else {
        int from;
        if (cached != -1 && frame == cachedFrame && !rewound) {
            from = cached & fieldMask;
        } else {
            for (int channel = 0; channel < channels; ++channel) {
                if (!Wanted(table, slots[channel])) {
                    continue;
                }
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
            unsigned char* delta = rowBase + (from + 2) * channels * 3;
            int left = step - from;
            do {
                for (int channel = 0; channel < channels; ++channel) {
                    if (!Wanted(table, slots[channel])) {
                        continue;
                    }
                    unsigned char* const bytes = delta + channel * 3;
                    unsigned char* const scale =
                        obj->field_2c + channel * 0x30;
                    unsigned char* const cell =
                        At<unsigned char*>(self, 0x18) + channel * 0x10;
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
            unsigned char* delta = rowBase + (from + 1) * channels * 3;
            const int lowest = from - 1;
            if (lowest >= step) {
                int left = lowest - step + 1;
                do {
                    for (int channel = 0; channel < channels; ++channel) {
                        if (!Wanted(table, slots[channel])) {
                            continue;
                        }
                        unsigned char* const bytes = delta + channel * 3;
                        unsigned char* const scale =
                            obj->field_2c + channel * 0x30;
                        unsigned char* const cell =
                            At<unsigned char*>(self, 0x18) + channel * 0x10;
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
            At<unsigned short>(clip, 0x0e) * 36 + 0x14;

        if (nextIndex == obj->field_1c) {
            for (int channel = 0; channel < channels; ++channel) {
                if (!Wanted(table, slots[channel])) {
                    continue;
                }
                unsigned char* const cell =
                    At<unsigned char*>(self, 0x18) + channel * 0x10;
                unsigned char* const ahead =
                    At<unsigned char*>(self, 0x24) + channel * 0x10;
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
        } else if (nextFrame != frame) {
            for (int channel = 0; channel < channels; ++channel) {
                if (!Wanted(table, slots[channel])) {
                    continue;
                }
                unsigned short* const packed =
                    reinterpret_cast<unsigned short*>(nextRow + channel * 6);
                unsigned char* const scale =
                    obj->field_2c + channel * 0x30;
                unsigned char* const ahead =
                    At<unsigned char*>(self, 0x24) + channel * 0x10;
                for (int part = 0; part < 3; ++part) {
                    volatile float out = static_cast<float>(
                        static_cast<long double>(packed[part]) *
                            static_cast<long double>(
                                At<float>(scale, 0x0c + part * 4)) +
                        static_cast<long double>(At<float>(scale, part * 4)));
                    At<float>(ahead, part * 4) = out;
                }
                obj->field_1c = nextIndex;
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
            unsigned char* const delta =
                nextRow + (step + 2) * channels * 3;
            for (int channel = 0; channel < channels; ++channel) {
                if (!Wanted(table, slots[channel])) {
                    continue;
                }
                unsigned char* const bytes = delta + channel * 3;
                unsigned char* const scale =
                    obj->field_2c + channel * 0x30;
                unsigned char* const cell =
                    At<unsigned char*>(self, 0x18) + channel * 0x10;
                unsigned char* const ahead =
                    At<unsigned char*>(self, 0x24) + channel * 0x10;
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
                obj->field_1c = nextIndex;

                volatile float ahead0 = static_cast<float>(
                    wide0 + static_cast<long double>(At<float>(cell, 0)));
                At<float>(ahead, 0) = ahead0;
                volatile float ahead1 = static_cast<float>(
                    wide1 + static_cast<long double>(At<float>(cell, 4)));
                At<float>(ahead, 4) = ahead1;
                volatile float ahead2 = static_cast<float>(
                    static_cast<long double>(narrow2) +
                    static_cast<long double>(At<float>(cell, 8)));
                At<float>(ahead, 8) = ahead2;

                const unsigned id = identifiers[channel];
                volatile float out0 = static_cast<float>(
                    wide0 * static_cast<long double>(factor) +
                    static_cast<long double>(At<float>(cell, 0)));
                At<float>(sink, id * 4) = out0;
                volatile float out1 = static_cast<float>(
                    wide1 * static_cast<long double>(factor) +
                    static_cast<long double>(At<float>(cell, 4)));
                At<float>(sink, id * 4 + 4) = out1;
                volatile float out2 = static_cast<float>(
                    static_cast<long double>(narrow2) *
                        static_cast<long double>(factor) +
                    static_cast<long double>(At<float>(cell, 8)));
                At<float>(sink, id * 4 + 8) = out2;
            }
        }
    } else {
        for (int channel = 0; channel < channels; ++channel) {
            if (!Wanted(table, slots[channel])) {
                continue;
            }
            unsigned char* const cell =
                At<unsigned char*>(self, 0x18) + channel * 0x10;
            const unsigned id = identifiers[channel];
            ::nfs::StoreWord(sink, id * 4, LoadWord(cell, 0));
            ::nfs::StoreWord(sink, id * 4 + 4, LoadWord(cell, 4));
            ::nfs::StoreWord(sink, id * 4 + 8, LoadWord(cell, 8));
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
            lanes * 36 + 0x14;

        const int spare = static_cast<int>(0x7fffffffu >> (31 - width)) & keys;
        if (spare > 0) {
            cursor = AlignUp(
                cursor,
                static_cast<unsigned>((spare + 1) *
                                      At<unsigned short>(clip, 0x0e) * 3) + 1u,
                ~1u);
        }
        if (At<unsigned short>(clip, 0x0e) == 0) {
            cursor = AlignUp(cursor, 1u, ~1u);
        }

        unsigned char* values =
            AlignUp(cursor, static_cast<unsigned>(trailing * 2) + 3u, ~3u);

        int taken = 0;
        do {
            unsigned short id = *reinterpret_cast<unsigned short*>(cursor);
            cursor += 2;
            if (Wanted(table, id / 12u)) {
                ::nfs::StoreWord(sink, id * 4u, LoadWord(values, 0));
                ++id;
                ::nfs::StoreWord(sink, id * 4u, LoadWord(values, 4));
                ++id;
                ::nfs::StoreWord(sink, id * 4u, LoadWord(values, 8));
            }
            values += 12;
            ++taken;
        } while (taken < static_cast<int>(At<unsigned char>(clip, 0x11)));
    }

    return 1;
}

}  // namespace nfs::anim

NFS_BIND_CODE(0x00495db0, nfs::anim::Sample_495db0);
NFS_DIAGNOSTIC_CODE(0x00495db0, nfs::anim::Sample_495db0);

#endif
