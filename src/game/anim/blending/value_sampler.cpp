#include "game/anim/blending/value_sampler.h"
#include "game/anim/blending/reverse_sample_policy.h"
#include "game/math/calculation.h"
#include "game/math/scalar/integer_conversion.h"
#include <bit>
#include <cstdint>
#include <cstring>
#include <type_traits>
namespace nfs::anim { namespace {
template<class T> T& At(void* object,unsigned offset){return *reinterpret_cast<T*>(static_cast<unsigned char*>(object)+offset);}
template<class T> const T& At(const void* object,unsigned offset){return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(object)+offset);}
template<class T> T ClipAt(const ValueClipView* clip,unsigned offset){if constexpr(std::is_pointer_v<T>){return reinterpret_cast<T>(offset==4?clip->identifiers:clip->times);}else{T result;std::memcpy(&result,clip->header+offset,sizeof result);return result;}}
void StoreWord(void* destination,unsigned offset,unsigned word){std::memcpy(static_cast<unsigned char*>(destination)+offset,&word,4);}
template<class Real> struct Value495110;
template<class Real> struct Value495db0;
template<class Real> struct Value4a3190 {
static constexpr unsigned kSlotArea=80;
constexpr static float kZero=0;
static unsigned LoadWord(void* base, unsigned offset) {
    unsigned value;
    __builtin_memcpy(&value, static_cast<unsigned char*>(base) + offset,
                     sizeof value);
    return value;
}

static unsigned FrameStride(int shift, int channels) {
    return (((1u << shift) + 1u) * static_cast<unsigned>(channels) + 1u) & ~1u;
}

static unsigned char* AlignUp(unsigned char* cursor, unsigned added,
                              unsigned mask) {
    const std::uintptr_t raw = reinterpret_cast<std::uintptr_t>(cursor) + added;
    return reinterpret_cast<unsigned char*>(raw & ~std::uintptr_t(~mask));
}


static unsigned char Run(void* self, float time, void* output,
                                         void* extra) {
    auto* const blend = static_cast<DeltaValueSampler*>(self);
    if (blend->decoded == nullptr) {
        PrepareDeltaValue(*blend,false);
    }

    if (extra != nullptr) {
        return Value495110<Real>::Run(self, time, output, static_cast<const unsigned*>(extra));
    }

    if (blend->lastMask != nullptr) {
        blend->cachedKey = -1;
        blend->cachedNext = -1;
        blend->lastMask = nullptr;
    }

    auto* const clip = blend->clip;
    const int key = ::nfs::math::IntegerConversion::ToInt32FromFloat(static_cast<float>(time));
    unsigned short* const times = ClipAt<unsigned short*>(clip, 0x08);

    int index;
    if (times == nullptr) {
        if (key < 0) {
            index = 0;
        } else {
            const int keys = ClipAt<unsigned short>(clip, 0x0c);
            index = (key < keys) ? key : (keys - 1);
        }
    } else if (key < static_cast<int>(times[0])) {
        index = 0;
    } else {
        int cursor = blend->cachedKey;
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
            const int last = static_cast<int>(ClipAt<unsigned short>(clip, 0x0c)) - 2;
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

    const int shift = ClipAt<unsigned char>(clip, 0x10);
    const int fieldMask = static_cast<int>(0x7fffffffu >> (31 - shift));
    const int frame = index >> shift;
    const int step = fieldMask & index;
    const int cached = blend->cachedKey;
    const int cachedFrame = cached >> shift;
    const int channels = ClipAt<unsigned short>(clip, 0x0e);

    unsigned char* const rowBase = clip->payload +
                                   FrameStride(shift, channels) * frame +
                                   channels * 12 ;

    bool rewound = false;
    if (index < cached) {
        rewound = ::nfs::anim::AllowCachedFrameWhenRewinding() == 0;
    }

    const int held = blend->cachedNext;
    if (index == held) {
        unsigned char* const first = blend->decoded;
        unsigned char* const second = blend->next;
        blend->decoded = second;
        blend->next = first;
        blend->cachedKey = held;
        blend->cachedNext = -1;
    } else {
        int from;
        if (cached != -1 && frame == cachedFrame && step != 0 && !rewound) {
            from = cached & fieldMask;
        } else {
            for (int channel = 0; channel < channels; ++channel) {
                const int packed =
                    *reinterpret_cast<unsigned short*>(rowBase + channel * 2);
                unsigned char* const scale =
                    blend->coefficients + channel * 0x10;
                volatile float out = static_cast<float>(
                    static_cast<Real>(packed) *
                        static_cast<Real>(At<float>(scale, 0x04)) +
                    static_cast<Real>(At<float>(scale, 0x00)));
                At<float>(blend->decoded, channel * 4) = out;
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
                        blend->coefficients + channel * 0x10;
                    float* const cell =
                        &At<float>(blend->decoded, channel * 4);
                    volatile float out = static_cast<float>(
                        static_cast<Real>(packed) *
                            static_cast<Real>(At<float>(scale, 0x0c)) +
                        static_cast<Real>(At<float>(scale, 0x08)) +
                        static_cast<Real>(*cell));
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
                            blend->coefficients + channel * 0x10;
                        float* const cell =
                            &At<float>(blend->decoded, channel * 4);
                        volatile float out = static_cast<float>(
                            static_cast<Real>(*cell) -
                            (static_cast<Real>(packed) *
                                 static_cast<Real>(At<float>(scale, 0x0c)) +
                             static_cast<Real>(At<float>(scale, 0x08))));
                        *cell = out;
                    }
                    delta -= channels;
                    --left;
                } while (left != 0);
            }
        }
    }

    blend->cachedKey = index;

    const int nextIndex = index + 1;
    float factor = 1.0f;
    bool measured;
    if (times == nullptr) {
        measured =
            !(static_cast<Real>(time) == static_cast<Real>(key));
        if (measured) {
            volatile float rounded = static_cast<float>(
                static_cast<Real>(time) - static_cast<Real>(key));
            factor = rounded;
        }
    } else if (index == 0) {
        measured = !(static_cast<Real>(time) ==
                     static_cast<Real>(0.0f));
        if (measured) {
            const int first = times[0];
            volatile float rounded = static_cast<float>(
                static_cast<Real>(time) /
                static_cast<Real>(first));
            factor = rounded;
        }
    } else {
        const int low = times[index - 1];
        measured =
            !(static_cast<Real>(time) == static_cast<Real>(low));
        if (measured) {
            const int high = times[index];
            volatile float rounded = static_cast<float>(
                (static_cast<Real>(time) -
                 static_cast<Real>(low)) /
                (static_cast<Real>(high) -
                 static_cast<Real>(low)));
            factor = rounded;
        }
    }

    unsigned short* const identifiers = ClipAt<unsigned short*>(clip, 0x04);
    unsigned char* const sink = static_cast<unsigned char*>(output);

    if (measured &&
        index < static_cast<int>(ClipAt<unsigned short>(clip, 0x0c)) - 1) {
        const int nextFrame = nextIndex >> shift;
        unsigned char* const nextRow =
            clip->payload +
            FrameStride(ClipAt<unsigned char>(clip, 0x10),
                        ClipAt<unsigned short>(clip, 0x0e)) *
                nextFrame +
            ClipAt<unsigned short>(clip, 0x0e) * 12 ;

        if (nextIndex == blend->cachedNext) {
            for (int channel = 0; channel < channels; ++channel) {
                float* const cell =
                    &At<float>(blend->decoded, channel * 4);
                const float ahead = At<float>(blend->next, channel * 4);
                const unsigned id = identifiers[channel];
                volatile float out = static_cast<float>(
                    (static_cast<Real>(ahead) -
                     static_cast<Real>(*cell)) *
                        static_cast<Real>(factor) +
                    static_cast<Real>(*cell));
                At<float>(sink, id * 4) = out;
            }
        } else {
            if (nextFrame != frame) {
                for (int channel = 0; channel < channels; ++channel) {
                    const int packed = *reinterpret_cast<unsigned short*>(
                        nextRow + channel * 2);
                    unsigned char* const scale =
                        blend->coefficients + channel * 0x10;
                    volatile float ahead = static_cast<float>(
                        static_cast<Real>(packed) *
                            static_cast<Real>(At<float>(scale, 0x04)) +
                        static_cast<Real>(At<float>(scale, 0x00)));
                    At<float>(blend->next, channel * 4) = ahead;

                    float* const cell =
                        &At<float>(blend->decoded, channel * 4);
                    const float held2 =
                        At<float>(blend->next, channel * 4);
                    const unsigned id = identifiers[channel];
                    volatile float out = static_cast<float>(
                        (static_cast<Real>(held2) -
                         static_cast<Real>(*cell)) *
                            static_cast<Real>(factor) +
                        static_cast<Real>(*cell));
                    At<float>(sink, id * 4) = out;
                }
            } else {
                unsigned char* const delta = nextRow + (step + 2) * channels;
                for (int channel = 0; channel < channels; ++channel) {
                    const int packed = delta[channel];
                    unsigned char* const scale =
                        blend->coefficients + channel * 0x10;
                    volatile float ahead = static_cast<float>(
                        static_cast<Real>(packed) *
                            static_cast<Real>(At<float>(scale, 0x0c)) +
                        static_cast<Real>(At<float>(scale, 0x08)) +
                        static_cast<Real>(
                            At<float>(blend->decoded, channel * 4)));
                    At<float>(blend->next, channel * 4) = ahead;

                    float* const cell =
                        &At<float>(blend->decoded, channel * 4);
                    const float held2 =
                        At<float>(blend->next, channel * 4);
                    const unsigned id = identifiers[channel];
                    volatile float out = static_cast<float>(
                        (static_cast<Real>(held2) -
                         static_cast<Real>(*cell)) *
                            static_cast<Real>(factor) +
                        static_cast<Real>(*cell));
                    At<float>(sink, id * 4) = out;
                }
            }
            blend->cachedNext = nextIndex;
        }
    } else {
        for (int channel = 0; channel < channels; ++channel) {
            const unsigned id = identifiers[channel];
            StoreWord(sink, id * 4,
                             LoadWord(blend->decoded, channel * 4));
        }
    }

    const int trailing = ClipAt<unsigned char>(clip, 0x11);
    if (trailing != 0) {
        const int keys = ClipAt<unsigned short>(clip, 0x0c);
        const int width = ClipAt<unsigned char>(clip, 0x10);
        const int lanes = ClipAt<unsigned short>(clip, 0x0e);

        unsigned char* cursor =
            clip->payload +
            FrameStride(width, lanes) * static_cast<unsigned>(keys >> width) +
            lanes * 12 ;

        const int spare = static_cast<int>(0x7fffffffu >> (31 - width)) & keys;
        if (spare > 0) {
            cursor = AlignUp(
                cursor,
                static_cast<unsigned>((spare + 1) *
                                      ClipAt<unsigned short>(clip, 0x0e)) + 1u,
                ~1u);
        }
        if (ClipAt<unsigned short>(clip, 0x0e) == 0) {
            cursor = AlignUp(cursor, 1u, ~1u);
        }

        unsigned char* values =
            AlignUp(cursor, static_cast<unsigned>(trailing * 2) + 3u, ~3u);

        int taken = 0;
        do {
            const unsigned id = *reinterpret_cast<unsigned short*>(cursor);
            StoreWord(sink, id * 4, LoadWord(values, 0));
            cursor += 2;
            values += 4;
            ++taken;
        } while (taken < static_cast<int>(ClipAt<unsigned char>(clip, 0x11)));
    }

    return 1;
}
};
template<class Real> struct Value495110 {
static constexpr unsigned kSlotArea=80;
constexpr static float kZero=0;
static unsigned LoadWord(void* base, unsigned offset) {
    unsigned value;
    __builtin_memcpy(&value, static_cast<unsigned char*>(base) + offset,
                     sizeof value);
    return value;
}

static unsigned FrameStride(int shift, int channels) {
    return (((1u << shift) + 1u) * static_cast<unsigned>(channels) + 1u) & ~1u;
}

static unsigned char* AlignUp(unsigned char* cursor, unsigned added,
                              unsigned mask) {
    const std::uintptr_t raw = reinterpret_cast<std::uintptr_t>(cursor) + added;
    return reinterpret_cast<unsigned char*>(raw & ~std::uintptr_t(~mask));
}

static bool Wanted(const unsigned* table, unsigned slot) {
    return (table[slot >> 5] & (1u << (slot & 0x1fu))) != 0u;
}


static unsigned char Run(void* self, float time, void* output,
                                         const unsigned* table) {
    auto* const obj = static_cast<DeltaValueSampler*>(self);
    if (obj->lastMask != table) {
        obj->cachedKey = -1;
        obj->cachedNext = -1;
        obj->lastMask = table;
    }

    auto* const clip = obj->clip;
    const int key = ::nfs::math::IntegerConversion::ToInt32FromFloat(static_cast<float>(time));
    unsigned short* const times = ClipAt<unsigned short*>(clip, 0x08);

    int index;
    if (times == nullptr) {
        if (key < 0) {
            index = 0;
        } else {
            const int keys = ClipAt<unsigned short>(clip, 0x0c);
            index = (key < keys) ? key : (keys - 1);
        }
    } else if (key < static_cast<int>(times[0])) {
        index = 0;
    } else {
        int cursor = obj->cachedKey;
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
                static_cast<int>(ClipAt<unsigned short>(clip, 0x0c)) - 2;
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

    const int shift = ClipAt<unsigned char>(clip, 0x10);
    const int fieldMask = static_cast<int>(0x7fffffffu >> (31 - shift));
    const int frame = index >> shift;
    const int step = fieldMask & index;
    const int cached = obj->cachedKey;
    const int cachedFrame = cached >> shift;
    const int channels = ClipAt<unsigned short>(clip, 0x0e);

    unsigned char* const rowBase = clip->payload +
                                   FrameStride(shift, channels) * frame +
                                   channels * 12 ;

    unsigned char slots[kSlotArea];
    for (int channel = 0; channel < channels; ++channel) {
        const unsigned identifier =
            ClipAt<unsigned short*>(clip, 0x04)[channel];
        slots[channel] = static_cast<unsigned char>(identifier / 12u);
    }

    bool rewound = false;
    if (index < cached) {
        rewound = ::nfs::anim::AllowCachedFrameWhenRewinding() == 0;
    }

    const int held = obj->cachedNext;
    if (index == held) {
        unsigned char* const first = obj->decoded;
        unsigned char* const second = obj->next;
        obj->decoded = second;
        obj->next = first;
        obj->cachedKey = held;
        obj->cachedNext = -1;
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
                        obj->coefficients + channel * 0x10;
                    volatile float out = static_cast<float>(
                        static_cast<Real>(packed) *
                            static_cast<Real>(At<float>(scale, 0x04)) +
                        static_cast<Real>(At<float>(scale, 0x00)));
                    At<float>(obj->decoded, channel * 4) = out;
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
                            obj->coefficients + channel * 0x10;
                        float* const cell =
                            &At<float>(obj->decoded, channel * 4);
                        volatile float out = static_cast<float>(
                            static_cast<Real>(packed) *
                                static_cast<Real>(
                                    At<float>(scale, 0x0c)) +
                            static_cast<Real>(At<float>(scale, 0x08)) +
                            static_cast<Real>(*cell));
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
                                obj->coefficients + channel * 0x10;
                            float* const cell =
                                &At<float>(obj->decoded, channel * 4);
                            volatile float out = static_cast<float>(
                                static_cast<Real>(*cell) -
                                (static_cast<Real>(packed) *
                                     static_cast<Real>(
                                         At<float>(scale, 0x0c)) +
                                 static_cast<Real>(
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

    obj->cachedKey = index;

    const int nextIndex = index + 1;
    float factor = 1.0f;
    bool measured;
    if (times == nullptr) {
        measured =
            !(static_cast<Real>(time) == static_cast<Real>(key));
        if (measured) {
            volatile float rounded = static_cast<float>(
                static_cast<Real>(time) - static_cast<Real>(key));
            factor = rounded;
        }
    } else if (index == 0) {
        measured = !(static_cast<Real>(time) ==
                     static_cast<Real>(0.0f));
        if (measured) {
            const int first = times[0];
            volatile float rounded = static_cast<float>(
                static_cast<Real>(time) /
                static_cast<Real>(first));
            factor = rounded;
        }
    } else {
        const int low = times[index - 1];
        measured =
            !(static_cast<Real>(time) == static_cast<Real>(low));
        if (measured) {
            const int high = times[index];
            volatile float rounded = static_cast<float>(
                (static_cast<Real>(time) -
                 static_cast<Real>(low)) /
                (static_cast<Real>(high) -
                 static_cast<Real>(low)));
            factor = rounded;
        }
    }

    unsigned short* const identifiers = ClipAt<unsigned short*>(clip, 0x04);
    unsigned char* const sink = static_cast<unsigned char*>(output);

    if (measured &&
        index < static_cast<int>(ClipAt<unsigned short>(clip, 0x0c)) - 1) {
        const int nextFrame = nextIndex >> shift;
        unsigned char* const nextRow =
            clip->payload +
            FrameStride(ClipAt<unsigned char>(clip, 0x10),
                        ClipAt<unsigned short>(clip, 0x0e)) *
                nextFrame +
            ClipAt<unsigned short>(clip, 0x0e) * 12 ;

        if (nextIndex == obj->cachedNext) {
            for (int channel = 0; channel < channels; ++channel) {
                if (Wanted(table, slots[channel])) {
                    float* const cell =
                        &At<float>(obj->decoded, channel * 4);
                    const float ahead =
                        At<float>(obj->next, channel * 4);
                    const unsigned id = identifiers[channel];
                    volatile float out = static_cast<float>(
                        (static_cast<Real>(ahead) -
                         static_cast<Real>(*cell)) *
                            static_cast<Real>(factor) +
                        static_cast<Real>(*cell));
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
                        obj->coefficients + channel * 0x10;
                    volatile float ahead = static_cast<float>(
                        static_cast<Real>(packed) *
                            static_cast<Real>(At<float>(scale, 0x04)) +
                        static_cast<Real>(At<float>(scale, 0x00)));
                    At<float>(obj->next, channel * 4) = ahead;

                    float* const cell =
                        &At<float>(obj->decoded, channel * 4);
                    const float second =
                        At<float>(obj->next, channel * 4);
                    const unsigned id = identifiers[channel];
                    volatile float out = static_cast<float>(
                        (static_cast<Real>(second) -
                         static_cast<Real>(*cell)) *
                            static_cast<Real>(factor) +
                        static_cast<Real>(*cell));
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
                        obj->coefficients + channel * 0x10;
                    volatile float ahead = static_cast<float>(
                        static_cast<Real>(packed) *
                            static_cast<Real>(At<float>(scale, 0x0c)) +
                        static_cast<Real>(At<float>(scale, 0x08)) +
                        static_cast<Real>(
                            At<float>(obj->decoded, channel * 4)));
                    At<float>(obj->next, channel * 4) = ahead;

                    float* const cell =
                        &At<float>(obj->decoded, channel * 4);
                    const float second =
                        At<float>(obj->next, channel * 4);
                    const unsigned id = identifiers[channel];
                    volatile float out = static_cast<float>(
                        (static_cast<Real>(second) -
                         static_cast<Real>(*cell)) *
                            static_cast<Real>(factor) +
                        static_cast<Real>(*cell));
                    At<float>(sink, id * 4) = out;
                }
            }
            obj->cachedNext = nextIndex;
        }
    } else {
        for (int channel = 0; channel < channels; ++channel) {
            if (Wanted(table, slots[channel])) {
                const unsigned id = identifiers[channel];
                StoreWord(sink, id * 4,
                                 LoadWord(obj->decoded, channel * 4));
            }
        }
    }

    const int trailing = ClipAt<unsigned char>(clip, 0x11);
    if (trailing != 0) {
        const int keys = ClipAt<unsigned short>(clip, 0x0c);
        const int width = ClipAt<unsigned char>(clip, 0x10);
        const int lanes = ClipAt<unsigned short>(clip, 0x0e);

        unsigned char* cursor =
            clip->payload +
            FrameStride(width, lanes) * static_cast<unsigned>(keys >> width) +
            lanes * 12 ;

        const int spare = static_cast<int>(0x7fffffffu >> (31 - width)) & keys;
        if (spare > 0) {
            cursor = AlignUp(
                cursor,
                static_cast<unsigned>((spare + 1) *
                                      ClipAt<unsigned short>(clip, 0x0e)) + 1u,
                ~1u);
        }
        if (ClipAt<unsigned short>(clip, 0x0e) == 0) {
            cursor = AlignUp(cursor, 1u, ~1u);
        }

        unsigned char* values =
            AlignUp(cursor, static_cast<unsigned>(trailing * 2) + 3u, ~3u);

        int taken = 0;
        do {
            const unsigned id = *reinterpret_cast<unsigned short*>(cursor);
            if (Wanted(table, id / 12u)) {
                StoreWord(sink, id * 4, LoadWord(values, 0));
            }
            cursor += 2;
            values += 4;
            ++taken;
        } while (taken < static_cast<int>(ClipAt<unsigned char>(clip, 0x11)));
    }

    return 1;
}
};
template<class Real> struct Value4a3890 {
static constexpr unsigned kSlotArea=80;
constexpr static float kZero=0;
static unsigned LoadWord4a3890(void* base, unsigned offset) {
    unsigned value;
    __builtin_memcpy(&value, static_cast<unsigned char*>(base) + offset,
                     sizeof value);
    return value;
}

// `(((1 << width) + 1) * channels * 3 + 1) & ~1` (0x004A39A0..0x004A39B7).
static unsigned FrameStride4a3890(int shift, int channels) {
    const unsigned rows = ((1u << shift) + 1u) *
                          static_cast<unsigned>(channels);
    return (rows * 3u + 1u) & ~1u;
}

static unsigned char* AlignUp4a3890(unsigned char* cursor, unsigned added,
                                    unsigned mask) {
    const std::uintptr_t raw = reinterpret_cast<std::uintptr_t>(cursor) + added;
    return reinterpret_cast<unsigned char*>(raw & ~std::uintptr_t(~mask));
}


static unsigned char ForwardFiltered(void* self,unsigned time,void* output,void* extra){return Value495db0<Real>::Run(self,std::bit_cast<float>(time),output,static_cast<const unsigned*>(extra));}
static unsigned char Run(void* self, unsigned timeWord,
                                         void* output, void* extra) {
    auto* const obj = static_cast<DeltaValueSampler*>(self);
    // 0x004A3890..0x004A38C4: prepare the buffers, hand a filter away.
    if (obj->decoded == nullptr) {
        PrepareDeltaValue(*obj,true);
    }

    if (extra != nullptr) {
        return ForwardFiltered(
            self, timeWord, output, extra);
    }

    float time;
    __builtin_memcpy(&time, &timeWord, sizeof time);

    // 0x004A38C7..0x004A38D7: a filter seen last time spoils both keys.
    if (obj->lastMask != nullptr) {
        obj->cachedKey = -1;
        obj->cachedNext = -1;
        obj->lastMask = nullptr;
    }

    // 0x004A38DA..0x004A3967: the key number, clamped or looked up in the
    // time table starting from the cached position.
    auto* const clip = obj->clip;
    const int key = ::nfs::math::IntegerConversion::ToInt32(static_cast<Real>(time));
    unsigned short* const times = ClipAt<unsigned short*>(clip, 0x08);

    int index;
    if (times == nullptr) {
        if (key < 0) {
            index = 0;
        } else {
            const int keys = ClipAt<unsigned short>(clip, 0x0c);
            index = (key < keys) ? key : (keys - 1);
        }
    } else if (key < static_cast<int>(times[0])) {
        index = 0;
    } else {
        int cursor = obj->cachedKey;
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
                static_cast<int>(ClipAt<unsigned short>(clip, 0x0c)) - 2;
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
    const int shift = ClipAt<unsigned char>(clip, 0x10);
    const int fieldMask = static_cast<int>(0x7fffffffu >> (31 - shift));
    const int frame = index >> shift;
    const int step = fieldMask & index;
    const int cached = obj->cachedKey;
    const int cachedFrame = cached >> shift;
    const int channels = ClipAt<unsigned short>(clip, 0x0e);

    unsigned char* const rowBase = clip->payload +
                                   FrameStride4a3890(shift, channels) * frame +
                                   channels * 36 ;

    // 0x004A39CC..0x004A39E6.
    bool rewound = false;
    if (index < cached) {
        rewound = ::nfs::anim::AllowCachedFrameWhenRewinding() == 0;
    }

    const int held = obj->cachedNext;
    if (index == held) {
        // 0x004A39F1..0x004A3A07: the second buffer already holds the key.
        unsigned char* const first = obj->decoded;
        unsigned char* const second = obj->next;
        obj->decoded = second;
        obj->next = first;
        obj->cachedKey = held;
        obj->cachedNext = -1;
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
                    obj->coefficients + channel * 0x30;
                unsigned char* const cell =
                    obj->decoded + channel * 0x10;
                for (int part = 0; part < 3; ++part) {
                    volatile float out = static_cast<float>(
                        static_cast<Real>(packed[part]) *
                            static_cast<Real>(
                                At<float>(scale, 0x0c + part * 4)) +
                        static_cast<Real>(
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
                        obj->coefficients + channel * 0x30;
                    const Real wide0 =
                        static_cast<Real>(bytes[0]) *
                            static_cast<Real>(At<float>(scale, 0x24)) +
                        static_cast<Real>(At<float>(scale, 0x18));
                    const Real wide1 =
                        static_cast<Real>(bytes[1]) *
                            static_cast<Real>(At<float>(scale, 0x28)) +
                        static_cast<Real>(At<float>(scale, 0x1c));
                    volatile float spill = static_cast<float>(
                        static_cast<Real>(bytes[2]) *
                            static_cast<Real>(At<float>(scale, 0x2c)) +
                        static_cast<Real>(At<float>(scale, 0x20)));
                    const float narrow2 = spill;
                    unsigned char* const cell =
                        obj->decoded + channel * 0x10;
                    volatile float out0 = static_cast<float>(
                        wide0 + static_cast<Real>(At<float>(cell, 0)));
                    At<float>(cell, 0) = out0;
                    volatile float out1 = static_cast<float>(
                        wide1 + static_cast<Real>(At<float>(cell, 4)));
                    At<float>(cell, 4) = out1;
                    volatile float out2 = static_cast<float>(
                        static_cast<Real>(narrow2) +
                        static_cast<Real>(At<float>(cell, 8)));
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
                            obj->coefficients + channel * 0x30;
                        const Real wide0 =
                            static_cast<Real>(bytes[0]) *
                                static_cast<Real>(
                                    At<float>(scale, 0x24)) +
                            static_cast<Real>(At<float>(scale, 0x18));
                        const Real wide1 =
                            static_cast<Real>(bytes[1]) *
                                static_cast<Real>(
                                    At<float>(scale, 0x28)) +
                            static_cast<Real>(At<float>(scale, 0x1c));
                        volatile float spill = static_cast<float>(
                            static_cast<Real>(bytes[2]) *
                                static_cast<Real>(
                                    At<float>(scale, 0x2c)) +
                            static_cast<Real>(At<float>(scale, 0x20)));
                        const float narrow2 = spill;
                        unsigned char* const cell =
                            obj->decoded + channel * 0x10;
                        volatile float out0 = static_cast<float>(
                            static_cast<Real>(At<float>(cell, 0)) -
                            wide0);
                        At<float>(cell, 0) = out0;
                        volatile float out1 = static_cast<float>(
                            static_cast<Real>(At<float>(cell, 4)) -
                            wide1);
                        At<float>(cell, 4) = out1;
                        volatile float out2 = static_cast<float>(
                            static_cast<Real>(At<float>(cell, 8)) -
                            static_cast<Real>(narrow2));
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
    obj->cachedKey = index;

    const int nextIndex = index + 1;
    float factor = 1.0f;
    bool measured;
    if (times == nullptr) {
        measured =
            !(static_cast<Real>(time) == static_cast<Real>(key));
        if (measured) {
            volatile float rounded = static_cast<float>(
                static_cast<Real>(time) - static_cast<Real>(key));
            factor = rounded;
        }
    } else if (index == 0) {
        measured = !(static_cast<Real>(time) ==
                     static_cast<Real>(0.0f));
        if (measured) {
            const int first = times[0];
            volatile float rounded = static_cast<float>(
                static_cast<Real>(time) /
                static_cast<Real>(first));
            factor = rounded;
        }
    } else {
        const int low = times[index - 1];
        measured =
            !(static_cast<Real>(time) == static_cast<Real>(low));
        if (measured) {
            const int high = times[index];
            volatile float rounded = static_cast<float>(
                (static_cast<Real>(time) -
                 static_cast<Real>(low)) /
                (static_cast<Real>(high) -
                 static_cast<Real>(low)));
            factor = rounded;
        }
    }

    unsigned short* const identifiers = ClipAt<unsigned short*>(clip, 0x04);
    unsigned char* const sink = static_cast<unsigned char*>(output);

    if (measured &&
        index < static_cast<int>(ClipAt<unsigned short>(clip, 0x0c)) - 1) {
        // 0x004A3D76..0x004A3DA1: the rows of the next key's frame.
        const int nextFrame = nextIndex >> shift;
        unsigned char* const nextRow =
            clip->payload +
            FrameStride4a3890(ClipAt<unsigned char>(clip, 0x10),
                              ClipAt<unsigned short>(clip, 0x0e)) *
                nextFrame +
            ClipAt<unsigned short>(clip, 0x0e) * 36 ;

        if (nextIndex == obj->cachedNext) {
            // 0x004A3DB2..0x004A3E39: the second buffer holds the next key.
            for (int channel = 0; channel < channels; ++channel) {
                unsigned char* const ahead =
                    obj->next + channel * 0x10;
                unsigned char* const cell =
                    obj->decoded + channel * 0x10;
                const unsigned id = identifiers[channel];
                for (int part = 0; part < 3; ++part) {
                    volatile float out = static_cast<float>(
                        (static_cast<Real>(At<float>(ahead, part * 4)) -
                         static_cast<Real>(At<float>(cell, part * 4))) *
                            static_cast<Real>(factor) +
                        static_cast<Real>(At<float>(cell, part * 4)));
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
                        obj->next + channel * 0x10;
                    unsigned char* const scale =
                        obj->coefficients + channel * 0x30;
                    for (int part = 0; part < 3; ++part) {
                        volatile float out = static_cast<float>(
                            static_cast<Real>(packed[part]) *
                                static_cast<Real>(
                                    At<float>(scale, 0x0c + part * 4)) +
                            static_cast<Real>(
                                At<float>(scale, part * 4)));
                        At<float>(ahead, part * 4) = out;
                    }
                    const unsigned id = identifiers[channel];
                    for (int part = 0; part < 3; ++part) {
                        unsigned char* const second =
                            obj->next + channel * 0x10;
                        unsigned char* const cell =
                            obj->decoded + channel * 0x10;
                        volatile float out = static_cast<float>(
                            (static_cast<Real>(
                                 At<float>(second, part * 4)) -
                             static_cast<Real>(
                                 At<float>(cell, part * 4))) *
                                static_cast<Real>(factor) +
                            static_cast<Real>(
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
                        obj->coefficients + channel * 0x30;
                    const Real wide0 =
                        static_cast<Real>(bytes[0]) *
                            static_cast<Real>(At<float>(scale, 0x24)) +
                        static_cast<Real>(At<float>(scale, 0x18));
                    const Real wide1 =
                        static_cast<Real>(bytes[1]) *
                            static_cast<Real>(At<float>(scale, 0x28)) +
                        static_cast<Real>(At<float>(scale, 0x1c));
                    volatile float spill = static_cast<float>(
                        static_cast<Real>(bytes[2]) *
                            static_cast<Real>(At<float>(scale, 0x2c)) +
                        static_cast<Real>(At<float>(scale, 0x20)));
                    const float narrow2 = spill;

                    const unsigned offset = channel * 0x10;
                    volatile float ahead0 = static_cast<float>(
                        wide0 + static_cast<Real>(At<float>(
                                    obj->decoded, offset)));
                    At<float>(obj->next, offset) = ahead0;
                    volatile float ahead1 = static_cast<float>(
                        wide1 + static_cast<Real>(At<float>(
                                    obj->decoded, offset + 4)));
                    At<float>(obj->next, offset + 4) = ahead1;
                    volatile float ahead2 = static_cast<float>(
                        static_cast<Real>(narrow2) +
                        static_cast<Real>(At<float>(
                            obj->decoded, offset + 8)));
                    At<float>(obj->next, offset + 8) = ahead2;

                    const unsigned id = identifiers[channel];
                    for (int part = 0; part < 3; ++part) {
                        unsigned char* const second =
                            obj->next + offset;
                        unsigned char* const cell =
                            obj->decoded + offset;
                        volatile float out = static_cast<float>(
                            (static_cast<Real>(
                                 At<float>(second, part * 4)) -
                             static_cast<Real>(
                                 At<float>(cell, part * 4))) *
                                static_cast<Real>(factor) +
                            static_cast<Real>(
                                At<float>(cell, part * 4)));
                        At<float>(sink, id * 4 + part * 4) = out;
                    }
                }
            }
            // 0x004A3F64 / 0x004A40A7.
            obj->cachedNext = nextIndex;
        }
    } else {
        // 0x004A40B0..0x004A40F8: the first buffer as it stands, word by
        // word.
        for (int channel = 0; channel < channels; ++channel) {
            const unsigned id = identifiers[channel];
            unsigned char* const cell =
                obj->decoded + channel * 0x10;
            StoreWord(sink, id * 4, LoadWord4a3890(cell, 0));
            StoreWord(sink, id * 4 + 4, LoadWord4a3890(cell, 4));
            StoreWord(sink, id * 4 + 8, LoadWord4a3890(cell, 8));
        }
    }

    // 0x004A40FA..0x004A420B: the trailing constant values after all
    // frames, three words each to three consecutive outputs. The original
    // computes the identifiers' address twice (0x004A4105, 0x004A4166).
    const int trailing = ClipAt<unsigned char>(clip, 0x11);
    if (trailing != 0) {
        const int keys = ClipAt<unsigned short>(clip, 0x0c);
        const int width = ClipAt<unsigned char>(clip, 0x10);
        const int lanes = ClipAt<unsigned short>(clip, 0x0e);

        unsigned char* cursor =
            clip->payload +
            FrameStride4a3890(width, lanes) *
                static_cast<unsigned>(keys >> width) +
            lanes * 36 ;

        const int spare = static_cast<int>(0x7fffffffu >> (31 - width)) & keys;
        if (spare > 0) {
            cursor = AlignUp4a3890(
                cursor,
                static_cast<unsigned>((spare + 1) *
                                      ClipAt<unsigned short>(clip, 0x0e) * 3) +
                    1u,
                ~1u);
        }
        if (ClipAt<unsigned short>(clip, 0x0e) == 0) {
            cursor = AlignUp4a3890(cursor, 1u, ~1u);
        }

        unsigned char* values = AlignUp4a3890(
            cursor, static_cast<unsigned>(trailing * 2) + 3u, ~3u);

        int taken = 0;
        do {
            unsigned id = *reinterpret_cast<unsigned short*>(cursor);
            cursor += 2;
            StoreWord(sink, id * 4u, LoadWord4a3890(values, 0));
            ++id;
            StoreWord(sink, id * 4u, LoadWord4a3890(values, 4));
            StoreWord(sink, id * 4u + 4u, LoadWord4a3890(values, 8));
            values += 12;
            ++taken;
        } while (taken < static_cast<int>(ClipAt<unsigned char>(clip, 0x11)));
    }

    return 1;
}
};
template<class Real> struct Value495db0 {
static constexpr unsigned kSlotArea=80;
constexpr static float kZero=0;
static unsigned LoadWord(void* base, unsigned offset) {
    unsigned value;
    __builtin_memcpy(&value, static_cast<unsigned char*>(base) + offset,
                     sizeof value);
    return value;
}

static unsigned FrameStride(int shift, int channels) {
    const unsigned rows = ((1u << shift) + 1u) *
                          static_cast<unsigned>(channels);
    return (rows * 3u + 1u) & ~1u;
}

static unsigned char* AlignUp(unsigned char* cursor, unsigned added,
                              unsigned mask) {
    const std::uintptr_t raw = reinterpret_cast<std::uintptr_t>(cursor) + added;
    return reinterpret_cast<unsigned char*>(raw & ~std::uintptr_t(~mask));
}

static bool Wanted(const unsigned* table, unsigned slot) {
    return (table[slot >> 5] & (1u << (slot & 0x1fu))) != 0u;
}


static unsigned char Run(void* self, float time, void* output,
                                         const unsigned* table) {
    auto* const obj = static_cast<DeltaValueSampler*>(self);
    if (obj->lastMask != table) {
        obj->cachedKey = -1;
        obj->cachedNext = -1;
        obj->lastMask = table;
    }

    auto* const clip = obj->clip;
    const int key = ::nfs::math::IntegerConversion::ToInt32FromFloat(static_cast<float>(time));
    unsigned short* const times = ClipAt<unsigned short*>(clip, 0x08);

    int index;
    if (times == nullptr) {
        if (key < 0) {
            index = 0;
        } else {
            const int keys = ClipAt<unsigned short>(clip, 0x0c);
            index = (key < keys) ? key : (keys - 1);
        }
    } else if (key < static_cast<int>(times[0])) {
        index = 0;
    } else {
        int cursor = obj->cachedKey;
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
                static_cast<int>(ClipAt<unsigned short>(clip, 0x0c)) - 2;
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

    const int shift = ClipAt<unsigned char>(clip, 0x10);
    const int fieldMask = static_cast<int>(0x7fffffffu >> (31 - shift));
    const int frame = index >> shift;
    const int step = fieldMask & index;
    const int cached = obj->cachedKey;
    const int cachedFrame = cached >> shift;
    const int channels = ClipAt<unsigned short>(clip, 0x0e);

    unsigned char* const rowBase = clip->payload +
                                   FrameStride(shift, channels) * frame +
                                   channels * 36 ;

    unsigned char slots[kSlotArea];
    for (int channel = 0; channel < channels; ++channel) {
        const unsigned identifier = ClipAt<unsigned short*>(clip, 0x04)[channel];
        slots[channel] = static_cast<unsigned char>(identifier / 12u);
    }

    bool rewound = false;
    if (index < cached) {
        rewound = ::nfs::anim::AllowCachedFrameWhenRewinding() == 0;
    }

    const int held = obj->cachedNext;
    if (index == held) {
        unsigned char* const first = obj->decoded;
        unsigned char* const second = obj->next;
        obj->decoded = second;
        obj->next = first;
        obj->cachedKey = held;
        obj->cachedNext = -1;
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
                    obj->coefficients + channel * 0x30;
                unsigned char* const cell =
                    obj->decoded + channel * 0x10;
                for (int part = 0; part < 3; ++part) {
                    volatile float out = static_cast<float>(
                        static_cast<Real>(packed[part]) *
                            static_cast<Real>(
                                At<float>(scale, 0x0c + part * 4)) +
                        static_cast<Real>(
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
                        obj->coefficients + channel * 0x30;
                    unsigned char* const cell =
                        obj->decoded + channel * 0x10;
                    const Real wide0 =
                        static_cast<Real>(bytes[0]) *
                            static_cast<Real>(At<float>(scale, 0x24)) +
                        static_cast<Real>(At<float>(scale, 0x18));
                    const Real wide1 =
                        static_cast<Real>(bytes[1]) *
                            static_cast<Real>(At<float>(scale, 0x28)) +
                        static_cast<Real>(At<float>(scale, 0x1c));
                    volatile float spill = static_cast<float>(
                        static_cast<Real>(bytes[2]) *
                            static_cast<Real>(At<float>(scale, 0x2c)) +
                        static_cast<Real>(At<float>(scale, 0x20)));
                    const float narrow2 = spill;
                    volatile float out0 = static_cast<float>(
                        wide0 + static_cast<Real>(At<float>(cell, 0)));
                    At<float>(cell, 0) = out0;
                    volatile float out1 = static_cast<float>(
                        wide1 + static_cast<Real>(At<float>(cell, 4)));
                    At<float>(cell, 4) = out1;
                    volatile float out2 = static_cast<float>(
                        static_cast<Real>(narrow2) +
                        static_cast<Real>(At<float>(cell, 8)));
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
                            obj->coefficients + channel * 0x30;
                        unsigned char* const cell =
                            obj->decoded + channel * 0x10;
                        const Real wide0 =
                            static_cast<Real>(bytes[0]) *
                                static_cast<Real>(
                                    At<float>(scale, 0x24)) +
                            static_cast<Real>(At<float>(scale, 0x18));
                        const Real wide1 =
                            static_cast<Real>(bytes[1]) *
                                static_cast<Real>(
                                    At<float>(scale, 0x28)) +
                            static_cast<Real>(At<float>(scale, 0x1c));
                        volatile float spill = static_cast<float>(
                            static_cast<Real>(bytes[2]) *
                                static_cast<Real>(
                                    At<float>(scale, 0x2c)) +
                            static_cast<Real>(At<float>(scale, 0x20)));
                        const float narrow2 = spill;
                        volatile float out0 = static_cast<float>(
                            static_cast<Real>(At<float>(cell, 0)) -
                            wide0);
                        At<float>(cell, 0) = out0;
                        volatile float out1 = static_cast<float>(
                            static_cast<Real>(At<float>(cell, 4)) -
                            wide1);
                        At<float>(cell, 4) = out1;
                        volatile float out2 = static_cast<float>(
                            static_cast<Real>(At<float>(cell, 8)) -
                            static_cast<Real>(narrow2));
                        At<float>(cell, 8) = out2;
                    }
                    delta -= channels * 3;
                    --left;
                } while (left != 0);
            }
        }
    }

    obj->cachedKey = index;

    const int nextIndex = index + 1;
    float factor = 1.0f;
    bool measured;
    if (times == nullptr) {
        measured =
            !(static_cast<Real>(time) == static_cast<Real>(key));
        if (measured) {
            volatile float rounded = static_cast<float>(
                static_cast<Real>(time) - static_cast<Real>(key));
            factor = rounded;
        }
    } else if (index == 0) {
        measured = !(static_cast<Real>(time) ==
                     static_cast<Real>(0.0f));
        if (measured) {
            const int first = times[0];
            volatile float rounded = static_cast<float>(
                static_cast<Real>(time) /
                static_cast<Real>(first));
            factor = rounded;
        }
    } else {
        const int low = times[index - 1];
        measured =
            !(static_cast<Real>(time) == static_cast<Real>(low));
        if (measured) {
            const int high = times[index];
            volatile float rounded = static_cast<float>(
                (static_cast<Real>(time) -
                 static_cast<Real>(low)) /
                (static_cast<Real>(high) -
                 static_cast<Real>(low)));
            factor = rounded;
        }
    }

    unsigned short* const identifiers = ClipAt<unsigned short*>(clip, 0x04);
    unsigned char* const sink = static_cast<unsigned char*>(output);

    if (measured &&
        index < static_cast<int>(ClipAt<unsigned short>(clip, 0x0c)) - 1) {
        const int nextFrame = nextIndex >> shift;
        unsigned char* const nextRow =
            clip->payload +
            FrameStride(ClipAt<unsigned char>(clip, 0x10),
                        ClipAt<unsigned short>(clip, 0x0e)) *
                nextFrame +
            ClipAt<unsigned short>(clip, 0x0e) * 36 ;

        if (nextIndex == obj->cachedNext) {
            for (int channel = 0; channel < channels; ++channel) {
                if (!Wanted(table, slots[channel])) {
                    continue;
                }
                unsigned char* const cell =
                    obj->decoded + channel * 0x10;
                unsigned char* const ahead =
                    obj->next + channel * 0x10;
                const unsigned id = identifiers[channel];
                for (int part = 0; part < 3; ++part) {
                    volatile float out = static_cast<float>(
                        (static_cast<Real>(At<float>(ahead, part * 4)) -
                         static_cast<Real>(At<float>(cell, part * 4))) *
                            static_cast<Real>(factor) +
                        static_cast<Real>(At<float>(cell, part * 4)));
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
                    obj->coefficients + channel * 0x30;
                unsigned char* const ahead =
                    obj->next + channel * 0x10;
                for (int part = 0; part < 3; ++part) {
                    volatile float out = static_cast<float>(
                        static_cast<Real>(packed[part]) *
                            static_cast<Real>(
                                At<float>(scale, 0x0c + part * 4)) +
                        static_cast<Real>(At<float>(scale, part * 4)));
                    At<float>(ahead, part * 4) = out;
                }
                obj->cachedNext = nextIndex;
                unsigned char* const cell =
                    obj->decoded + channel * 0x10;
                const unsigned id = identifiers[channel];
                for (int part = 0; part < 3; ++part) {
                    volatile float out = static_cast<float>(
                        (static_cast<Real>(At<float>(ahead, part * 4)) -
                         static_cast<Real>(At<float>(cell, part * 4))) *
                            static_cast<Real>(factor) +
                        static_cast<Real>(At<float>(cell, part * 4)));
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
                    obj->coefficients + channel * 0x30;
                unsigned char* const cell =
                    obj->decoded + channel * 0x10;
                unsigned char* const ahead =
                    obj->next + channel * 0x10;
                const Real wide0 =
                    static_cast<Real>(bytes[0]) *
                        static_cast<Real>(At<float>(scale, 0x24)) +
                    static_cast<Real>(At<float>(scale, 0x18));
                const Real wide1 =
                    static_cast<Real>(bytes[1]) *
                        static_cast<Real>(At<float>(scale, 0x28)) +
                    static_cast<Real>(At<float>(scale, 0x1c));
                volatile float spill = static_cast<float>(
                    static_cast<Real>(bytes[2]) *
                        static_cast<Real>(At<float>(scale, 0x2c)) +
                    static_cast<Real>(At<float>(scale, 0x20)));
                const float narrow2 = spill;
                obj->cachedNext = nextIndex;

                volatile float ahead0 = static_cast<float>(
                    wide0 + static_cast<Real>(At<float>(cell, 0)));
                At<float>(ahead, 0) = ahead0;
                volatile float ahead1 = static_cast<float>(
                    wide1 + static_cast<Real>(At<float>(cell, 4)));
                At<float>(ahead, 4) = ahead1;
                volatile float ahead2 = static_cast<float>(
                    static_cast<Real>(narrow2) +
                    static_cast<Real>(At<float>(cell, 8)));
                At<float>(ahead, 8) = ahead2;

                const unsigned id = identifiers[channel];
                volatile float out0 = static_cast<float>(
                    wide0 * static_cast<Real>(factor) +
                    static_cast<Real>(At<float>(cell, 0)));
                At<float>(sink, id * 4) = out0;
                volatile float out1 = static_cast<float>(
                    wide1 * static_cast<Real>(factor) +
                    static_cast<Real>(At<float>(cell, 4)));
                At<float>(sink, id * 4 + 4) = out1;
                volatile float out2 = static_cast<float>(
                    static_cast<Real>(narrow2) *
                        static_cast<Real>(factor) +
                    static_cast<Real>(At<float>(cell, 8)));
                At<float>(sink, id * 4 + 8) = out2;
            }
        }
    } else {
        for (int channel = 0; channel < channels; ++channel) {
            if (!Wanted(table, slots[channel])) {
                continue;
            }
            unsigned char* const cell =
                obj->decoded + channel * 0x10;
            const unsigned id = identifiers[channel];
            StoreWord(sink, id * 4, LoadWord(cell, 0));
            StoreWord(sink, id * 4 + 4, LoadWord(cell, 4));
            StoreWord(sink, id * 4 + 8, LoadWord(cell, 8));
        }
    }

    const int trailing = ClipAt<unsigned char>(clip, 0x11);
    if (trailing != 0) {
        const int keys = ClipAt<unsigned short>(clip, 0x0c);
        const int width = ClipAt<unsigned char>(clip, 0x10);
        const int lanes = ClipAt<unsigned short>(clip, 0x0e);

        unsigned char* cursor =
            clip->payload +
            FrameStride(width, lanes) * static_cast<unsigned>(keys >> width) +
            lanes * 36 ;

        const int spare = static_cast<int>(0x7fffffffu >> (31 - width)) & keys;
        if (spare > 0) {
            cursor = AlignUp(
                cursor,
                static_cast<unsigned>((spare + 1) *
                                      ClipAt<unsigned short>(clip, 0x0e) * 3) + 1u,
                ~1u);
        }
        if (ClipAt<unsigned short>(clip, 0x0e) == 0) {
            cursor = AlignUp(cursor, 1u, ~1u);
        }

        unsigned char* values =
            AlignUp(cursor, static_cast<unsigned>(trailing * 2) + 3u, ~3u);

        int taken = 0;
        do {
            unsigned short id = *reinterpret_cast<unsigned short*>(cursor);
            cursor += 2;
            if (Wanted(table, id / 12u)) {
                StoreWord(sink, id * 4u, LoadWord(values, 0));
                ++id;
                StoreWord(sink, id * 4u, LoadWord(values, 4));
                ++id;
                StoreWord(sink, id * 4u, LoadWord(values, 8));
            }
            values += 12;
            ++taken;
        } while (taken < static_cast<int>(ClipAt<unsigned char>(clip, 0x11)));
    }

    return 1;
}
};
}
void PrepareDeltaValue(DeltaValueSampler& state,bool triple){
 if(state.decoded)return;
 auto& clip=*state.clip;const unsigned channels=ClipAt<unsigned short>(&clip,14);if(!channels)return;
 const unsigned components=triple?3u:1u;
 state.decoded=static_cast<unsigned char*>(state.allocator->allocate(state.allocator->context,channels*(triple?16:4)));
 state.next=static_cast<unsigned char*>(state.allocator->allocate(state.allocator->context,channels*(triple?16:4)));
 state.coefficients=static_cast<unsigned char*>(state.allocator->allocate(state.allocator->context,channels*components*16));
 math::WithPrecision([&]<class Real>(){
  for(unsigned channel=0;channel<ClipAt<unsigned short>(&clip,14);++channel){
   const unsigned char* record=clip.payload+channel*components*12;unsigned char* output=state.coefficients+channel*components*16;
   float span[3];for(unsigned axis=0;axis<components;++axis)std::memcpy(span+axis,record+components*4+axis*4,4);
   for(unsigned axis=0;axis<components;++axis){
    std::memcpy(output+axis*4,record+axis*4,4);std::memcpy(output+components*4+axis*4,record+components*4+axis*4,4);
    At<float>(output,components*4+axis*4)=Real(At<float>(output,components*4+axis*4))*(1.0f/65535.0f);
    At<float>(output,components*8+axis*4)=(Real(At<unsigned short>(record,components*8+axis*2))*Real(span[axis]))*(2.0f/65535.0f)-Real(span[axis]);
    At<float>(output,components*12+axis*4)=(Real(At<unsigned short>(record,components*10+axis*2))*Real(span[axis]))*(2.0f/65535.0f);
    At<float>(output,components*12+axis*4)=Real(At<float>(output,components*12+axis*4))*(1.0f/255.0f);
   }
  }
 });
}
unsigned char SampleDeltaValue(DeltaValueSampler& state,float time,void* output,const unsigned* mask){
 return math::WithPrecision([&]<class Real>(){return Value4a3190<Real>::Run(&state,time,output,const_cast<unsigned*>(mask));});
}
unsigned char SampleDeltaTriple(DeltaValueSampler& state,unsigned time,void* output,const unsigned* mask){
 return math::WithPrecision([&]<class Real>(){return Value4a3890<Real>::Run(&state,time,output,const_cast<unsigned*>(mask));});
}
}
