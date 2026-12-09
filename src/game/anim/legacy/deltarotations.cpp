#if defined(__x86_64__)
#include "game/anim/blending/rotation_sampler.h"
#include <bit>
namespace nfs::anim {
unsigned char Sample_497b90(void* self, unsigned time, void* output, void* extra){return SampleDeltaRotation(*static_cast<DeltaRotationSampler*>(self),time,output,static_cast<const unsigned*>(extra));}
}
#else
#include "game/anim/skeleton/skeleton_pose.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/anim/legacy/class_00895908.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void NFS_REGPARM3 LerpFourAndNormalise(const float* from, const float* to, float* result, float fraction);
void NFS_THISCALL UnpackSixteenBitFields(const void* self, void* result);
}  // namespace nfs::math
namespace nfs::sweep39 {
void NFS_THISCALL BuildEntryRotations_497860(void* self);
}  // namespace nfs::sweep39



// Sampling of a delta-compressed rotation clip whose channels are composed
// with two fixed rotations per channel: slot 6 of vtable_00895908. The
// sibling of anim/deltaquatsample.cpp (vtable_00895868 slot 6), with the
// same key search and blend factor. The clip at +0x0C: key count +0x04,
// channel count +0x06, fraction width +0x07, optional key times +0x08,
// channel ids +0x0C. The object: channel descriptors of 0xE bytes at +0x10
// (the kind at +0xC), frames of +0x18 bytes from +0x14, the key cached at
// +0x1C, the decode buffer at +0x24 and two rotations per channel built by
// 0x00497860 at +0x28 and +0x2C, sixteen bytes a channel each.
//
// A frame starts with one two-byte record per channel (0x00494C70), then one
// byte per channel for every step inside the frame (0x00494BC0 unpacks the
// descriptor, 0x00494D10 the byte against it).

namespace nfs::anim {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

constexpr auto kZero_497b90 = NFS_DATA_LOCATION(sharedFloatZero);  // 0.0f


// The products of two floats are exact on the register stack; each output
// is one wide sum or difference of two of them, rounded once on the store.
inline long double Product_497b90(float a, float b) {
    return static_cast<long double>(a) * b;
}

// Kind 2 and above: the sample q composed with the channel's rotation at
// +0x28 (0x00497F60..0x00497FBB, 0x004982B9..0x00498307).
inline void ComposeRight_497b90(float* out, const float* q, const float* r) {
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
inline void ComposeLeft_497b90(float* out, const float* q, const float* s) {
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
inline void ComposeBoth_497b90(float* out, const float* q, const float* r,
                               const float* s) {
    const long double a = Product_497b90(q[3], r[0]);
    const long double b = Product_497b90(r[3], q[1]);
    volatile float c = static_cast<float>(-Product_497b90(q[1], r[0]));
    volatile float d = static_cast<float>(Product_497b90(r[3], q[3]));
    out[0] = static_cast<float>(a * s[3] - b * s[2]);
    out[1] = static_cast<float>(b * s[3] + a * s[2]);
    const long double cd = d;
    const long double cc = c;
    out[2] = static_cast<float>(cd * s[2] + cc * s[3]);
    out[3] = static_cast<float>(cd * s[3] - cc * s[2]);
}

}  // namespace

// 0x00497860 -- thiscall, no stack words, bare `ret`: sets the object up.
using Prepare497b90Fn = void NFS_THISCALL(void* self);
// 0x00494C70 -- thiscall, two stack words, `ret 0x8`: a two-byte record in
// ecx opened into four floats, the kind choosing the leading slot.
using Record497b90Fn = void NFS_THISCALL(const void* record, unsigned kind,
                                         float* out);
// 0x00494BC0 -- thiscall, one stack word, `ret 0x4`: the descriptor in ecx
// opened into a 0x19-byte table.
using Table497b90Fn = void NFS_THISCALL(const void* descriptor, void* table);
// 0x00494D10 -- thiscall, two stack words, `ret 0x8`: one delta byte in ecx
// read against the table into four floats.
using Delta497b90Fn = void NFS_THISCALL(const void* delta, const void* table,
                                        float* out);
// 0x00496C10 -- three pointers in eax, edx, ecx and the factor on the stack,
// bare `ret`: regparm(3), caller cleans up.
using Blend497b90Fn = void NFS_REGPARM3(const float* from, const float* to,
                                        float* out, float at);
// Slot 0x4C of the object's table -- thiscall, three words.
// The time goes on as the raw word it arrived as, never through the FPU.
using Other497b90Fn = unsigned char NFS_THISCALL(void* self, unsigned time,
                                                 void* extra, void* output);



// 0x00497B90, 2177 bytes. Samples the clip at `time` into `output` (+0x10,
// 0x30 bytes a channel id). A non-null third argument hands the whole call
// to slot 0x4C with the arguments reordered (time, extra, output) and
// returns its answer. Otherwise the answer is `mov al,0x1`. thiscall, three
// stack words, `ret 0xc`.
unsigned char NFS_THISCALL Sample_497b90(void* self, unsigned timeBits,
                                         void* output, void* extra) {
    auto* const obj = static_cast<Class_00895908*>(self);
    if (extra != nullptr) {
        return Slot<Other497b90Fn>(self, 0x4c)(self, timeBits, extra, output);
    }
    const float time = __builtin_bit_cast(float, timeBits);

    // 0x00497BB7..0x00497C64: the key number and its position.
    ::nfs::Named<Prepare497b90Fn>(&::nfs::sweep39::BuildEntryRotations_497860)(self);
    const int frameKey = ::nfs::math::IntegerConversion::ToInt32FromFloatBits(timeBits);
    void* const clip = obj->field_c;
    unsigned short* const times = At<unsigned short*>(clip, 0x08);

    int index;
    if (times == nullptr) {
        if (frameKey < 0) {
            index = 0;
        } else {
            const int keys = At<unsigned short>(clip, 0x04);
            index = (frameKey < keys) ? frameKey : (keys - 1);
        }
    } else if (frameKey < static_cast<int>(times[0])) {
        index = 0;
    } else {
        int cursor = obj->field_1c;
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
                static_cast<int>(At<unsigned short>(clip, 0x04)) - 2;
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
    const unsigned char* const ids = At<unsigned char*>(clip, 0x0c);
    const int shift = At<unsigned char>(clip, 0x07);
    const int fieldMask = static_cast<int>(0x7fffffffu >> (31 - shift));
    const int frame = index >> shift;
    unsigned char* const base =
        obj->field_14 + obj->field_18 * frame;
    const int fraction = fieldMask & index;
    const int cached = obj->field_1c;

    int from;
    if (cached != -1 && (cached >> shift) == frame && index >= cached) {
        from = cached & fieldMask;
    } else {
        // 0x00497CC2..0x00497D2D: every channel primed from its record.
        if (At<unsigned char>(clip, 0x06) != 0) {
            unsigned entry = 0;
            unsigned offset = 0;
            const unsigned char* record = base;
            int taken = 0;
            do {
                ::nfs::CodeAt<Record497b90Fn>(0x00494c70u)(
                    record,
                    At<unsigned short>(obj->field_10 + entry,
                                       0xc),
                    reinterpret_cast<float*>(obj->field_24 +
                                             offset));
                entry += 0xe;
                record += 2;
                ++taken;
                offset += 0x10;
            } while (taken < static_cast<int>(At<unsigned char>(clip, 0x06)));
        }
        from = 0;
    }

    // 0x00497D33..0x00497DFD: deltas added, step by step forwards.
    unsigned char table[0x1c];
    float delta[4];
    if (from < fraction) {
        const unsigned char* walk =
            base + (from + 2) * At<unsigned char>(clip, 0x06);
        int steps = fraction - from;
        do {
            if (At<unsigned char>(clip, 0x06) != 0) {
                unsigned entry = 0;
                unsigned offset = 0;
                int taken = 0;
                do {
                    ::nfs::Named<Table497b90Fn>(&::nfs::math::UnpackSixteenBitFields)(
                        obj->field_10 + entry, table);
                    ::nfs::CodeAt<Delta497b90Fn>(0x00494d10u)(walk, table,
                                                              delta);
                    ++walk;
                    entry += 0xe;
                    for (unsigned lane = 0; lane < 0x10; lane += 4) {
                        float* const cell = reinterpret_cast<float*>(
                            obj->field_24 + offset + lane);
                        cell[0] = static_cast<float>(
                            static_cast<long double>(delta[lane / 4]) +
                            cell[0]);
                    }
                    ++taken;
                    offset += 0x10;
                } while (taken <
                         static_cast<int>(At<unsigned char>(clip, 0x06)));
            }
        } while (--steps != 0);
    }

    // 0x00497E01..0x00497ECC: the blend factor between the two keys.
    obj->field_1c = index;
    const int next = index + 1;

    bool exact;
    volatile float blend = 0.0f;
    if (times == nullptr) {
        exact = static_cast<long double>(time) ==
                static_cast<long double>(frameKey);
        if (!exact) {
            blend = static_cast<float>(static_cast<long double>(time) -
                                       static_cast<long double>(frameKey));
        }
    } else if (index == 0) {
        exact = static_cast<long double>(time) ==
                static_cast<long double>(
                    *reinterpret_cast<const float*>(NFS_LOCATION_ADDRESS(kZero_497b90)));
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

    unsigned char* const slots = static_cast<unsigned char*>(output) + 0x10;
    const bool interpolate =
        !exact &&
        index < static_cast<int>(At<unsigned short>(clip, 0x04)) - 1;

    if (!interpolate) {
        // 0x00498263..0x00498405: the buffer composed as it is.
        if (At<unsigned char>(clip, 0x06) != 0) {
            unsigned entry = 0;
            unsigned offset = 0;
            int taken = 0;
            do {
                const unsigned kind = At<unsigned short>(
                    obj->field_10 + entry, 0xc);
                float* const out =
                    reinterpret_cast<float*>(slots + ids[taken] * 0x30);
                const float* const q = reinterpret_cast<const float*>(
                    obj->field_24 + offset);
                const float* const r = reinterpret_cast<const float*>(
                    obj->field_28 + offset);
                const float* const s = reinterpret_cast<const float*>(
                    obj->field_2c + offset);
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
            } while (taken < static_cast<int>(At<unsigned char>(clip, 0x06)));
        }
        return 1;
    }

    const int nextFrame = next >> shift;
    unsigned char* const nextBase =
        obj->field_14 + obj->field_18 * nextFrame;
    float mixed[4];
    if (nextFrame != frame) {
        // 0x00497EF8..0x00498083: the next key opens a new frame; its
        // two-byte record is the target.
        if (At<unsigned char>(clip, 0x06) != 0) {
            unsigned entry = 0;
            unsigned offset = 0;
            const unsigned char* record = nextBase;
            int taken = 0;
            do {
                const unsigned kind = At<unsigned short>(
                    obj->field_10 + entry, 0xc);
                ::nfs::CodeAt<Record497b90Fn>(0x00494c70u)(record, kind,
                                                           delta);
                const float* const q = reinterpret_cast<const float*>(
                    obj->field_24 + offset);
                ::nfs::Named<Blend497b90Fn>(&::nfs::math::LerpFourAndNormalise)(q, delta, mixed,
                                                          blend);
                float* const out =
                    reinterpret_cast<float*>(slots + ids[taken] * 0x30);
                if (kind == 0) {
                    ComposeLeft_497b90(
                        out, mixed,
                        reinterpret_cast<const float*>(
                            obj->field_2c + offset));
                } else if (kind == 1) {
                    SkeletonPose::ComposeRotation(
                        out,
                        reinterpret_cast<const float*>(obj->field_28 + offset),
                        reinterpret_cast<const float*>(obj->field_2c + offset),
                        mixed);
                } else {
                    ComposeRight_497b90(
                        out, mixed,
                        reinterpret_cast<const float*>(
                            obj->field_28 + offset));
                }
                entry += 0xe;
                record += 2;
                ++taken;
                offset += 0x10;
            } while (taken < static_cast<int>(At<unsigned char>(clip, 0x06)));
        }
        return 1;
    }

    // 0x00498086..0x0049825E: the next key is one more step of the same
    // frame; the target is the buffer plus its delta.
    const unsigned char* walk =
        nextBase + (fraction + 2) * At<unsigned char>(clip, 0x06);
    if (At<unsigned char>(clip, 0x06) != 0) {
        unsigned entry = 0;
        unsigned offset = 0;
        int taken = 0;
        do {
            unsigned char* const descriptor =
                obj->field_10 + entry;
            ::nfs::Named<Table497b90Fn>(&::nfs::math::UnpackSixteenBitFields)(descriptor, table);
            ::nfs::CodeAt<Delta497b90Fn>(0x00494d10u)(walk, table, delta);
            const float* const q = reinterpret_cast<const float*>(
                obj->field_24 + offset);
            delta[0] = static_cast<float>(
                static_cast<long double>(delta[0]) + q[0]);
            delta[1] = static_cast<float>(
                static_cast<long double>(delta[1]) + q[1]);
            delta[2] = static_cast<float>(
                static_cast<long double>(delta[2]) + q[2]);
            delta[3] = static_cast<float>(
                static_cast<long double>(delta[3]) + q[3]);
            ::nfs::Named<Blend497b90Fn>(&::nfs::math::LerpFourAndNormalise)(q, delta, mixed, blend);
            const unsigned kind = At<unsigned short>(descriptor, 0xc);
            float* const out =
                reinterpret_cast<float*>(slots + ids[taken] * 0x30);
            if (kind == 0) {
                ComposeLeft_497b90(out, mixed,
                                   reinterpret_cast<const float*>(
                                       obj->field_2c +
                                       offset));
            } else if (kind == 1) {
                SkeletonPose::ComposeRotation(
                    out,
                    reinterpret_cast<const float*>(obj->field_28 + offset),
                    reinterpret_cast<const float*>(obj->field_2c + offset),
                    mixed);
            } else {
                ComposeRight_497b90(out, mixed,
                                    reinterpret_cast<const float*>(
                                        obj->field_28 +
                                        offset));
            }
            ++walk;
            entry += 0xe;
            ++taken;
            offset += 0x10;
        } while (taken < static_cast<int>(At<unsigned char>(clip, 0x06)));
    }
    return 1;
}

}  // namespace nfs::anim

NFS_BIND_CODE(0x00497b90, nfs::anim::Sample_497b90);
NFS_DIAGNOSTIC_CODE(0x00497b90, nfs::anim::Sample_497b90);

#endif
