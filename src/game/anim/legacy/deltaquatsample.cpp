#if defined(__x86_64__)
#include "game/anim/blending/rotation_sampler.h"
#include <bit>
namespace nfs::anim {
unsigned char Sample_4a42c0(void* self, unsigned time, void* output, void* extra){return SampleDeltaQuaternion(*static_cast<DeltaQuaternionSampler*>(self),time,output,static_cast<const unsigned*>(extra));}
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



// Sampling of a delta-compressed rotation clip: slot 6 of vtable_00895868,
// the same class whose slot 26 is Sample_4a58c0 (anim/keysample.cpp). The
// object layout is the one described there: the clip at +0x0C (channel count
// +0x06, count of the second kind +0x07, channel ids +0x0C, optional key
// times +0x08, key count +0x04, fraction width +0x10), frames of +0x18 bytes
// from +0x14, the decode buffer at +0x24, the quantisation table at +0x10,
// the second kind's ids at +0x28 and six-byte records at +0x2C.
//
// A frame starts with one six-byte record per channel (three words, the low
// bit of the first word is the sign of the fourth component), followed by
// one three-byte delta per channel for every step inside the frame. A delta
// is decoded against a 24-byte scale/offset block that 0x00494820 unpacks
// from the quantisation table, twelve bytes per channel.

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

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

constexpr auto kOne_4a42c0 = NFS_DATA_LOCATION(sharedUnitAndBaseInterface);         // 1.0f
constexpr auto kZero_4a42c0 = NFS_DATA_LOCATION(sharedFloatZero);        // 0.0f
constexpr auto kHalfByte_4a42c0 = NFS_DATA_LOCATION(sharedSignedByteNormalizationScale);    // 1/127
constexpr auto kByte_4a42c0 = NFS_DATA_LOCATION(animationByteScale);        // 1/255
constexpr auto kHalfWord_4a42c0 = NFS_DATA_LOCATION(sharedFloat0p00006103702);    // 2/32767
constexpr auto kWord_4a42c0 = NFS_DATA_LOCATION(sharedFloat0p000030518044);        // 2/65535

// A float the original reads back from memory after storing it: the load
// has to see the rounded cell, not a wider value GCC kept in a register.
inline long double Load_4a42c0(const float* cell) {
    return *static_cast<const volatile float*>(cell);
}


// The tail every decode ends in, the same as 0x004948C0 but with the sum
// computed by the caller: a vector longer than one is normalised and gets a
// fourth component of nought (an integer store), otherwise the fourth is the
// root of what is left, negated when the flag is set.
inline void Finish_4a42c0(float* quaternion, long double sum, int negative) {
    const long double one = Global<float>(NFS_LOCATION_ADDRESS(kOne_4a42c0));
    if (sum > one) {
        const long double inverse = one / ::nfs::SquareRoot(sum);
        At<int>(quaternion, 0xc) = 0;
        quaternion[0] = static_cast<float>(inverse * Load_4a42c0(quaternion));
        quaternion[1] =
            static_cast<float>(inverse * Load_4a42c0(quaternion + 1));
        quaternion[2] =
            static_cast<float>(inverse * Load_4a42c0(quaternion + 2));
        return;
    }
    const long double scalar = ::nfs::SquareRoot(one - sum);
    quaternion[3] = static_cast<float>(scalar);
    if (negative != 0) {
        quaternion[3] = static_cast<float>(-scalar);
    }
}

inline long double Decoded_4a42c0(unsigned value, float scale,
                                  unsigned constant, float offset) {
    return static_cast<long double>(static_cast<int>(value)) * scale *
               Global<float>(constant) +
           offset;
}

inline long double Unpacked_4a42c0(unsigned value, unsigned constant) {
    return static_cast<long double>(static_cast<int>(value)) *
               Global<float>(constant) -
           Global<float>(NFS_LOCATION_ADDRESS(kOne_4a42c0));
}

}  // namespace

// 0x004A4250 -- thiscall, no stack words, bare `ret`: sets the object up.
using Prepare4a42c0Fn = void NFS_THISCALL(void* self);
// 0x00494820 -- thiscall, one stack word, `ret 0x4`: six floats (24 bytes)
// unpacked from the twelve-byte table entry in ecx.
using Unpack4a42c0Fn = void NFS_THISCALL(const void* entry, float* out);
// 0x00494930 -- thiscall, one stack word, `ret 0x4`: a six-byte record in
// ecx decoded into sixteen bytes.
using Prime4a42c0Fn = void NFS_THISCALL(const void* record, float* out);
// 0x004948C0 -- cdecl, two words, bare `ret`: the fourth component restored.
using Restore4a42c0Fn = void(int negative, float* quaternion);
// 0x00496C10 -- three pointers in eax, edx, ecx and the factor on the stack,
// bare `ret`: regparm(3), caller cleans up.
using Blend4a42c0Fn = void NFS_REGPARM3(void* from, void* to, void* slot,
                                        float at);
// Slot 0x4C of the object's table -- thiscall, three words.
// The time goes on as the raw word it arrived as, never through the FPU.
using Other4a42c0Fn = unsigned char NFS_THISCALL(void* self, unsigned time,
                                                 void* extra, void* output);

// 0x004A42C0, 2477 bytes. Samples the clip at `time` into `output` (+0x10,
// 0x30 bytes a channel id). A non-null third argument hands the whole call
// to slot 0x4C with the arguments reordered (time, extra, output) and
// returns its answer. Otherwise the answer is the `mov al,0x1` at
// 0x004A4C64. thiscall, three stack words, `ret 0xc`.
unsigned char NFS_THISCALL Sample_4a42c0(void* self, unsigned timeBits,
                                         void* output, void* extra) {
    auto* const obj = static_cast<::nfs::anim::Class_00895868*>(self);
    if (extra != nullptr) {
        return Slot<Other4a42c0Fn>(self, 0x4c)(self, timeBits, extra, output);
    }
    const float time = __builtin_bit_cast(float, timeBits);

    ::nfs::Named<Prepare4a42c0Fn>(&::nfs::audio::Open_4a4250)(self);

    void* const clip = obj->field_c;
    unsigned char* const slots = static_cast<unsigned char*>(output) + 0x10;

    if (At<unsigned char>(clip, 0x06) != 0) {
        // 0x004A42FF..0x004A4394: the key number and its position.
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

        // 0x004A4394..0x004A4474: frame, fraction, and where to start.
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
            // 0x004A4424..0x004A446E: every channel primed from its record.
            int taken = 0;
            if (At<unsigned char>(clip, 0x06) != 0) {
                unsigned offset = 0;
                unsigned char* record = base;
                do {
                    ::nfs::Named<Prime4a42c0Fn>(&::nfs::sweep39::UnpackPackedRotation_494930)(
                        record, reinterpret_cast<float*>(
                                    obj->field_24 + offset));
                    record += 6;
                    ++taken;
                    offset += 0x10;
                } while (taken <
                         static_cast<int>(At<unsigned char>(clip, 0x06)));
            }
            from = 0;
        }

        float quant[6];
        if (from < fraction) {
            // 0x004A447C..0x004A4574: deltas added, step by step forwards.
            const int count = At<unsigned char>(clip, 0x06);
            const int skip = (from + 2) * count;
            const unsigned char* delta = base + skip * 2 + skip;
            int steps = fraction - from;
            do {
                int taken = 0;
                if (static_cast<int>(At<unsigned char>(clip, 0x06)) > 0) {
                    unsigned offset = 0;
                    unsigned entry = 0;
                    do {
                        ::nfs::CodeAt<Unpack4a42c0Fn>(0x00494820u)(
                            obj->field_10 + entry, quant);
                        const unsigned b0 =
                            static_cast<unsigned char>(delta[0] >> 1);
                        const unsigned b1 = delta[1];
                        const unsigned b2 = delta[2];
                        delta += 3;
                        const long double x = Decoded_4a42c0(
                            b0, quant[3], NFS_LOCATION_ADDRESS(kHalfByte_4a42c0), quant[0]);
                        const long double y = Decoded_4a42c0(
                            b1, quant[4], NFS_LOCATION_ADDRESS(kByte_4a42c0), quant[1]);
                        volatile float z = static_cast<float>(Decoded_4a42c0(
                            b2, quant[5], NFS_LOCATION_ADDRESS(kByte_4a42c0), quant[2]));
                        ++taken;
                        float* cell = reinterpret_cast<float*>(
                            obj->field_24 + offset);
                        cell[0] = static_cast<float>(x + cell[0]);
                        cell = reinterpret_cast<float*>(
                            obj->field_24 + offset + 4);
                        cell[0] = static_cast<float>(y + cell[0]);
                        cell = reinterpret_cast<float*>(
                            obj->field_24 + offset + 8);
                        const long double zr = z;
                        offset += 0x10;
                        entry += 0xc;
                        cell[0] = static_cast<float>(zr + cell[0]);
                    } while (taken <
                             static_cast<int>(At<unsigned char>(clip, 0x06)));
                }
            } while (--steps != 0);

            // 0x004A457E..0x004A4632: the step landed on is renormalised,
            // the same arithmetic as 0x004948C0 written in place.
            const int landed = (fraction + 1) * At<unsigned char>(clip, 0x06);
            const unsigned char* flags = base + landed * 2 + landed;
            if (At<unsigned char>(clip, 0x06) != 0) {
                unsigned offset = 0;
                int taken = 0;
                do {
                    float* const cell = reinterpret_cast<float*>(
                        obj->field_24 + offset);
                    const long double z = Load_4a42c0(cell + 2);
                    const long double y = Load_4a42c0(cell + 1);
                    const long double x = Load_4a42c0(cell);
                    const int negative = flags[0] & 1;
                    Finish_4a42c0(cell, x * x + y * y + z * z, negative);
                    flags += 3;
                    ++taken;
                    offset += 0x10;
                } while (taken <
                         static_cast<int>(At<unsigned char>(clip, 0x06)));
            }
        } else if (from > fraction) {
            // 0x004A463D..0x004A4745: deltas taken away, backwards, the last
            // channel of each step first.
            const int count = At<unsigned char>(clip, 0x06);
            const int skip = (from + 2) * count;
            const unsigned char* delta = base + skip * 2 + skip - 3;
            const int first = from - 1;
            if (first >= fraction) {
                int steps = first - fraction + 1;
                do {
                    const int top = At<unsigned char>(clip, 0x06) - 1;
                    if (top >= 0) {
                        unsigned offset = static_cast<unsigned>(top) << 4;
                        unsigned entry = static_cast<unsigned>(top * 3) << 2;
                        int left = top + 1;
                        do {
                            ::nfs::CodeAt<Unpack4a42c0Fn>(0x00494820u)(
                                obj->field_10 + entry,
                                quant);
                            const unsigned b0 =
                                static_cast<unsigned char>(delta[0] >> 1);
                            const unsigned b1 = delta[1];
                            const unsigned b2 = delta[2];
                            delta -= 3;
                            entry -= 0xc;
                            const long double x = Decoded_4a42c0(
                                b0, quant[3], NFS_LOCATION_ADDRESS(kHalfByte_4a42c0), quant[0]);
                            const long double y = Decoded_4a42c0(
                                b1, quant[4], NFS_LOCATION_ADDRESS(kByte_4a42c0), quant[1]);
                            volatile float z =
                                static_cast<float>(Decoded_4a42c0(
                                    b2, quant[5], NFS_LOCATION_ADDRESS(kByte_4a42c0), quant[2]));
                            float* cell = reinterpret_cast<float*>(
                                obj->field_24 + offset);
                            cell[0] = static_cast<float>(cell[0] - x);
                            cell = reinterpret_cast<float*>(
                                obj->field_24 + offset + 4);
                            cell[0] = static_cast<float>(cell[0] - y);
                            cell = reinterpret_cast<float*>(
                                obj->field_24 + offset + 8);
                            offset -= 0x10;
                            const long double zr = z;
                            cell[0] = static_cast<float>(cell[0] - zr);
                        } while (--left != 0);
                    }
                } while (--steps != 0);
            }

            // 0x004A474F..0x004A479A: 0x004948C0 for every channel.
            const int landed = (fraction + 1) * At<unsigned char>(clip, 0x06);
            const unsigned char* flags = base + landed * 2 + landed;
            if (At<unsigned char>(clip, 0x06) != 0) {
                unsigned offset = 0;
                int taken = 0;
                do {
                    ::nfs::Named<Restore4a42c0Fn>(&::nfs::math::RestoreQuaternionScalar)(
                        flags[0] & 1,
                        reinterpret_cast<float*>(
                            obj->field_24 + offset));
                    offset += 0x10;
                    flags += 3;
                    ++taken;
                } while (taken <
                         static_cast<int>(At<unsigned char>(clip, 0x06)));
            }
        }

        // 0x004A479C..0x004A483A: the blend factor between the two keys.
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
                    static_cast<long double>(Global<float>(NFS_LOCATION_ADDRESS(kZero_4a42c0)));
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
            // 0x004A4B14..0x004A4B5B: the decode buffer copied out as is.
            if (At<unsigned char>(clip, 0x06) != 0) {
                unsigned offset = 0;
                int taken = 0;
                do {
                    unsigned char* const to = slots + ids[taken] * 0x30;
                    const unsigned char* const from16 =
                        obj->field_24 + offset;
                    At<int>(to, 0x0) = *reinterpret_cast<const int*>(from16);
                    At<int>(to, 0x4) =
                        *reinterpret_cast<const int*>(from16 + 0x4);
                    At<int>(to, 0x8) =
                        *reinterpret_cast<const int*>(from16 + 0x8);
                    At<int>(to, 0xc) =
                        *reinterpret_cast<const int*>(from16 + 0xc);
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
                // 0x004A4864..0x004A498C: the next key opens a new frame;
                // its six-byte record is the target.
                if (At<unsigned char>(clip, 0x06) != 0) {
                    const unsigned char* record = nextBase;
                    unsigned offset = 0;
                    int taken = 0;
                    do {
                        const unsigned short w0 =
                            *reinterpret_cast<const unsigned short*>(record);
                        const unsigned w1 =
                            *reinterpret_cast<const unsigned short*>(
                                record + 2);
                        const unsigned w2 =
                            *reinterpret_cast<const unsigned short*>(
                                record + 4);
                        target[0] = static_cast<float>(Unpacked_4a42c0(
                            static_cast<unsigned short>(w0 >> 1),
                            NFS_LOCATION_ADDRESS(kHalfWord_4a42c0)));
                        target[1] = static_cast<float>(
                            Unpacked_4a42c0(w1, NFS_LOCATION_ADDRESS(kWord_4a42c0)));
                        target[2] = static_cast<float>(
                            Unpacked_4a42c0(w2, NFS_LOCATION_ADDRESS(kWord_4a42c0)));
                        const long double x = Load_4a42c0(target);
                        const long double z = Load_4a42c0(target + 2);
                        const long double y = Load_4a42c0(target + 1);
                        Finish_4a42c0(target, x * x + z * z + y * y,
                                      w0 & 1);
                        ::nfs::CodeAt<Blend4a42c0Fn>(0x00496c10u)(
                            obj->field_24 + offset, target,
                            slots + ids[taken] * 0x30, blend);
                        record += 6;
                        ++taken;
                        offset += 0x10;
                    } while (taken <
                             static_cast<int>(At<unsigned char>(clip, 0x06)));
                }
            } else {
                // 0x004A4991..0x004A4B10: the next key is one more step of
                // the same frame; the target is the buffer plus its delta.
                const int skip = (fraction + 2) * At<unsigned char>(clip, 0x06);
                const unsigned char* delta = nextBase + skip * 2 + skip;
                if (At<unsigned char>(clip, 0x06) != 0) {
                    unsigned offset = 0;
                    unsigned entry = 0;
                    int taken = 0;
                    do {
                        ::nfs::CodeAt<Unpack4a42c0Fn>(0x00494820u)(
                            obj->field_10 + entry, quant);
                        const unsigned char head = delta[0];
                        const unsigned b0 =
                            static_cast<unsigned char>(head >> 1);
                        const unsigned b1 = delta[1];
                        const unsigned b2 = delta[2];
                        const long double x = Decoded_4a42c0(
                            b0, quant[3], NFS_LOCATION_ADDRESS(kHalfByte_4a42c0), quant[0]);
                        const long double y = Decoded_4a42c0(
                            b1, quant[4], NFS_LOCATION_ADDRESS(kByte_4a42c0), quant[1]);
                        volatile float z = static_cast<float>(Decoded_4a42c0(
                            b2, quant[5], NFS_LOCATION_ADDRESS(kByte_4a42c0), quant[2]));
                        float* const cell = reinterpret_cast<float*>(
                            obj->field_24 + offset);
                        target[0] = static_cast<float>(x + cell[0]);
                        target[1] = static_cast<float>(y + cell[1]);
                        const long double zr = z;
                        const long double wide = zr + cell[2];
                        target[2] = static_cast<float>(wide);
                        const long double sum =
                            wide * Load_4a42c0(target + 2) +
                            Load_4a42c0(target + 1) * Load_4a42c0(target + 1) +
                            Load_4a42c0(target) * Load_4a42c0(target);
                        Finish_4a42c0(target, sum, head & 1);
                        ::nfs::CodeAt<Blend4a42c0Fn>(0x00496c10u)(
                            cell, target, slots + ids[taken] * 0x30, blend);
                        entry += 0xc;
                        delta += 3;
                        ++taken;
                        offset += 0x10;
                    } while (taken <
                             static_cast<int>(At<unsigned char>(clip, 0x06)));
                }
            }
        }
    }

    // 0x004A4B5D..0x004A4C5F: the second kind, decoded straight into the
    // output. The third component stays wide on the stack for the sum.
    if (At<unsigned char>(clip, 0x07) != 0) {
        unsigned offset = 0;
        int taken = 0;
        do {
            const unsigned id = obj->field_28[taken];
            const unsigned char* const record =
                obj->field_2c + offset;
            float* const cell = reinterpret_cast<float*>(slots + id * 0x30);
            const unsigned short w0 =
                *reinterpret_cast<const unsigned short*>(record);
            cell[0] = static_cast<float>(Unpacked_4a42c0(
                static_cast<unsigned short>(w0 >> 1), NFS_LOCATION_ADDRESS(kHalfWord_4a42c0)));
            cell[1] = static_cast<float>(Unpacked_4a42c0(
                *reinterpret_cast<const unsigned short*>(record + 2),
                NFS_LOCATION_ADDRESS(kWord_4a42c0)));
            const long double z = Unpacked_4a42c0(
                *reinterpret_cast<const unsigned short*>(record + 4),
                NFS_LOCATION_ADDRESS(kWord_4a42c0));
            cell[2] = static_cast<float>(z);
            const long double y = Load_4a42c0(cell + 1);
            const long double x = Load_4a42c0(cell);
            Finish_4a42c0(cell, x * x + y * y + z * z, record[0] & 1);
            ++taken;
            offset += 6;
        } while (taken < static_cast<int>(At<unsigned char>(clip, 0x07)));
    }

    return 1;
}

}  // namespace nfs::anim

NFS_BIND_CODE(0x004a42c0, nfs::anim::Sample_4a42c0);
NFS_DIAGNOSTIC_CODE(0x004a42c0, nfs::anim::Sample_4a42c0);

#endif
