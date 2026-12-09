#if defined(__x86_64__)
#include "game/anim/blending/rotation_sampler.h"
#include <bit>
namespace nfs::anim {
unsigned char SampleMasked_4a4c70(void* self, unsigned time, const unsigned* mask, void* output){return SampleDeltaQuaternion(*static_cast<DeltaQuaternionSampler*>(self),time,output,mask);}
}
#else
#include "core/original_data/shared/angular_and_sample_constants.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/anim/blending/reverse_sample_policy.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/x87.h"
#include "game/anim/legacy/class_00895868.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void NFS_THISCALL Open_4a4250(void* self);
}  // namespace nfs::audio
namespace nfs::math {
void RestoreQuaternionScalar(int negative, float* quaternion);
}  // namespace nfs::math
namespace nfs::sweep39 {
void NFS_THISCALL UnpackPackedRotation_494930(const void* self, float* result);
}  // namespace nfs::sweep39



// Sampling of a delta-compressed rotation clip under a channel mask: slot 19
// (+0x4C) of vtable_00895868, the body 0x004A42C0 (anim/deltaquatsample.cpp)
// hands itself to when its third argument is not null. Belongs next to
// src/game/anim/legacy/deltaquatsample.cpp, whose header describes the object and
// the frame layout; the arithmetic here is the same, step for step.
//
// Two things differ from 0x004A42C0. Every per-channel step is gated by the
// channel's bit in the mask -- bit (id & 31) of word id >> 5, with id the
// byte from the clip's channel ids at +0x0C -- and the delta cursors move on
// whether or not the bit is set. And the cached key at +0x1C is written as
// usual and then set to -1 before returning.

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

constexpr auto kOne_4a4c70 = NFS_DATA_LOCATION(sharedUnitAndBaseInterface);         // 1.0f
constexpr auto kZero_4a4c70 = NFS_DATA_LOCATION(sharedFloatZero);        // 0.0f
constexpr auto kHalfByte_4a4c70 = NFS_DATA_LOCATION(sharedSignedByteNormalizationScale);    // 1/127
constexpr auto kByte_4a4c70 = NFS_DATA_LOCATION(animationByteScale);        // 1/255
constexpr auto kHalfWord_4a4c70 = NFS_DATA_LOCATION(sharedFloat0p00006103702);    // 2/32767
constexpr auto kWord_4a4c70 = NFS_DATA_LOCATION(sharedFloat0p000030518044);        // 2/65535

// A float the original reads back from memory after storing it: the load
// has to see the rounded cell, not a wider value GCC kept in a register.
inline long double Load_4a4c70(const float* cell) {
    return *static_cast<const volatile float*>(cell);
}


// The channel's bit in the caller's mask (`test [mask+(id>>5)*4],1<<id`).
inline bool Wanted_4a4c70(const unsigned* mask, unsigned id) {
    return (mask[id >> 5] & (1u << (id & 0x1f))) != 0;
}

// The tail every decode ends in (0x004948C0 with the sum computed by the
// caller): `fcom 1.0; test ah,0x41; jne` -- a sum above one, ordered, is
// normalised and gets a fourth component of nought (an integer store);
// otherwise, unordered included, the fourth is the root of what is left,
// negated when the flag is set.
inline void Finish_4a4c70(float* quaternion, long double sum, int negative) {
    const long double one = Global<float>(NFS_LOCATION_ADDRESS(kOne_4a4c70));
    if (sum > one) {
        const long double inverse = one / ::nfs::SquareRoot(sum);
        At<int>(quaternion, 0xc) = 0;
        quaternion[0] = static_cast<float>(inverse * Load_4a4c70(quaternion));
        quaternion[1] =
            static_cast<float>(inverse * Load_4a4c70(quaternion + 1));
        quaternion[2] =
            static_cast<float>(inverse * Load_4a4c70(quaternion + 2));
        return;
    }
    const long double scalar = ::nfs::SquareRoot(one - sum);
    quaternion[3] = static_cast<float>(scalar);
    if (negative != 0) {
        quaternion[3] = static_cast<float>(-scalar);
    }
}

inline long double Decoded_4a4c70(unsigned value, float scale,
                                  unsigned constant, float offset) {
    return static_cast<long double>(static_cast<int>(value)) * scale *
               Global<float>(constant) +
           offset;
}

inline long double Unpacked_4a4c70(unsigned value, unsigned constant) {
    return static_cast<long double>(static_cast<int>(value)) *
               Global<float>(constant) -
           Global<float>(NFS_LOCATION_ADDRESS(kOne_4a4c70));
}

}  // namespace

// 0x004A4250 -- thiscall, no stack words, bare `ret`: sets the object up.
using Prepare4a4c70Fn = void NFS_THISCALL(void* self);
// 0x00494820 -- thiscall, one stack word, `ret 0x4`: six floats (24 bytes)
// unpacked from the twelve-byte table entry in ecx.
using Unpack4a4c70Fn = void NFS_THISCALL(const void* entry, float* out);
// 0x00494930 -- thiscall, one stack word, `ret 0x4`: a six-byte record in
// ecx decoded into sixteen bytes.
using Prime4a4c70Fn = void NFS_THISCALL(const void* record, float* out);
// 0x004948C0 -- cdecl, two words, bare `ret`: the fourth component restored.
using Restore4a4c70Fn = void(int negative, float* quaternion);
// 0x00496C10 -- three pointers in eax, edx, ecx and the factor on the stack,
// bare `ret`: regparm(3), caller cleans up.
using Blend4a4c70Fn = void NFS_REGPARM3(void* from, void* to, void* slot,
                                        float at);

// 0x004A4C70, 2759 bytes. Samples the clip at `time` into `output` (+0x10,
// 0x30 bytes a channel id), only the channels whose bit is set in `mask`.
// Answers 1 (`mov al,0x1` at 0x004A572E). thiscall, three stack words,
// `ret 0xc`.
unsigned char NFS_THISCALL SampleMasked_4a4c70(void* self, unsigned timeBits,
                                               const unsigned* mask,
                                               void* output) {
    auto* const obj = static_cast<::nfs::anim::Class_00895868*>(self);
    const float time = __builtin_bit_cast(float, timeBits);

    ::nfs::Named<Prepare4a4c70Fn>(&::nfs::audio::Open_4a4250)(self);

    void* const clip = obj->field_c;
    unsigned char* const slots = static_cast<unsigned char*>(output) + 0x10;

    if (At<unsigned char>(clip, 0x06) != 0) {
        // 0x004A4C94..0x004A4D1F: the key number and its position.
        const int key = ::nfs::math::IntegerConversion::ToInt32FromFloatBits(timeBits);
        unsigned short* const times = At<unsigned short*>(clip, 0x08);

        int index;
        if (times == nullptr) {
            if (key < 0) {
                index = 0;
            } else {
                const int keys = At<unsigned short>(clip, 0x04);
                index = (key < keys) ? key : (keys - 1);
            }
        } else if (key < static_cast<int>(times[0])) {
            index = 0;
        } else {
            int cursor = obj->field_1c;
            cursor = (cursor < 1) ? 0 : (cursor - 1);
            unsigned short* walk = times + cursor;
            if (static_cast<int>(*walk) > key) {
                while (cursor > 0) {
                    if (static_cast<int>(*walk) <= key) {
                        break;
                    }
                    --cursor;
                    --walk;
                }
            } else {
                const int last =
                    static_cast<int>(At<unsigned short>(clip, 0x04)) - 2;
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

        // 0x004A4D22..0x004A4E04: frame, fraction, and where to start.
        const unsigned char* const ids = At<unsigned char*>(clip, 0x0c);
        const int shift = At<unsigned char>(clip, 0x10);
        const int fieldMask = static_cast<int>(0x7fffffffu >> (31 - shift));
        const int frame = index >> shift;
        const int fraction = fieldMask & index;
        const int cached = obj->field_1c;
        const int cachedFrame = cached >> shift;
        unsigned char* const base =
            obj->field_14 + obj->field_18 * frame;

        bool rewound = false;
        if (index < cached) {
            rewound = ::nfs::anim::AllowCachedFrameWhenRewinding() == 0;
        }

        int from;
        if (cached != -1 && frame == cachedFrame && fraction != 0 &&
            !rewound) {
            from = cached & fieldMask;
        } else {
            // 0x004A4DA8..0x004A4DFE: the wanted channels primed from their
            // records.
            int taken = 0;
            if (At<unsigned char>(clip, 0x06) != 0) {
                unsigned offset = 0;
                unsigned char* record = base;
                do {
                    if (Wanted_4a4c70(mask, ids[taken])) {
                        ::nfs::Named<Prime4a4c70Fn>(&::nfs::sweep39::UnpackPackedRotation_494930)(
                            record,
                            reinterpret_cast<float*>(
                                obj->field_24 + offset));
                    }
                    ++taken;
                    offset += 0x10;
                    record += 6;
                } while (taken <
                         static_cast<int>(At<unsigned char>(clip, 0x06)));
            }
            from = 0;
        }

        float quant[6];
        if (from < fraction) {
            // 0x004A4E0E..0x004A4F26: deltas added, step by step forwards.
            const int count = At<unsigned char>(clip, 0x06);
            const int skip = (from + 2) * count;
            const unsigned char* delta = base + skip * 2 + skip;
            int steps = fraction - from;
            do {
                int taken = 0;
                if (At<unsigned char>(clip, 0x06) != 0) {
                    unsigned offset = 0;
                    unsigned entry = 0;
                    do {
                        if (Wanted_4a4c70(mask, ids[taken])) {
                            ::nfs::CodeAt<Unpack4a4c70Fn>(0x00494820u)(
                                obj->field_10 + entry,
                                quant);
                            const unsigned b0 =
                                static_cast<unsigned char>(delta[0] >> 1);
                            const unsigned b1 = delta[1];
                            const unsigned b2 = delta[2];
                            const long double x = Decoded_4a4c70(
                                b0, quant[3], NFS_LOCATION_ADDRESS(kHalfByte_4a4c70), quant[0]);
                            const long double y = Decoded_4a4c70(
                                b1, quant[4], NFS_LOCATION_ADDRESS(kByte_4a4c70), quant[1]);
                            volatile float z =
                                static_cast<float>(Decoded_4a4c70(
                                    b2, quant[5], NFS_LOCATION_ADDRESS(kByte_4a4c70), quant[2]));
                            float* cell = reinterpret_cast<float*>(
                                obj->field_24 + offset);
                            cell[0] = static_cast<float>(x + cell[0]);
                            cell = reinterpret_cast<float*>(
                                obj->field_24 + offset + 4);
                            cell[0] = static_cast<float>(y + cell[0]);
                            cell = reinterpret_cast<float*>(
                                obj->field_24 + offset + 8);
                            const long double zr = z;
                            cell[0] = static_cast<float>(zr + cell[0]);
                        }
                        entry += 0xc;
                        delta += 3;
                        ++taken;
                        offset += 0x10;
                    } while (taken <
                             static_cast<int>(At<unsigned char>(clip, 0x06)));
                }
            } while (--steps != 0);

            // 0x004A4F2C..0x004A5000: the step landed on is renormalised,
            // the arithmetic of 0x004948C0 written in place.
            const int landed = (fraction + 1) * At<unsigned char>(clip, 0x06);
            const unsigned char* flags = base + landed * 2 + landed;
            if (At<unsigned char>(clip, 0x06) != 0) {
                unsigned offset = 0;
                int taken = 0;
                do {
                    if (Wanted_4a4c70(mask, ids[taken])) {
                        float* const cell = reinterpret_cast<float*>(
                            obj->field_24 + offset);
                        const long double z = Load_4a4c70(cell + 2);
                        const long double y = Load_4a4c70(cell + 1);
                        const long double x = Load_4a4c70(cell);
                        const int negative = flags[0] & 1;
                        Finish_4a4c70(cell, x * x + y * y + z * z, negative);
                    }
                    flags += 3;
                    ++taken;
                    offset += 0x10;
                } while (taken <
                         static_cast<int>(At<unsigned char>(clip, 0x06)));
            }
        } else if (from > fraction) {
            // 0x004A500B..0x004A513A: deltas taken away, backwards, the last
            // channel of each step first.
            const int count = At<unsigned char>(clip, 0x06);
            const int skip = (from + 2) * count;
            const unsigned char* delta = base + skip * 2 + skip - 3;
            const int first = from - 1;
            if (first >= fraction) {
                int steps = first - fraction + 1;
                do {
                    int channel = At<unsigned char>(clip, 0x06) - 1;
                    if (channel >= 0) {
                        unsigned offset = static_cast<unsigned>(channel) << 4;
                        unsigned entry = static_cast<unsigned>(channel * 3)
                                         << 2;
                        do {
                            if (Wanted_4a4c70(mask, ids[channel])) {
                                ::nfs::CodeAt<Unpack4a4c70Fn>(0x00494820u)(
                                    obj->field_10 + entry,
                                    quant);
                                const unsigned b0 =
                                    static_cast<unsigned char>(delta[0] >> 1);
                                const unsigned b1 = delta[1];
                                const unsigned b2 = delta[2];
                                const long double x = Decoded_4a4c70(
                                    b0, quant[3], NFS_LOCATION_ADDRESS(kHalfByte_4a4c70), quant[0]);
                                const long double y = Decoded_4a4c70(
                                    b1, quant[4], NFS_LOCATION_ADDRESS(kByte_4a4c70), quant[1]);
                                volatile float z =
                                    static_cast<float>(Decoded_4a4c70(
                                        b2, quant[5], NFS_LOCATION_ADDRESS(kByte_4a4c70),
                                        quant[2]));
                                float* cell = reinterpret_cast<float*>(
                                    obj->field_24 + offset);
                                cell[0] = static_cast<float>(cell[0] - x);
                                cell = reinterpret_cast<float*>(
                                    obj->field_24 + offset +
                                    4);
                                cell[0] = static_cast<float>(cell[0] - y);
                                cell = reinterpret_cast<float*>(
                                    obj->field_24 + offset +
                                    8);
                                const long double zr = z;
                                cell[0] = static_cast<float>(cell[0] - zr);
                            }
                            delta -= 3;
                            entry -= 0xc;
                            offset -= 0x10;
                        } while (--channel >= 0);
                    }
                } while (--steps != 0);
            }

            // 0x004A5140..0x004A51AF: 0x004948C0 for every wanted channel.
            const int landed = (fraction + 1) * At<unsigned char>(clip, 0x06);
            const unsigned char* flags = base + landed * 2 + landed;
            if (At<unsigned char>(clip, 0x06) != 0) {
                unsigned offset = 0;
                int taken = 0;
                do {
                    if (Wanted_4a4c70(mask, ids[taken])) {
                        ::nfs::Named<Restore4a4c70Fn>(&::nfs::math::RestoreQuaternionScalar)(
                            flags[0] & 1,
                            reinterpret_cast<float*>(
                                obj->field_24 + offset));
                    }
                    offset += 0x10;
                    flags += 3;
                    ++taken;
                } while (taken <
                         static_cast<int>(At<unsigned char>(clip, 0x06)));
            }
        }

        // 0x004A51B1..0x004A525A: the blend factor between the two keys.
        // The original stores it over its own time argument; `test ah,0x44;
        // jnp` takes only the ordered "equal" to the copy below.
        obj->field_1c = index;
        const int next = index + 1;

        bool exact;
        volatile float blend = 0.0f;
        if (times == nullptr) {
            exact = static_cast<long double>(time) ==
                    static_cast<long double>(key);
            if (!exact) {
                blend = static_cast<float>(static_cast<long double>(time) -
                                           static_cast<long double>(key));
            }
        } else if (index == 0) {
            exact = static_cast<long double>(time) ==
                    static_cast<long double>(Global<float>(NFS_LOCATION_ADDRESS(kZero_4a4c70)));
            if (!exact) {
                const int first = times[0];
                blend = static_cast<float>(static_cast<long double>(time) /
                                           static_cast<long double>(first));
            }
        } else {
            const int low = times[index - 1];
            exact = static_cast<long double>(time) ==
                    static_cast<long double>(low);
            if (!exact) {
                const int high = times[index];
                blend = static_cast<float>(
                    (static_cast<long double>(time) -
                     static_cast<long double>(low)) /
                    (static_cast<long double>(high) -
                     static_cast<long double>(low)));
            }
        }

        const bool interpolate =
            !exact &&
            index < static_cast<int>(At<unsigned short>(clip, 0x04)) - 1;

        if (!interpolate) {
            // 0x004A557E..0x004A55EB: the decode buffer copied out as is.
            if (At<unsigned char>(clip, 0x06) != 0) {
                unsigned offset = 0;
                int taken = 0;
                do {
                    const unsigned id = ids[taken];
                    if (Wanted_4a4c70(mask, id)) {
                        unsigned char* const to = slots + id * 0x30;
                        const unsigned char* const from16 =
                            obj->field_24 + offset;
                        At<int>(to, 0x0) =
                            *reinterpret_cast<const int*>(from16);
                        At<int>(to, 0x4) =
                            *reinterpret_cast<const int*>(from16 + 0x4);
                        At<int>(to, 0x8) =
                            *reinterpret_cast<const int*>(from16 + 0x8);
                        At<int>(to, 0xc) =
                            *reinterpret_cast<const int*>(from16 + 0xc);
                    }
                    ++taken;
                    offset += 0x10;
                } while (taken <
                         static_cast<int>(At<unsigned char>(clip, 0x06)));
            }
        } else {
            const int nextFrame = next >> shift;
            unsigned char* const nextBase =
                obj->field_14 +
                obj->field_18 * nextFrame;
            float target[4];
            if (nextFrame != frame) {
                // 0x004A527F..0x004A53CD: the next key opens a new frame;
                // its six-byte record is the target.
                if (At<unsigned char>(clip, 0x06) != 0) {
                    const unsigned char* record = nextBase;
                    unsigned offset = 0;
                    int taken = 0;
                    do {
                        const unsigned id = ids[taken];
                        if (Wanted_4a4c70(mask, id)) {
                            const unsigned short w0 =
                                *reinterpret_cast<const unsigned short*>(
                                    record);
                            const unsigned w1 =
                                *reinterpret_cast<const unsigned short*>(
                                    record + 2);
                            const unsigned w2 =
                                *reinterpret_cast<const unsigned short*>(
                                    record + 4);
                            target[0] = static_cast<float>(Unpacked_4a4c70(
                                static_cast<unsigned short>(w0 >> 1),
                                NFS_LOCATION_ADDRESS(kHalfWord_4a4c70)));
                            target[1] = static_cast<float>(
                                Unpacked_4a4c70(w1, NFS_LOCATION_ADDRESS(kWord_4a4c70)));
                            target[2] = static_cast<float>(
                                Unpacked_4a4c70(w2, NFS_LOCATION_ADDRESS(kWord_4a4c70)));
                            const long double x = Load_4a4c70(target);
                            const long double z = Load_4a4c70(target + 2);
                            const long double y = Load_4a4c70(target + 1);
                            Finish_4a4c70(target, x * x + z * z + y * y,
                                          w0 & 1);
                            ::nfs::CodeAt<Blend4a4c70Fn>(0x00496c10u)(
                                obj->field_24 + offset,
                                target, slots + id * 0x30, blend);
                        }
                        ++taken;
                        record += 6;
                        offset += 0x10;
                    } while (taken <
                             static_cast<int>(At<unsigned char>(clip, 0x06)));
                }
            } else {
                // 0x004A53D8..0x004A5574: the next key is one more step of
                // the same frame; the target is the buffer plus its delta.
                const int skip = (fraction + 2) * At<unsigned char>(clip, 0x06);
                const unsigned char* delta = nextBase + skip * 2 + skip;
                if (At<unsigned char>(clip, 0x06) != 0) {
                    unsigned offset = 0;
                    unsigned entry = 0;
                    int taken = 0;
                    do {
                        const unsigned id = ids[taken];
                        if (Wanted_4a4c70(mask, id)) {
                            ::nfs::CodeAt<Unpack4a4c70Fn>(0x00494820u)(
                                obj->field_10 + entry,
                                quant);
                            const unsigned char head = delta[0];
                            const unsigned b0 =
                                static_cast<unsigned char>(head >> 1);
                            const unsigned b1 = delta[1];
                            const unsigned b2 = delta[2];
                            const long double x = Decoded_4a4c70(
                                b0, quant[3], NFS_LOCATION_ADDRESS(kHalfByte_4a4c70), quant[0]);
                            const long double y = Decoded_4a4c70(
                                b1, quant[4], NFS_LOCATION_ADDRESS(kByte_4a4c70), quant[1]);
                            volatile float z =
                                static_cast<float>(Decoded_4a4c70(
                                    b2, quant[5], NFS_LOCATION_ADDRESS(kByte_4a4c70), quant[2]));
                            float* const cell = reinterpret_cast<float*>(
                                obj->field_24 + offset);
                            target[0] = static_cast<float>(x + cell[0]);
                            target[1] = static_cast<float>(y + cell[1]);
                            const long double zr = z;
                            const long double wide = zr + cell[2];
                            target[2] = static_cast<float>(wide);
                            const long double sum =
                                wide * Load_4a4c70(target + 2) +
                                Load_4a4c70(target + 1) *
                                    Load_4a4c70(target + 1) +
                                Load_4a4c70(target) * Load_4a4c70(target);
                            Finish_4a4c70(target, sum, head & 1);
                            ::nfs::CodeAt<Blend4a4c70Fn>(0x00496c10u)(
                                cell, target, slots + id * 0x30, blend);
                        }
                        offset += 0x10;
                        delta += 3;
                        ++taken;
                        entry += 0xc;
                    } while (taken <
                             static_cast<int>(At<unsigned char>(clip, 0x06)));
                }
            }
        }
    }

    // 0x004A55ED..0x004A571E: the second kind, decoded straight into the
    // output. The mask is asked with the FIRST kind's id of the same number
    // (the clip's ids at +0x0C), the slot is chosen by +0x28 -- as the
    // original does. The third component stays wide on the stack for the
    // sum.
    if (At<unsigned char>(clip, 0x07) != 0) {
        const unsigned char* const ids = At<unsigned char*>(clip, 0x0c);
        unsigned offset = 0;
        int taken = 0;
        do {
            if (Wanted_4a4c70(mask, ids[taken])) {
                const unsigned id = obj->field_28[taken];
                const unsigned char* const record =
                    obj->field_2c + offset;
                float* const cell =
                    reinterpret_cast<float*>(slots + id * 0x30);
                const unsigned short w0 =
                    *reinterpret_cast<const unsigned short*>(record);
                cell[0] = static_cast<float>(Unpacked_4a4c70(
                    static_cast<unsigned short>(w0 >> 1), NFS_LOCATION_ADDRESS(kHalfWord_4a4c70)));
                cell[1] = static_cast<float>(Unpacked_4a4c70(
                    *reinterpret_cast<const unsigned short*>(record + 2),
                    NFS_LOCATION_ADDRESS(kWord_4a4c70)));
                const long double z = Unpacked_4a4c70(
                    *reinterpret_cast<const unsigned short*>(record + 4),
                    NFS_LOCATION_ADDRESS(kWord_4a4c70));
                cell[2] = static_cast<float>(z);
                const long double y = Load_4a4c70(cell + 1);
                const long double x = Load_4a4c70(cell);
                Finish_4a4c70(cell, x * x + y * y + z * z, record[0] & 1);
            }
            ++taken;
            offset += 6;
        } while (taken < static_cast<int>(At<unsigned char>(clip, 0x07)));
    }

    // 0x004A5725: the cached key is dropped whichever way the call went.
    obj->field_1c = -1;
    return 1;
}

}  // namespace nfs::anim

NFS_BIND_CODE(0x004a4c70, nfs::anim::SampleMasked_4a4c70);
NFS_DIAGNOSTIC_CODE(0x004a4c70, nfs::anim::SampleMasked_4a4c70);

#endif
