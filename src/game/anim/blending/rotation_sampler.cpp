#include "game/anim/blending/rotation_sampler.h"
#include "game/anim/blending/reverse_sample_policy.h"
#include "game/math/calculation.h"
#include "game/math/geometry/legacy_geometry.h"
#include "game/math/quaternions/quaternion_math.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/anim/skeleton/skeleton_pose.h"
#include <bit>
#include <cmath>
#include <cstring>
namespace nfs::anim {
#if defined(__x86_64__)
ReverseSamplePolicy reverseSamplePolicy{1u,{}};
#endif
namespace {
template<class T> T& At(void* base,unsigned offset){return *reinterpret_cast<T*>(static_cast<unsigned char*>(base)+offset);}
template<class T> const T& At(const void* base,unsigned offset){return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(base)+offset);}
template<class T> T ClipAt(const RotationClipView* clip,unsigned offset){
 if constexpr(std::is_pointer_v<T>){if(offset==8)return reinterpret_cast<T>(clip->times);return reinterpret_cast<T>(clip->channelIds);}
 else {T value;std::memcpy(&value,clip->header+offset,sizeof value);return value;}
}
template<class Real> struct Delta4a4c70;
template<class Real> struct Delta498420;
void UnpackNormalAndTangent(const void* source,float* output){math::UnpackNormalAndTangent(static_cast<const unsigned short*>(source),output);}
void BlendQuaternion(const void* first,const void* second,void* output,float factor){math::LerpFourAndNormalise(static_cast<const float*>(first),static_cast<const float*>(second),static_cast<float*>(output),factor);}
void UnpackPackedRotation(const void* source,float* output){
 math::WithPrecision([&]<class Real>(){output[0]=Real(At<unsigned short>(source,0)>>1)*(2.0f/32767.0f)-Real(1);output[1]=Real(At<unsigned short>(source,2))*(2.0f/65535.0f)-Real(1);output[2]=Real(At<unsigned short>(source,4))*(2.0f/65535.0f)-Real(1);});
 math::RestoreQuaternionScalar(At<unsigned char>(source,0)&1,output);
}
void UnpackSixteenBitFields(const void* source,void* output,float turn){
 math::WithPrecision([&]<class Real>(){
  At<float>(output,8)=Real(At<unsigned short>(source,4))*(2.0f/65535.0f)-Real(1);
  At<float>(output,12)=Real(At<unsigned short>(source,6))*(2.0f/65535.0f)-Real(1);
  At<float>(output,16)=Real(At<unsigned short>(source,8))*(2.0f/65535.0f);
  At<float>(output,20)=Real(At<unsigned short>(source,10))*(2.0f/65535.0f);
  At<unsigned char>(output,24)=At<unsigned char>(source,12);
  At<float>(output,0)=(Real(At<unsigned short>(source,0))*Real(turn))*(1.0f/65535.0f)-Real(0x1.921fb6p+1f);
  At<float>(output,4)=(Real(At<unsigned short>(source,2))*Real(turn))*(1.0f/65535.0f)-Real(0x1.921fb6p+1f);
 });
}
void UnpackAxisAndBlend(const void* source,const void* table,void* output){
 math::WithPrecision([&]<class Real>(){
  At<unsigned>(output,8)=0;At<unsigned>(output,4)=0;At<unsigned>(output,0)=0;
  const float leading=(Real(At<unsigned char>(source,0)>>4)*At<float>(table,16))*0x1.111112p-4f+At<float>(table,8);
  const unsigned axis=At<unsigned char>(table,24);At<float>(output,axis==0?0:axis==1?4:8)=leading;
  At<float>(output,12)=(Real(At<unsigned char>(source,0)&15)*At<float>(table,20))*0x1.111112p-4f+At<float>(table,12);
 });
}

template<class Real> struct Delta4a42c0 {
static constexpr float kOne_4a42c0=1.0f;
static constexpr float kZero_4a42c0=0.0f;
static constexpr float kHalfByte_4a42c0=1.0f/127.0f;
static constexpr float kByte_4a42c0=1.0f/255.0f;
static constexpr float kHalfWord_4a42c0=2.0f/32767.0f;
static constexpr float kWord_4a42c0=2.0f/65535.0f;
static Real Load_4a42c0(const float* cell) {
    return *static_cast<const volatile float*>(cell);
}


// The tail every decode ends in, the same as 0x004948C0 but with the sum
// computed by the caller: a vector longer than one is normalised and gets a
// fourth component of nought (an integer store), otherwise the fourth is the
// root of what is left, negated when the flag is set.
static void Finish_4a42c0(float* quaternion, Real sum, int negative) {
    const Real one = kOne_4a42c0;
    if (sum > one) {
        const Real inverse = one / std::sqrt(sum);
        At<int>(quaternion, 0xc) = 0;
        quaternion[0] = static_cast<float>(inverse * Load_4a42c0(quaternion));
        quaternion[1] =
            static_cast<float>(inverse * Load_4a42c0(quaternion + 1));
        quaternion[2] =
            static_cast<float>(inverse * Load_4a42c0(quaternion + 2));
        return;
    }
    const Real scalar = std::sqrt(one - sum);
    quaternion[3] = static_cast<float>(scalar);
    if (negative != 0) {
        quaternion[3] = static_cast<float>(-scalar);
    }
}

static Real Decoded_4a42c0(unsigned value, float scale,
                                  float constant, float offset) {
    return static_cast<Real>(static_cast<int>(value)) * scale *
               constant +
           offset;
}

static Real Unpacked_4a42c0(unsigned value, float constant) {
    return static_cast<Real>(static_cast<int>(value)) *
               constant -
           kOne_4a42c0;
}


static unsigned char Run(void* self, unsigned timeBits,
                                         void* output, void* extra) {
    auto* const obj = static_cast<DeltaQuaternionSampler*>(self);
    if (extra != nullptr) {
        return Delta4a4c70<Real>::Run(self,timeBits,static_cast<const unsigned*>(extra),output);
    }
    const float time = __builtin_bit_cast(float, timeBits);

    PrepareDeltaQuaternion(*obj);

    auto* const clip = obj->clip;
    unsigned char* const slots = static_cast<unsigned char*>(output) + 0x10;

    if (ClipAt<unsigned char>(clip, 0x06) != 0) {
        // 0x004A42FF..0x004A4394: the key number and its position.
        const int key = ::nfs::math::IntegerConversion::ToInt32FromFloatBits(timeBits);
        unsigned short* const times = ClipAt<unsigned short*>(clip, 0x08);

        int index;
        if (times == nullptr) {
            if (key < 0) {
                index = 0;
            } else {
                const int keys = ClipAt<unsigned short>(clip, 0x04);
                index = (key < keys) ? key : (keys - 1);
            }
        } else if (key < static_cast<int>(times[0])) {
            index = 0;
        } else {
            int cursor = obj->cachedKey;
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
                    static_cast<int>(ClipAt<unsigned short>(clip, 0x04)) - 2;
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
        const unsigned char* const ids = ClipAt<unsigned char*>(clip, 0x0c);
        const int shift = ClipAt<unsigned char>(clip, 0x10);
        const int fieldMask = static_cast<int>(0x7fffffffu >> (31 - shift));
        const int frame = index >> shift;
        const int fraction = fieldMask & index;
        const int cached = obj->cachedKey;
        const int cachedFrame = cached >> shift;
        unsigned char* const base =
            obj->frames + obj->frameStride * frame;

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
            if (ClipAt<unsigned char>(clip, 0x06) != 0) {
                unsigned offset = 0;
                unsigned char* record = base;
                do {
                    UnpackPackedRotation(
                        record, reinterpret_cast<float*>(
                                    obj->decoded + offset));
                    record += 6;
                    ++taken;
                    offset += 0x10;
                } while (taken <
                         static_cast<int>(ClipAt<unsigned char>(clip, 0x06)));
            }
            from = 0;
        }

        float quant[6];
        if (from < fraction) {
            // 0x004A447C..0x004A4574: deltas added, step by step forwards.
            const int count = ClipAt<unsigned char>(clip, 0x06);
            const int skip = (from + 2) * count;
            const unsigned char* delta = base + skip * 2 + skip;
            int steps = fraction - from;
            do {
                int taken = 0;
                if (static_cast<int>(ClipAt<unsigned char>(clip, 0x06)) > 0) {
                    unsigned offset = 0;
                    unsigned entry = 0;
                    do {
                        UnpackNormalAndTangent(
                            obj->quantization + entry, quant);
                        const unsigned b0 =
                            static_cast<unsigned char>(delta[0] >> 1);
                        const unsigned b1 = delta[1];
                        const unsigned b2 = delta[2];
                        delta += 3;
                        const Real x = Decoded_4a42c0(
                            b0, quant[3], kHalfByte_4a42c0, quant[0]);
                        const Real y = Decoded_4a42c0(
                            b1, quant[4], kByte_4a42c0, quant[1]);
                        volatile float z = static_cast<float>(Decoded_4a42c0(
                            b2, quant[5], kByte_4a42c0, quant[2]));
                        ++taken;
                        float* cell = reinterpret_cast<float*>(
                            obj->decoded + offset);
                        cell[0] = static_cast<float>(x + cell[0]);
                        cell = reinterpret_cast<float*>(
                            obj->decoded + offset + 4);
                        cell[0] = static_cast<float>(y + cell[0]);
                        cell = reinterpret_cast<float*>(
                            obj->decoded + offset + 8);
                        const Real zr = z;
                        offset += 0x10;
                        entry += 0xc;
                        cell[0] = static_cast<float>(zr + cell[0]);
                    } while (taken <
                             static_cast<int>(ClipAt<unsigned char>(clip, 0x06)));
                }
            } while (--steps != 0);

            // 0x004A457E..0x004A4632: the step landed on is renormalised,
            // the same arithmetic as 0x004948C0 written in place.
            const int landed = (fraction + 1) * ClipAt<unsigned char>(clip, 0x06);
            const unsigned char* flags = base + landed * 2 + landed;
            if (ClipAt<unsigned char>(clip, 0x06) != 0) {
                unsigned offset = 0;
                int taken = 0;
                do {
                    float* const cell = reinterpret_cast<float*>(
                        obj->decoded + offset);
                    const Real z = Load_4a42c0(cell + 2);
                    const Real y = Load_4a42c0(cell + 1);
                    const Real x = Load_4a42c0(cell);
                    const int negative = flags[0] & 1;
                    Finish_4a42c0(cell, x * x + y * y + z * z, negative);
                    flags += 3;
                    ++taken;
                    offset += 0x10;
                } while (taken <
                         static_cast<int>(ClipAt<unsigned char>(clip, 0x06)));
            }
        } else if (from > fraction) {
            // 0x004A463D..0x004A4745: deltas taken away, backwards, the last
            // channel of each step first.
            const int count = ClipAt<unsigned char>(clip, 0x06);
            const int skip = (from + 2) * count;
            const unsigned char* delta = base + skip * 2 + skip - 3;
            const int first = from - 1;
            if (first >= fraction) {
                int steps = first - fraction + 1;
                do {
                    const int top = ClipAt<unsigned char>(clip, 0x06) - 1;
                    if (top >= 0) {
                        unsigned offset = static_cast<unsigned>(top) << 4;
                        unsigned entry = static_cast<unsigned>(top * 3) << 2;
                        int left = top + 1;
                        do {
                            UnpackNormalAndTangent(
                                obj->quantization + entry,
                                quant);
                            const unsigned b0 =
                                static_cast<unsigned char>(delta[0] >> 1);
                            const unsigned b1 = delta[1];
                            const unsigned b2 = delta[2];
                            delta -= 3;
                            entry -= 0xc;
                            const Real x = Decoded_4a42c0(
                                b0, quant[3], kHalfByte_4a42c0, quant[0]);
                            const Real y = Decoded_4a42c0(
                                b1, quant[4], kByte_4a42c0, quant[1]);
                            volatile float z =
                                static_cast<float>(Decoded_4a42c0(
                                    b2, quant[5], kByte_4a42c0, quant[2]));
                            float* cell = reinterpret_cast<float*>(
                                obj->decoded + offset);
                            cell[0] = static_cast<float>(cell[0] - x);
                            cell = reinterpret_cast<float*>(
                                obj->decoded + offset + 4);
                            cell[0] = static_cast<float>(cell[0] - y);
                            cell = reinterpret_cast<float*>(
                                obj->decoded + offset + 8);
                            offset -= 0x10;
                            const Real zr = z;
                            cell[0] = static_cast<float>(cell[0] - zr);
                        } while (--left != 0);
                    }
                } while (--steps != 0);
            }

            // 0x004A474F..0x004A479A: 0x004948C0 for every channel.
            const int landed = (fraction + 1) * ClipAt<unsigned char>(clip, 0x06);
            const unsigned char* flags = base + landed * 2 + landed;
            if (ClipAt<unsigned char>(clip, 0x06) != 0) {
                unsigned offset = 0;
                int taken = 0;
                do {
                    math::RestoreQuaternionScalar(
                        flags[0] & 1,
                        reinterpret_cast<float*>(
                            obj->decoded + offset));
                    offset += 0x10;
                    flags += 3;
                    ++taken;
                } while (taken <
                         static_cast<int>(ClipAt<unsigned char>(clip, 0x06)));
            }
        }

        // 0x004A479C..0x004A483A: the blend factor between the two keys.
        obj->cachedKey = index;
        const int next = index + 1;

        bool exact;
        volatile float blend = 0.0f;
        if (times == nullptr) {
            exact = static_cast<Real>(time) ==
                    static_cast<Real>(key);
            if (!exact) {
                blend = static_cast<float>(static_cast<Real>(time) -
                                           static_cast<Real>(key));
            }
        } else if (index == 0) {
            exact = static_cast<Real>(time) ==
                    static_cast<Real>(kZero_4a42c0);
            if (!exact) {
                const int first = times[0];
                blend = static_cast<float>(static_cast<Real>(time) /
                                           static_cast<Real>(first));
            }
        } else {
            const int low = times[index - 1];
            exact = static_cast<Real>(time) ==
                    static_cast<Real>(low);
            if (!exact) {
                const int high = times[index];
                blend = static_cast<float>(
                    (static_cast<Real>(time) -
                     static_cast<Real>(low)) /
                    (static_cast<Real>(high) -
                     static_cast<Real>(low)));
            }
        }

        const bool interpolate =
            !exact &&
            index < static_cast<int>(ClipAt<unsigned short>(clip, 0x04)) - 1;

        if (!interpolate) {
            // 0x004A4B14..0x004A4B5B: the decode buffer copied out as is.
            if (ClipAt<unsigned char>(clip, 0x06) != 0) {
                unsigned offset = 0;
                int taken = 0;
                do {
                    unsigned char* const to = slots + ids[taken] * 0x30;
                    const unsigned char* const from16 =
                        obj->decoded + offset;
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
                         static_cast<int>(ClipAt<unsigned char>(clip, 0x06)));
            }
        } else {
            const int nextFrame = next >> shift;
            unsigned char* const nextBase =
                obj->frames +
                obj->frameStride * nextFrame;
            float target[4];
            if (nextFrame != frame) {
                // 0x004A4864..0x004A498C: the next key opens a new frame;
                // its six-byte record is the target.
                if (ClipAt<unsigned char>(clip, 0x06) != 0) {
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
                            kHalfWord_4a42c0));
                        target[1] = static_cast<float>(
                            Unpacked_4a42c0(w1, kWord_4a42c0));
                        target[2] = static_cast<float>(
                            Unpacked_4a42c0(w2, kWord_4a42c0));
                        const Real x = Load_4a42c0(target);
                        const Real z = Load_4a42c0(target + 2);
                        const Real y = Load_4a42c0(target + 1);
                        Finish_4a42c0(target, x * x + z * z + y * y,
                                      w0 & 1);
                        BlendQuaternion(
                            obj->decoded + offset, target,
                            slots + ids[taken] * 0x30, blend);
                        record += 6;
                        ++taken;
                        offset += 0x10;
                    } while (taken <
                             static_cast<int>(ClipAt<unsigned char>(clip, 0x06)));
                }
            } else {
                // 0x004A4991..0x004A4B10: the next key is one more step of
                // the same frame; the target is the buffer plus its delta.
                const int skip = (fraction + 2) * ClipAt<unsigned char>(clip, 0x06);
                const unsigned char* delta = nextBase + skip * 2 + skip;
                if (ClipAt<unsigned char>(clip, 0x06) != 0) {
                    unsigned offset = 0;
                    unsigned entry = 0;
                    int taken = 0;
                    do {
                        UnpackNormalAndTangent(
                            obj->quantization + entry, quant);
                        const unsigned char head = delta[0];
                        const unsigned b0 =
                            static_cast<unsigned char>(head >> 1);
                        const unsigned b1 = delta[1];
                        const unsigned b2 = delta[2];
                        const Real x = Decoded_4a42c0(
                            b0, quant[3], kHalfByte_4a42c0, quant[0]);
                        const Real y = Decoded_4a42c0(
                            b1, quant[4], kByte_4a42c0, quant[1]);
                        volatile float z = static_cast<float>(Decoded_4a42c0(
                            b2, quant[5], kByte_4a42c0, quant[2]));
                        float* const cell = reinterpret_cast<float*>(
                            obj->decoded + offset);
                        target[0] = static_cast<float>(x + cell[0]);
                        target[1] = static_cast<float>(y + cell[1]);
                        const Real zr = z;
                        const Real wide = zr + cell[2];
                        target[2] = static_cast<float>(wide);
                        const Real sum =
                            wide * Load_4a42c0(target + 2) +
                            Load_4a42c0(target + 1) * Load_4a42c0(target + 1) +
                            Load_4a42c0(target) * Load_4a42c0(target);
                        Finish_4a42c0(target, sum, head & 1);
                        BlendQuaternion(
                            cell, target, slots + ids[taken] * 0x30, blend);
                        entry += 0xc;
                        delta += 3;
                        ++taken;
                        offset += 0x10;
                    } while (taken <
                             static_cast<int>(ClipAt<unsigned char>(clip, 0x06)));
                }
            }
        }
    }

    // 0x004A4B5D..0x004A4C5F: the second kind, decoded straight into the
    // output. The third component stays wide on the stack for the sum.
    if (ClipAt<unsigned char>(clip, 0x07) != 0) {
        unsigned offset = 0;
        int taken = 0;
        do {
            const unsigned id = obj->secondaryIds[taken];
            const unsigned char* const record =
                obj->secondaryRecords + offset;
            float* const cell = reinterpret_cast<float*>(slots + id * 0x30);
            const unsigned short w0 =
                *reinterpret_cast<const unsigned short*>(record);
            cell[0] = static_cast<float>(Unpacked_4a42c0(
                static_cast<unsigned short>(w0 >> 1), kHalfWord_4a42c0));
            cell[1] = static_cast<float>(Unpacked_4a42c0(
                *reinterpret_cast<const unsigned short*>(record + 2),
                kWord_4a42c0));
            const Real z = Unpacked_4a42c0(
                *reinterpret_cast<const unsigned short*>(record + 4),
                kWord_4a42c0);
            cell[2] = static_cast<float>(z);
            const Real y = Load_4a42c0(cell + 1);
            const Real x = Load_4a42c0(cell);
            Finish_4a42c0(cell, x * x + y * y + z * z, record[0] & 1);
            ++taken;
            offset += 6;
        } while (taken < static_cast<int>(ClipAt<unsigned char>(clip, 0x07)));
    }

    return 1;
}
};
template<class Real> struct Delta4a4c70 {
static Real Load_4a4c70(const float* cell){return *static_cast<const volatile float*>(cell);}

static constexpr float kOne_4a4c70=1.0f;
static constexpr float kZero_4a4c70=0.0f;
static constexpr float kHalfByte_4a4c70=1.0f/127.0f;
static constexpr float kByte_4a4c70=1.0f/255.0f;
static constexpr float kHalfWord_4a4c70=2.0f/32767.0f;
static constexpr float kWord_4a4c70=2.0f/65535.0f;
static bool Wanted_4a4c70(const unsigned* mask, unsigned id) {
    return (mask[id >> 5] & (1u << (id & 0x1f))) != 0;
}

// The tail every decode ends in (0x004948C0 with the sum computed by the
// caller): `fcom 1.0; test ah,0x41; jne` -- a sum above one, ordered, is
// normalised and gets a fourth component of nought (an integer store);
// otherwise, unordered included, the fourth is the root of what is left,
// negated when the flag is set.
static void Finish_4a4c70(float* quaternion, Real sum, int negative) {
    const Real one = kOne_4a4c70;
    if (sum > one) {
        const Real inverse = one / std::sqrt(sum);
        At<int>(quaternion, 0xc) = 0;
        quaternion[0] = static_cast<float>(inverse * Load_4a4c70(quaternion));
        quaternion[1] =
            static_cast<float>(inverse * Load_4a4c70(quaternion + 1));
        quaternion[2] =
            static_cast<float>(inverse * Load_4a4c70(quaternion + 2));
        return;
    }
    const Real scalar = std::sqrt(one - sum);
    quaternion[3] = static_cast<float>(scalar);
    if (negative != 0) {
        quaternion[3] = static_cast<float>(-scalar);
    }
}

static Real Decoded_4a4c70(unsigned value, float scale,
                                  float constant, float offset) {
    return static_cast<Real>(static_cast<int>(value)) * scale *
               constant +
           offset;
}

static Real Unpacked_4a4c70(unsigned value, float constant) {
    return static_cast<Real>(static_cast<int>(value)) *
               constant -
           kOne_4a4c70;
}


static unsigned char Run(void* self, unsigned timeBits,
                                               const unsigned* mask,
                                               void* output) {
    auto* const obj = static_cast<DeltaQuaternionSampler*>(self);
    const float time = __builtin_bit_cast(float, timeBits);

    PrepareDeltaQuaternion(*obj);

    auto* const clip = obj->clip;
    unsigned char* const slots = static_cast<unsigned char*>(output) + 0x10;

    if (ClipAt<unsigned char>(clip, 0x06) != 0) {
        // 0x004A4C94..0x004A4D1F: the key number and its position.
        const int key = ::nfs::math::IntegerConversion::ToInt32FromFloatBits(timeBits);
        unsigned short* const times = ClipAt<unsigned short*>(clip, 0x08);

        int index;
        if (times == nullptr) {
            if (key < 0) {
                index = 0;
            } else {
                const int keys = ClipAt<unsigned short>(clip, 0x04);
                index = (key < keys) ? key : (keys - 1);
            }
        } else if (key < static_cast<int>(times[0])) {
            index = 0;
        } else {
            int cursor = obj->cachedKey;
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
                    static_cast<int>(ClipAt<unsigned short>(clip, 0x04)) - 2;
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
        const unsigned char* const ids = ClipAt<unsigned char*>(clip, 0x0c);
        const int shift = ClipAt<unsigned char>(clip, 0x10);
        const int fieldMask = static_cast<int>(0x7fffffffu >> (31 - shift));
        const int frame = index >> shift;
        const int fraction = fieldMask & index;
        const int cached = obj->cachedKey;
        const int cachedFrame = cached >> shift;
        unsigned char* const base =
            obj->frames + obj->frameStride * frame;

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
            if (ClipAt<unsigned char>(clip, 0x06) != 0) {
                unsigned offset = 0;
                unsigned char* record = base;
                do {
                    if (Wanted_4a4c70(mask, ids[taken])) {
                        UnpackPackedRotation(
                            record,
                            reinterpret_cast<float*>(
                                obj->decoded + offset));
                    }
                    ++taken;
                    offset += 0x10;
                    record += 6;
                } while (taken <
                         static_cast<int>(ClipAt<unsigned char>(clip, 0x06)));
            }
            from = 0;
        }

        float quant[6];
        if (from < fraction) {
            // 0x004A4E0E..0x004A4F26: deltas added, step by step forwards.
            const int count = ClipAt<unsigned char>(clip, 0x06);
            const int skip = (from + 2) * count;
            const unsigned char* delta = base + skip * 2 + skip;
            int steps = fraction - from;
            do {
                int taken = 0;
                if (ClipAt<unsigned char>(clip, 0x06) != 0) {
                    unsigned offset = 0;
                    unsigned entry = 0;
                    do {
                        if (Wanted_4a4c70(mask, ids[taken])) {
                            UnpackNormalAndTangent(
                                obj->quantization + entry,
                                quant);
                            const unsigned b0 =
                                static_cast<unsigned char>(delta[0] >> 1);
                            const unsigned b1 = delta[1];
                            const unsigned b2 = delta[2];
                            const Real x = Decoded_4a4c70(
                                b0, quant[3], kHalfByte_4a4c70, quant[0]);
                            const Real y = Decoded_4a4c70(
                                b1, quant[4], kByte_4a4c70, quant[1]);
                            volatile float z =
                                static_cast<float>(Decoded_4a4c70(
                                    b2, quant[5], kByte_4a4c70, quant[2]));
                            float* cell = reinterpret_cast<float*>(
                                obj->decoded + offset);
                            cell[0] = static_cast<float>(x + cell[0]);
                            cell = reinterpret_cast<float*>(
                                obj->decoded + offset + 4);
                            cell[0] = static_cast<float>(y + cell[0]);
                            cell = reinterpret_cast<float*>(
                                obj->decoded + offset + 8);
                            const Real zr = z;
                            cell[0] = static_cast<float>(zr + cell[0]);
                        }
                        entry += 0xc;
                        delta += 3;
                        ++taken;
                        offset += 0x10;
                    } while (taken <
                             static_cast<int>(ClipAt<unsigned char>(clip, 0x06)));
                }
            } while (--steps != 0);

            // 0x004A4F2C..0x004A5000: the step landed on is renormalised,
            // the arithmetic of 0x004948C0 written in place.
            const int landed = (fraction + 1) * ClipAt<unsigned char>(clip, 0x06);
            const unsigned char* flags = base + landed * 2 + landed;
            if (ClipAt<unsigned char>(clip, 0x06) != 0) {
                unsigned offset = 0;
                int taken = 0;
                do {
                    if (Wanted_4a4c70(mask, ids[taken])) {
                        float* const cell = reinterpret_cast<float*>(
                            obj->decoded + offset);
                        const Real z = Load_4a4c70(cell + 2);
                        const Real y = Load_4a4c70(cell + 1);
                        const Real x = Load_4a4c70(cell);
                        const int negative = flags[0] & 1;
                        Finish_4a4c70(cell, x * x + y * y + z * z, negative);
                    }
                    flags += 3;
                    ++taken;
                    offset += 0x10;
                } while (taken <
                         static_cast<int>(ClipAt<unsigned char>(clip, 0x06)));
            }
        } else if (from > fraction) {
            // 0x004A500B..0x004A513A: deltas taken away, backwards, the last
            // channel of each step first.
            const int count = ClipAt<unsigned char>(clip, 0x06);
            const int skip = (from + 2) * count;
            const unsigned char* delta = base + skip * 2 + skip - 3;
            const int first = from - 1;
            if (first >= fraction) {
                int steps = first - fraction + 1;
                do {
                    int channel = ClipAt<unsigned char>(clip, 0x06) - 1;
                    if (channel >= 0) {
                        unsigned offset = static_cast<unsigned>(channel) << 4;
                        unsigned entry = static_cast<unsigned>(channel * 3)
                                         << 2;
                        do {
                            if (Wanted_4a4c70(mask, ids[channel])) {
                                UnpackNormalAndTangent(
                                    obj->quantization + entry,
                                    quant);
                                const unsigned b0 =
                                    static_cast<unsigned char>(delta[0] >> 1);
                                const unsigned b1 = delta[1];
                                const unsigned b2 = delta[2];
                                const Real x = Decoded_4a4c70(
                                    b0, quant[3], kHalfByte_4a4c70, quant[0]);
                                const Real y = Decoded_4a4c70(
                                    b1, quant[4], kByte_4a4c70, quant[1]);
                                volatile float z =
                                    static_cast<float>(Decoded_4a4c70(
                                        b2, quant[5], kByte_4a4c70,
                                        quant[2]));
                                float* cell = reinterpret_cast<float*>(
                                    obj->decoded + offset);
                                cell[0] = static_cast<float>(cell[0] - x);
                                cell = reinterpret_cast<float*>(
                                    obj->decoded + offset +
                                    4);
                                cell[0] = static_cast<float>(cell[0] - y);
                                cell = reinterpret_cast<float*>(
                                    obj->decoded + offset +
                                    8);
                                const Real zr = z;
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
            const int landed = (fraction + 1) * ClipAt<unsigned char>(clip, 0x06);
            const unsigned char* flags = base + landed * 2 + landed;
            if (ClipAt<unsigned char>(clip, 0x06) != 0) {
                unsigned offset = 0;
                int taken = 0;
                do {
                    if (Wanted_4a4c70(mask, ids[taken])) {
                        math::RestoreQuaternionScalar(
                            flags[0] & 1,
                            reinterpret_cast<float*>(
                                obj->decoded + offset));
                    }
                    offset += 0x10;
                    flags += 3;
                    ++taken;
                } while (taken <
                         static_cast<int>(ClipAt<unsigned char>(clip, 0x06)));
            }
        }

        // 0x004A51B1..0x004A525A: the blend factor between the two keys.
        // The original stores it over its own time argument; `test ah,0x44;
        // jnp` takes only the ordered "equal" to the copy below.
        obj->cachedKey = index;
        const int next = index + 1;

        bool exact;
        volatile float blend = 0.0f;
        if (times == nullptr) {
            exact = static_cast<Real>(time) ==
                    static_cast<Real>(key);
            if (!exact) {
                blend = static_cast<float>(static_cast<Real>(time) -
                                           static_cast<Real>(key));
            }
        } else if (index == 0) {
            exact = static_cast<Real>(time) ==
                    static_cast<Real>(kZero_4a4c70);
            if (!exact) {
                const int first = times[0];
                blend = static_cast<float>(static_cast<Real>(time) /
                                           static_cast<Real>(first));
            }
        } else {
            const int low = times[index - 1];
            exact = static_cast<Real>(time) ==
                    static_cast<Real>(low);
            if (!exact) {
                const int high = times[index];
                blend = static_cast<float>(
                    (static_cast<Real>(time) -
                     static_cast<Real>(low)) /
                    (static_cast<Real>(high) -
                     static_cast<Real>(low)));
            }
        }

        const bool interpolate =
            !exact &&
            index < static_cast<int>(ClipAt<unsigned short>(clip, 0x04)) - 1;

        if (!interpolate) {
            // 0x004A557E..0x004A55EB: the decode buffer copied out as is.
            if (ClipAt<unsigned char>(clip, 0x06) != 0) {
                unsigned offset = 0;
                int taken = 0;
                do {
                    const unsigned id = ids[taken];
                    if (Wanted_4a4c70(mask, id)) {
                        unsigned char* const to = slots + id * 0x30;
                        const unsigned char* const from16 =
                            obj->decoded + offset;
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
                         static_cast<int>(ClipAt<unsigned char>(clip, 0x06)));
            }
        } else {
            const int nextFrame = next >> shift;
            unsigned char* const nextBase =
                obj->frames +
                obj->frameStride * nextFrame;
            float target[4];
            if (nextFrame != frame) {
                // 0x004A527F..0x004A53CD: the next key opens a new frame;
                // its six-byte record is the target.
                if (ClipAt<unsigned char>(clip, 0x06) != 0) {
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
                                kHalfWord_4a4c70));
                            target[1] = static_cast<float>(
                                Unpacked_4a4c70(w1, kWord_4a4c70));
                            target[2] = static_cast<float>(
                                Unpacked_4a4c70(w2, kWord_4a4c70));
                            const Real x = Load_4a4c70(target);
                            const Real z = Load_4a4c70(target + 2);
                            const Real y = Load_4a4c70(target + 1);
                            Finish_4a4c70(target, x * x + z * z + y * y,
                                          w0 & 1);
                            BlendQuaternion(
                                obj->decoded + offset,
                                target, slots + id * 0x30, blend);
                        }
                        ++taken;
                        record += 6;
                        offset += 0x10;
                    } while (taken <
                             static_cast<int>(ClipAt<unsigned char>(clip, 0x06)));
                }
            } else {
                // 0x004A53D8..0x004A5574: the next key is one more step of
                // the same frame; the target is the buffer plus its delta.
                const int skip = (fraction + 2) * ClipAt<unsigned char>(clip, 0x06);
                const unsigned char* delta = nextBase + skip * 2 + skip;
                if (ClipAt<unsigned char>(clip, 0x06) != 0) {
                    unsigned offset = 0;
                    unsigned entry = 0;
                    int taken = 0;
                    do {
                        const unsigned id = ids[taken];
                        if (Wanted_4a4c70(mask, id)) {
                            UnpackNormalAndTangent(
                                obj->quantization + entry,
                                quant);
                            const unsigned char head = delta[0];
                            const unsigned b0 =
                                static_cast<unsigned char>(head >> 1);
                            const unsigned b1 = delta[1];
                            const unsigned b2 = delta[2];
                            const Real x = Decoded_4a4c70(
                                b0, quant[3], kHalfByte_4a4c70, quant[0]);
                            const Real y = Decoded_4a4c70(
                                b1, quant[4], kByte_4a4c70, quant[1]);
                            volatile float z =
                                static_cast<float>(Decoded_4a4c70(
                                    b2, quant[5], kByte_4a4c70, quant[2]));
                            float* const cell = reinterpret_cast<float*>(
                                obj->decoded + offset);
                            target[0] = static_cast<float>(x + cell[0]);
                            target[1] = static_cast<float>(y + cell[1]);
                            const Real zr = z;
                            const Real wide = zr + cell[2];
                            target[2] = static_cast<float>(wide);
                            const Real sum =
                                wide * Load_4a4c70(target + 2) +
                                Load_4a4c70(target + 1) *
                                    Load_4a4c70(target + 1) +
                                Load_4a4c70(target) * Load_4a4c70(target);
                            Finish_4a4c70(target, sum, head & 1);
                            BlendQuaternion(
                                cell, target, slots + id * 0x30, blend);
                        }
                        offset += 0x10;
                        delta += 3;
                        ++taken;
                        entry += 0xc;
                    } while (taken <
                             static_cast<int>(ClipAt<unsigned char>(clip, 0x06)));
                }
            }
        }
    }

    // 0x004A55ED..0x004A571E: the second kind, decoded straight into the
    // output. The mask is asked with the FIRST kind's id of the same number
    // (the clip's ids at +0x0C), the slot is chosen by +0x28 -- as the
    // original does. The third component stays wide on the stack for the
    // sum.
    if (ClipAt<unsigned char>(clip, 0x07) != 0) {
        const unsigned char* const ids = ClipAt<unsigned char*>(clip, 0x0c);
        unsigned offset = 0;
        int taken = 0;
        do {
            if (Wanted_4a4c70(mask, ids[taken])) {
                const unsigned id = obj->secondaryIds[taken];
                const unsigned char* const record =
                    obj->secondaryRecords + offset;
                float* const cell =
                    reinterpret_cast<float*>(slots + id * 0x30);
                const unsigned short w0 =
                    *reinterpret_cast<const unsigned short*>(record);
                cell[0] = static_cast<float>(Unpacked_4a4c70(
                    static_cast<unsigned short>(w0 >> 1), kHalfWord_4a4c70));
                cell[1] = static_cast<float>(Unpacked_4a4c70(
                    *reinterpret_cast<const unsigned short*>(record + 2),
                    kWord_4a4c70));
                const Real z = Unpacked_4a4c70(
                    *reinterpret_cast<const unsigned short*>(record + 4),
                    kWord_4a4c70);
                cell[2] = static_cast<float>(z);
                const Real y = Load_4a4c70(cell + 1);
                const Real x = Load_4a4c70(cell);
                Finish_4a4c70(cell, x * x + y * y + z * z, record[0] & 1);
            }
            ++taken;
            offset += 6;
        } while (taken < static_cast<int>(ClipAt<unsigned char>(clip, 0x07)));
    }

    // 0x004A5725: the cached key is dropped whichever way the call went.
    obj->cachedKey = -1;
    return 1;
}
};
template<class Real> struct Delta497b90 {
static constexpr float kOne_497b90=1.0f;
static constexpr float kZero_497b90=0.0f;
static constexpr float kHalfByte_497b90=1.0f/127.0f;
static constexpr float kByte_497b90=1.0f/255.0f;
static constexpr float kHalfWord_497b90=2.0f/32767.0f;
static constexpr float kWord_497b90=2.0f/65535.0f;
static Real Product_497b90(float a, float b) {
    return static_cast<Real>(a) * b;
}

// Kind 2 and above: the sample q composed with the channel's rotation at
// +0x28 (0x00497F60..0x00497FBB, 0x004982B9..0x00498307).
static void ComposeRight_497b90(float* out, const float* q, const float* r) {
    out[0] = static_cast<float>(Product_497b90(q[3], r[0]) -
                                Product_497b90(q[2], r[1]));
    out[1] = static_cast<float>(Product_497b90(q[2], r[0]) +
                                Product_497b90(q[3], r[1]));
    out[2] = static_cast<float>(Product_497b90(q[2], r[3]) +
                                Product_497b90(q[3], r[2]));
    out[3] = static_cast<float>(Product_497b90(q[3], r[3]) -
                                Product_497b90(q[2], r[2]));
}

// Kind 0: the sample q composed with the channel's rotation at +0x2C
// (0x00497FEA..0x0049804A, 0x00498388..0x004983DA).
static void ComposeLeft_497b90(float* out, const float* q, const float* s) {
    out[0] = static_cast<float>(Product_497b90(q[3], s[0]) +
                                Product_497b90(q[0], s[3]));
    out[1] = static_cast<float>(Product_497b90(q[0], s[2]) +
                                Product_497b90(q[3], s[1]));
    out[2] = static_cast<float>(Product_497b90(q[3], s[2]) -
                                Product_497b90(q[0], s[1]));
    out[3] = static_cast<float>(Product_497b90(q[3], s[3]) -
                                Product_497b90(q[0], s[0]));
}

// Kind 1 with no blend: 0x00497A90 written in place (0x0049830C..0x00498383).
// The first two products stay wide on the register stack, the other two go
// through float cells.
static void ComposeBoth_497b90(float* out, const float* q, const float* r,
                               const float* s) {
    const Real a = Product_497b90(q[3], r[0]);
    const Real b = Product_497b90(r[3], q[1]);
    volatile float c = static_cast<float>(-Product_497b90(q[1], r[0]));
    volatile float d = static_cast<float>(Product_497b90(r[3], q[3]));
    out[0] = static_cast<float>(a * s[3] - b * s[2]);
    out[1] = static_cast<float>(b * s[3] + a * s[2]);
    const Real cd = d;
    const Real cc = c;
    out[2] = static_cast<float>(cd * s[2] + cc * s[3]);
    out[3] = static_cast<float>(cd * s[3] - cc * s[2]);
}


static unsigned char Run(void* self, unsigned timeBits,
                                         void* output, void* extra) {
    auto* const obj = static_cast<DeltaRotationSampler*>(self);
    if (extra != nullptr) {
        return Delta498420<Real>::Run(self,std::bit_cast<float>(timeBits),static_cast<const unsigned*>(extra),output);
    }
    const float time = __builtin_bit_cast(float, timeBits);

    // 0x00497BB7..0x00497C64: the key number and its position.
    PrepareDeltaRotation(*obj);
    const int frameKey = ::nfs::math::IntegerConversion::ToInt32FromFloatBits(timeBits);
    auto* const clip = obj->clip;
    unsigned short* const times = ClipAt<unsigned short*>(clip, 0x08);

    int index;
    if (times == nullptr) {
        if (frameKey < 0) {
            index = 0;
        } else {
            const int keys = ClipAt<unsigned short>(clip, 0x04);
            index = (frameKey < keys) ? frameKey : (keys - 1);
        }
    } else if (frameKey < static_cast<int>(times[0])) {
        index = 0;
    } else {
        int cursor = obj->cachedKey;
        cursor = (cursor < 1) ? 0 : (cursor - 1);
        unsigned short* walk = times + cursor;
        if (static_cast<int>(*walk) > frameKey) {
            while (cursor > 0) {
                if (static_cast<int>(*walk) <= frameKey) {
                    break;
                }
                --cursor;
                --walk;
            }
        } else {
            const int last =
                static_cast<int>(ClipAt<unsigned short>(clip, 0x04)) - 2;
            if (cursor < last) {
                ++walk;
                for (;;) {
                    if (static_cast<int>(*walk) > frameKey) {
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

    // 0x00497C68..0x00497D31: frame, fraction, and where to start.
    const unsigned char* const ids = ClipAt<unsigned char*>(clip, 0x0c);
    const int shift = ClipAt<unsigned char>(clip, 0x07);
    const int fieldMask = static_cast<int>(0x7fffffffu >> (31 - shift));
    const int frame = index >> shift;
    unsigned char* const base =
        obj->frames + obj->frameStride * frame;
    const int fraction = fieldMask & index;
    const int cached = obj->cachedKey;

    int from;
    if (cached != -1 && (cached >> shift) == frame && index >= cached) {
        from = cached & fieldMask;
    } else {
        // 0x00497CC2..0x00497D2D: every channel primed from its record.
        if (ClipAt<unsigned char>(clip, 0x06) != 0) {
            unsigned entry = 0;
            unsigned offset = 0;
            const unsigned char* record = base;
            int taken = 0;
            do {
                math::UnpackByteIntoSlot(
                    record,
                    At<unsigned short>(obj->descriptors + entry,
                                       0xc),
                    reinterpret_cast<float*>(obj->decoded +
                                             offset));
                entry += 0xe;
                record += 2;
                ++taken;
                offset += 0x10;
            } while (taken < static_cast<int>(ClipAt<unsigned char>(clip, 0x06)));
        }
        from = 0;
    }

    // 0x00497D33..0x00497DFD: deltas added, step by step forwards.
    unsigned char table[0x1c];
    float delta[4];
    if (from < fraction) {
        const unsigned char* walk =
            base + (from + 2) * ClipAt<unsigned char>(clip, 0x06);
        int steps = fraction - from;
        do {
            if (ClipAt<unsigned char>(clip, 0x06) != 0) {
                unsigned entry = 0;
                unsigned offset = 0;
                int taken = 0;
                do {
                    UnpackSixteenBitFields(
                        obj->descriptors + entry, table,obj->clip->rotationRange);
                    UnpackAxisAndBlend(walk, table,
                                                              delta);
                    ++walk;
                    entry += 0xe;
                    for (unsigned lane = 0; lane < 0x10; lane += 4) {
                        float* const cell = reinterpret_cast<float*>(
                            obj->decoded + offset + lane);
                        cell[0] = static_cast<float>(
                            static_cast<Real>(delta[lane / 4]) +
                            cell[0]);
                    }
                    ++taken;
                    offset += 0x10;
                } while (taken <
                         static_cast<int>(ClipAt<unsigned char>(clip, 0x06)));
            }
        } while (--steps != 0);
    }

    // 0x00497E01..0x00497ECC: the blend factor between the two keys.
    obj->cachedKey = index;
    const int next = index + 1;

    bool exact;
    volatile float blend = 0.0f;
    if (times == nullptr) {
        exact = static_cast<Real>(time) ==
                static_cast<Real>(frameKey);
        if (!exact) {
            blend = static_cast<float>(static_cast<Real>(time) -
                                       static_cast<Real>(frameKey));
        }
    } else if (index == 0) {
        exact = static_cast<Real>(time) ==
                static_cast<Real>(
                    kZero_497b90);
        if (!exact) {
            const int first = times[0];
            blend = static_cast<float>(static_cast<Real>(time) /
                                       static_cast<Real>(first));
        }
    } else {
        const int low = times[index - 1];
        exact = static_cast<Real>(time) ==
                static_cast<Real>(low);
        if (!exact) {
            const int high = times[index];
            blend = static_cast<float>(
                (static_cast<Real>(time) -
                 static_cast<Real>(low)) /
                (static_cast<Real>(high) -
                 static_cast<Real>(low)));
        }
    }

    unsigned char* const slots = static_cast<unsigned char*>(output) + 0x10;
    const bool interpolate =
        !exact &&
        index < static_cast<int>(ClipAt<unsigned short>(clip, 0x04)) - 1;

    if (!interpolate) {
        // 0x00498263..0x00498405: the buffer composed as it is.
        if (ClipAt<unsigned char>(clip, 0x06) != 0) {
            unsigned entry = 0;
            unsigned offset = 0;
            int taken = 0;
            do {
                const unsigned kind = At<unsigned short>(
                    obj->descriptors + entry, 0xc);
                float* const out =
                    reinterpret_cast<float*>(slots + ids[taken] * 0x30);
                const float* const q = reinterpret_cast<const float*>(
                    obj->decoded + offset);
                const float* const r = reinterpret_cast<const float*>(
                    obj->rightRotations + offset);
                const float* const s = reinterpret_cast<const float*>(
                    obj->leftRotations + offset);
                if (kind == 0) {
                    ComposeLeft_497b90(out, q, s);
                } else if (kind == 1) {
                    ComposeBoth_497b90(out, q, r, s);
                } else {
                    ComposeRight_497b90(out, q, r);
                }
                ++taken;
                entry += 0xe;
                offset += 0x10;
            } while (taken < static_cast<int>(ClipAt<unsigned char>(clip, 0x06)));
        }
        return 1;
    }

    const int nextFrame = next >> shift;
    unsigned char* const nextBase =
        obj->frames + obj->frameStride * nextFrame;
    float mixed[4];
    if (nextFrame != frame) {
        // 0x00497EF8..0x00498083: the next key opens a new frame; its
        // two-byte record is the target.
        if (ClipAt<unsigned char>(clip, 0x06) != 0) {
            unsigned entry = 0;
            unsigned offset = 0;
            const unsigned char* record = nextBase;
            int taken = 0;
            do {
                const unsigned kind = At<unsigned short>(
                    obj->descriptors + entry, 0xc);
                math::UnpackByteIntoSlot(record, kind,
                                                           delta);
                const float* const q = reinterpret_cast<const float*>(
                    obj->decoded + offset);
                math::LerpFourAndNormalise(q, delta, mixed,
                                                          blend);
                float* const out =
                    reinterpret_cast<float*>(slots + ids[taken] * 0x30);
                if (kind == 0) {
                    ComposeLeft_497b90(
                        out, mixed,
                        reinterpret_cast<const float*>(
                            obj->leftRotations + offset));
                } else if (kind == 1) {
                    SkeletonPose::ComposeRotation(
                        out,
                        reinterpret_cast<const float*>(obj->rightRotations + offset),
                        reinterpret_cast<const float*>(obj->leftRotations + offset),
                        mixed);
                } else {
                    ComposeRight_497b90(
                        out, mixed,
                        reinterpret_cast<const float*>(
                            obj->rightRotations + offset));
                }
                entry += 0xe;
                record += 2;
                ++taken;
                offset += 0x10;
            } while (taken < static_cast<int>(ClipAt<unsigned char>(clip, 0x06)));
        }
        return 1;
    }

    // 0x00498086..0x0049825E: the next key is one more step of the same
    // frame; the target is the buffer plus its delta.
    const unsigned char* walk =
        nextBase + (fraction + 2) * ClipAt<unsigned char>(clip, 0x06);
    if (ClipAt<unsigned char>(clip, 0x06) != 0) {
        unsigned entry = 0;
        unsigned offset = 0;
        int taken = 0;
        do {
            unsigned char* const descriptor =
                obj->descriptors + entry;
            UnpackSixteenBitFields(descriptor, table,obj->clip->rotationRange);
            UnpackAxisAndBlend(walk, table, delta);
            const float* const q = reinterpret_cast<const float*>(
                obj->decoded + offset);
            delta[0] = static_cast<float>(
                static_cast<Real>(delta[0]) + q[0]);
            delta[1] = static_cast<float>(
                static_cast<Real>(delta[1]) + q[1]);
            delta[2] = static_cast<float>(
                static_cast<Real>(delta[2]) + q[2]);
            delta[3] = static_cast<float>(
                static_cast<Real>(delta[3]) + q[3]);
            math::LerpFourAndNormalise(q, delta, mixed, blend);
            const unsigned kind = At<unsigned short>(descriptor, 0xc);
            float* const out =
                reinterpret_cast<float*>(slots + ids[taken] * 0x30);
            if (kind == 0) {
                ComposeLeft_497b90(out, mixed,
                                   reinterpret_cast<const float*>(
                                       obj->leftRotations +
                                       offset));
            } else if (kind == 1) {
                SkeletonPose::ComposeRotation(
                    out,
                    reinterpret_cast<const float*>(obj->rightRotations + offset),
                    reinterpret_cast<const float*>(obj->leftRotations + offset),
                    mixed);
            } else {
                ComposeRight_497b90(out, mixed,
                                    reinterpret_cast<const float*>(
                                        obj->rightRotations +
                                        offset));
            }
            ++walk;
            entry += 0xe;
            ++taken;
            offset += 0x10;
        } while (taken < static_cast<int>(ClipAt<unsigned char>(clip, 0x06)));
    }
    return 1;
}
};
template<class Real> struct Delta498420 {
static bool Wanted_498420(const unsigned* mask,unsigned id){return (mask[id>>5]&(1u<<(id&31)))!=0;}

static constexpr float kOne_498420=1.0f;
static constexpr float kZero_498420=0.0f;
static constexpr float kHalfByte_498420=1.0f/127.0f;
static constexpr float kByte_498420=1.0f/255.0f;
static constexpr float kHalfWord_498420=2.0f/32767.0f;
static constexpr float kWord_498420=2.0f/65535.0f;
static Real Product_498420(float a, float b) {
    return static_cast<Real>(a) * b;
}

// Kind 2 and above: the sample q composed with the channel's rotation at
// +0x28 (0x00498809..0x004988EC, 0x00498A09..0x00498AED,
// 0x00498B95..0x00498CBD).
static void ComposeRight_498420(float* out, const float* q, const float* r) {
    out[0] = static_cast<float>(Product_498420(q[3], r[0]) -
                                Product_498420(q[2], r[1]));
    out[1] = static_cast<float>(Product_498420(q[2], r[0]) +
                                Product_498420(q[3], r[1]));
    out[2] = static_cast<float>(Product_498420(q[2], r[3]) +
                                Product_498420(q[3], r[2]));
    out[3] = static_cast<float>(Product_498420(q[3], r[3]) -
                                Product_498420(q[2], r[2]));
}

// Kind 0: the sample q composed with the channel's rotation at +0x2C
// (0x0049888F..0x004988EC, 0x00498A8F..0x00498AED,
// 0x00498C6E..0x00498CBD).
static void ComposeLeft_498420(float* out, const float* q, const float* s) {
    out[0] = static_cast<float>(Product_498420(q[3], s[0]) +
                                Product_498420(q[0], s[3]));
    out[1] = static_cast<float>(Product_498420(q[0], s[2]) +
                                Product_498420(q[3], s[1]));
    out[2] = static_cast<float>(Product_498420(q[3], s[2]) -
                                Product_498420(q[0], s[1]));
    out[3] = static_cast<float>(Product_498420(q[3], s[3]) -
                                Product_498420(q[0], s[0]));
}

// Kind 1 with no blend: 0x00497A90 written in place (0x00498BEC..0x00498C69).
// The first two products stay wide on the register stack (`fld st(1)` reads
// them twice), the other two go through the frame words [esp+0x5C] and
// [esp+0x60], so they are rounded to float.
static void ComposeBoth_498420(float* out, const float* q, const float* r,
                               const float* s) {
    const Real a = Product_498420(r[0], q[3]);
    const Real b = Product_498420(q[1], r[3]);
    volatile float c = static_cast<float>(-Product_498420(q[1], r[0]));
    volatile float d = static_cast<float>(Product_498420(r[3], q[3]));
    out[0] = static_cast<float>(a * s[3] - b * s[2]);
    out[1] = static_cast<float>(b * s[3] + a * s[2]);
    const Real cd = d;
    const Real cc = c;
    out[2] = static_cast<float>(cd * s[2] + cc * s[3]);
    out[3] = static_cast<float>(cd * s[3] - cc * s[2]);
}


static unsigned char Run(void* self, float time,
                                               const unsigned* mask,
                                               void* output) {
    auto* const obj = static_cast<DeltaRotationSampler*>(self);
    // 0x00498427..0x004984C7: the key number and its position.
    PrepareDeltaRotation(*obj);
    auto* const clip = obj->clip;
    const int frameKey =
        ::nfs::math::IntegerConversion::ToInt32(static_cast<Real>(time));
    const unsigned short* const times =
        ClipAt<const unsigned short*>(clip, 0x08);

    int index;
    if (times == nullptr) {
        if (frameKey < 0) {
            index = 0;
        } else {
            const int keys = ClipAt<unsigned short>(clip, 0x04);
            index = (frameKey < keys) ? frameKey : (keys - 1);
        }
    } else if (frameKey < static_cast<int>(times[0])) {
        index = 0;
    } else {
        int cursor = obj->cachedKey;
        cursor = (cursor < 1) ? 0 : (cursor - 1);
        const unsigned short* walk = times + cursor;
        if (static_cast<int>(*walk) > frameKey) {
            // 0x004984B1..0x004984C4: backwards.
            while (cursor > 0) {
                if (static_cast<int>(*walk) <= frameKey) {
                    break;
                }
                --cursor;
                --walk;
            }
        } else {
            // 0x0049848D..0x004984AF: forwards.
            const int last =
                static_cast<int>(ClipAt<unsigned short>(clip, 0x04)) - 2;
            if (cursor < last) {
                ++walk;
                for (;;) {
                    if (static_cast<int>(*walk) > frameKey) {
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

    // 0x004984CB..0x0049852D: frame, fraction, and where to start.
    const unsigned char* const ids = ClipAt<unsigned char*>(clip, 0x0c);
    const int shift = ClipAt<unsigned char>(clip, 0x07);
    const int fieldMask = static_cast<int>(0x7fffffffu >> (31 - shift));
    const int frame = index >> shift;
    unsigned char* const base =
        obj->frames + obj->frameStride * frame;
    const int fraction = fieldMask & index;
    const int cached = obj->cachedKey;

    int from;
    if (cached != -1 && (cached >> shift) == frame && index >= cached) {
        from = cached & fieldMask;
    } else {
        // 0x00498536..0x004985C2: every wanted channel primed from its
        // record; the record cursor moves on for every channel.
        if (ClipAt<unsigned char>(clip, 0x06) != 0) {
            unsigned entry = 0;
            unsigned offset = 0;
            const unsigned char* record = base;
            int taken = 0;
            do {
                if (Wanted_498420(mask, ids[taken])) {
                    math::UnpackByteIntoSlot(
                        record,
                        At<unsigned short>(
                            obj->descriptors + entry, 0xc),
                        reinterpret_cast<float*>(
                            obj->decoded + offset));
                }
                entry += 0xe;
                ++taken;
                offset += 0x10;
                record += 2;
            } while (taken < static_cast<int>(ClipAt<unsigned char>(clip, 0x06)));
        }
        from = 0;
    }

    // 0x004985C4..0x0049869A: deltas added, step by step forwards; the
    // delta cursor moves on for every channel.
    unsigned char table[0x1c];
    float delta[4];
    if (from < fraction) {
        const unsigned char* walk =
            base + (from + 2) * ClipAt<unsigned char>(clip, 0x06);
        int steps = fraction - from;
        do {
            if (ClipAt<unsigned char>(clip, 0x06) != 0) {
                unsigned entry = 0;
                unsigned offset = 0;
                int taken = 0;
                do {
                    if (Wanted_498420(mask, ids[taken])) {
                        UnpackSixteenBitFields(
                            obj->descriptors + entry, table,obj->clip->rotationRange);
                        UnpackAxisAndBlend(
                            walk, table, delta);
                        for (unsigned lane = 0; lane < 0x10; lane += 4) {
                            float* const cell = reinterpret_cast<float*>(
                                obj->decoded + offset +
                                lane);
                            cell[0] = static_cast<float>(
                                static_cast<Real>(delta[lane / 4]) +
                                cell[0]);
                        }
                    }
                    ++walk;
                    ++taken;
                    entry += 0xe;
                    offset += 0x10;
                } while (taken <
                         static_cast<int>(ClipAt<unsigned char>(clip, 0x06)));
            }
        } while (--steps != 0);
    }

    // 0x004986A0..0x0049874C: the blend factor between the two keys (the
    // key times re-read from the clip at 0x004986A7).
    obj->cachedKey = index;
    const int next = index + 1;
    const unsigned short* const keyTimes =
        ClipAt<const unsigned short*>(clip, 0x08);

    bool exact;
    volatile float blend = 0.0f;
    if (keyTimes == nullptr) {
        exact = static_cast<Real>(time) ==
                static_cast<Real>(frameKey);
        if (!exact) {
            blend = static_cast<float>(static_cast<Real>(time) -
                                       static_cast<Real>(frameKey));
        }
    } else if (index == 0) {
        exact = static_cast<Real>(time) ==
                static_cast<Real>(
                    kZero_498420);
        if (!exact) {
            const int first = keyTimes[0];
            blend = static_cast<float>(static_cast<Real>(time) /
                                       static_cast<Real>(first));
        }
    } else {
        const int low = keyTimes[index - 1];
        exact = static_cast<Real>(time) ==
                static_cast<Real>(low);
        if (!exact) {
            const int high = keyTimes[index];
            blend = static_cast<float>(
                (static_cast<Real>(time) -
                 static_cast<Real>(low)) /
                (static_cast<Real>(high) -
                 static_cast<Real>(low)));
        }
    }

    unsigned char* const slots = static_cast<unsigned char*>(output) + 0x10;
    const bool interpolate =
        !exact &&
        index < static_cast<int>(ClipAt<unsigned short>(clip, 0x04)) - 1;

    if (!interpolate) {
        // 0x00498B2E..0x00498CE1: the buffer composed as it is.
        if (ClipAt<unsigned char>(clip, 0x06) != 0) {
            unsigned entry = 0;
            unsigned offset = 0;
            int taken = 0;
            do {
                const unsigned id = ids[taken];
                if (Wanted_498420(mask, id)) {
                    const unsigned kind = At<unsigned short>(
                        obj->descriptors + entry, 0xc);
                    float* const out =
                        reinterpret_cast<float*>(slots + id * 0x30);
                    const float* const q = reinterpret_cast<const float*>(
                        obj->decoded + offset);
                    if (kind == 0) {
                        ComposeLeft_498420(
                            out, q,
                            reinterpret_cast<const float*>(
                                obj->leftRotations + offset));
                    } else if (kind == 1) {
                        ComposeBoth_498420(
                            out, q,
                            reinterpret_cast<const float*>(
                                obj->rightRotations + offset),
                            reinterpret_cast<const float*>(
                                obj->leftRotations + offset));
                    } else {
                        ComposeRight_498420(
                            out, q,
                            reinterpret_cast<const float*>(
                                obj->rightRotations + offset));
                    }
                }
                entry += 0xe;
                ++taken;
                offset += 0x10;
            } while (taken < static_cast<int>(ClipAt<unsigned char>(clip, 0x06)));
        }
        return 1;
    }

    const int nextFrame = next >> shift;
    unsigned char* const nextBase =
        obj->frames + obj->frameStride * nextFrame;
    float mixed[4];
    if (nextFrame != frame) {
        // 0x00498778..0x0049891B: the next key opens a new frame; its
        // two-byte record is the target.
        if (ClipAt<unsigned char>(clip, 0x06) != 0) {
            unsigned entry = 0;
            unsigned offset = 0;
            const unsigned char* record = nextBase;
            int taken = 0;
            do {
                const unsigned id = ids[taken];
                if (Wanted_498420(mask, id)) {
                    const unsigned kind = At<unsigned short>(
                        obj->descriptors + entry, 0xc);
                    math::UnpackByteIntoSlot(record, kind,
                                                               delta);
                    const float* const q = reinterpret_cast<const float*>(
                        obj->decoded + offset);
                    math::LerpFourAndNormalise(q, delta,
                                                              mixed, blend);
                    float* const out =
                        reinterpret_cast<float*>(slots + id * 0x30);
                    if (kind == 0) {
                        ComposeLeft_498420(
                            out, mixed,
                            reinterpret_cast<const float*>(
                                obj->leftRotations + offset));
                    } else if (kind == 1) {
                        SkeletonPose::ComposeRotation(
                            out,
                            reinterpret_cast<const float*>(
                                obj->rightRotations + offset),
                            reinterpret_cast<const float*>(
                                obj->leftRotations + offset),
                            mixed);
                    } else {
                        ComposeRight_498420(
                            out, mixed,
                            reinterpret_cast<const float*>(
                                obj->rightRotations + offset));
                    }
                }
                entry += 0xe;
                ++taken;
                record += 2;
                offset += 0x10;
            } while (taken < static_cast<int>(ClipAt<unsigned char>(clip, 0x06)));
        }
        return 1;
    }

    // 0x0049892D..0x00498B1A: the next key is one more step of the same
    // frame; the target is the buffer plus its delta, each sum rounded into
    // the delta words before the blend reads them.
    const unsigned char* walk =
        nextBase + (fraction + 2) * ClipAt<unsigned char>(clip, 0x06);
    if (ClipAt<unsigned char>(clip, 0x06) != 0) {
        unsigned entry = 0;
        unsigned offset = 0;
        int taken = 0;
        do {
            const unsigned id = ids[taken];
            if (Wanted_498420(mask, id)) {
                unsigned char* const descriptor =
                    obj->descriptors + entry;
                UnpackSixteenBitFields(descriptor, table,obj->clip->rotationRange);
                UnpackAxisAndBlend(walk, table,
                                                          delta);
                const float* const q = reinterpret_cast<const float*>(
                    obj->decoded + offset);
                delta[0] = static_cast<float>(
                    static_cast<Real>(delta[0]) + q[0]);
                delta[1] = static_cast<float>(
                    static_cast<Real>(delta[1]) + q[1]);
                delta[2] = static_cast<float>(
                    static_cast<Real>(delta[2]) + q[2]);
                delta[3] = static_cast<float>(
                    static_cast<Real>(delta[3]) + q[3]);
                math::LerpFourAndNormalise(q, delta, mixed,
                                                          blend);
                const unsigned kind = At<unsigned short>(descriptor, 0xc);
                float* const out =
                    reinterpret_cast<float*>(slots + id * 0x30);
                if (kind == 0) {
                    ComposeLeft_498420(
                        out, mixed,
                        reinterpret_cast<const float*>(
                            obj->leftRotations + offset));
                } else if (kind == 1) {
                    SkeletonPose::ComposeRotation(
                        out,
                        reinterpret_cast<const float*>(
                            obj->rightRotations + offset),
                        reinterpret_cast<const float*>(
                            obj->leftRotations + offset),
                        mixed);
                } else {
                    ComposeRight_498420(
                        out, mixed,
                        reinterpret_cast<const float*>(
                            obj->rightRotations + offset));
                }
            }
            ++walk;
            ++taken;
            entry += 0xe;
            offset += 0x10;
        } while (taken < static_cast<int>(ClipAt<unsigned char>(clip, 0x06)));
    }
    return 1;
}
};
}
void PrepareDeltaQuaternion(DeltaQuaternionSampler& state){
 if(state.frames)return;
 auto& clip=*state.clip;const unsigned channels=ClipAt<unsigned char>(&clip,6),group=1u<<ClipAt<unsigned char>(&clip,16);
 state.quantization=clip.payload;state.frames=clip.payload+channels*12;state.secondaryIds=clip.secondaryIds;state.secondaryRecords=clip.secondaryRecords;
 state.frameStride=int(((group+1u)*channels*3u+1u)&~1u);
 if(channels)state.decoded=static_cast<unsigned char*>(state.allocator->allocate(state.allocator->context,channels*16));
}
void PrepareDeltaRotation(DeltaRotationSampler& state){
 if(state.decoded)return;
 auto& clip=*state.clip;const unsigned channels=ClipAt<unsigned char>(&clip,6),group=1u<<ClipAt<unsigned char>(&clip,7);
 state.descriptors=clip.payload;state.frames=clip.payload+channels*14;state.frameStride=int(((group+1u)*channels+1u)&~1u);
 state.decoded=static_cast<unsigned char*>(state.allocator->allocate(state.allocator->context,channels*16));
 state.rightRotations=static_cast<unsigned char*>(state.allocator->allocate(state.allocator->context,channels*16));
 state.leftRotations=static_cast<unsigned char*>(state.allocator->allocate(state.allocator->context,channels*16));
 for(unsigned i=0;i<channels;++i){float table[7];UnpackSixteenBitFields(state.descriptors+i*14,table,clip.rotationRange);const unsigned kind=At<unsigned char>(table,24);float* right=reinterpret_cast<float*>(state.rightRotations+i*16);float* left=reinterpret_cast<float*>(state.leftRotations+i*16);
  if(kind==0){right[0]=right[1]=right[2]=0;right[3]=1;const float angles[]={0,table[0],table[1]};math::QuaternionFromEulerAngles(angles,left);}
  else if(kind==1){const float first[]={table[0],0,0},second[]={0,0,table[1]};math::QuaternionFromEulerAngles(first,right);math::QuaternionFromEulerAngles(second,left);}
  else{const float angles[]={table[0],table[1],0};math::QuaternionFromEulerAngles(angles,right);left[0]=left[1]=left[2]=0;left[3]=1;}
 }
}
unsigned char SampleDeltaQuaternion(DeltaQuaternionSampler& state,unsigned time,void* pose,const unsigned* mask){
 return math::WithPrecision([&]<class Real>(){return mask?Delta4a4c70<Real>::Run(&state,time,mask,pose):Delta4a42c0<Real>::Run(&state,time,pose,nullptr);});
}
unsigned char SampleDeltaRotation(DeltaRotationSampler& state,unsigned time,void* pose,const unsigned* mask){
 return math::WithPrecision([&]<class Real>(){return mask?Delta498420<Real>::Run(&state,std::bit_cast<float>(time),mask,pose):Delta497b90<Real>::Run(&state,time,pose,nullptr);});
}
}
