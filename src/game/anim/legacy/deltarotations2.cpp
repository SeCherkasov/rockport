#if defined(__x86_64__)
#include "game/anim/blending/rotation_sampler.h"
#include <bit>
namespace nfs::anim {
unsigned char SampleMasked_498420(void* self, float time, const unsigned* mask, void* output){return SampleDeltaRotation(*static_cast<DeltaRotationSampler*>(self),std::bit_cast<unsigned>(time),output,mask);}
}
#else
#include "game/anim/skeleton/skeleton_pose.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/x87.h"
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
// with two fixed rotations per channel, under a channel mask: slot 19
// (+0x4C) of vtable_00895908, the body 0x00497B90 (slot 6) hands itself to
// when its third argument is not null. Belongs next to
// src/game/anim/legacy/deltarotations.cpp, whose header describes the object and
// the frame layout; the key search, the blend factor and the three ways of
// composing are the same, step for step.
//
// What differs from 0x00497B90: every per-channel step is gated by the
// channel's bit in the mask -- bit (id & 31) of word id >> 5, with id the
// byte from the clip's channel ids at +0x0C -- while the delta cursors move
// on whether or not the bit is set; the kind-1 compose of the buffer as it
// is (no blend) is written in place, the other two kind-1 composes call
// 0x00497A90 as in the sibling.

namespace nfs::anim {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

constexpr auto kZero_498420 = NFS_DATA_LOCATION(sharedFloatZero);  // 0.0f

// The channel's bit in the caller's mask (`test [mask+(id>>5)*4],1<<id`).
inline bool Wanted_498420(const unsigned* mask, unsigned id) {
    return (mask[id >> 5] & (1u << (id & 0x1f))) != 0;
}

// The products of two floats are exact on the register stack; each output
// is one wide sum or difference of two of them, rounded once on the store.
inline long double Product_498420(float a, float b) {
    return static_cast<long double>(a) * b;
}

// Kind 2 and above: the sample q composed with the channel's rotation at
// +0x28 (0x00498809..0x004988EC, 0x00498A09..0x00498AED,
// 0x00498B95..0x00498CBD).
inline void ComposeRight_498420(float* out, const float* q, const float* r) {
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
inline void ComposeLeft_498420(float* out, const float* q, const float* s) {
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
inline void ComposeBoth_498420(float* out, const float* q, const float* r,
                               const float* s) {
    const long double a = Product_498420(r[0], q[3]);
    const long double b = Product_498420(q[1], r[3]);
    volatile float c = static_cast<float>(-Product_498420(q[1], r[0]));
    volatile float d = static_cast<float>(Product_498420(r[3], q[3]));
    out[0] = static_cast<float>(a * s[3] - b * s[2]);
    out[1] = static_cast<float>(b * s[3] + a * s[2]);
    const long double cd = d;
    const long double cc = c;
    out[2] = static_cast<float>(cd * s[2] + cc * s[3]);
    out[3] = static_cast<float>(cd * s[3] - cc * s[2]);
}

}  // namespace

// 0x00497860 -- thiscall, no stack words, bare `ret`: sets the object up.
using Prepare498420Fn = void NFS_THISCALL(void* self);
// 0x00494C70 -- thiscall, two stack words, `ret 0x8`: a two-byte record in
// ecx opened into four floats, the kind choosing the leading slot.
using Record498420Fn = void NFS_THISCALL(const void* record, unsigned kind,
                                         float* out);
// 0x00494BC0 -- thiscall, one stack word, `ret 0x4`: the descriptor in ecx
// opened into a 0x1C-byte table.
using Table498420Fn = void NFS_THISCALL(const void* descriptor, void* table);
// 0x00494D10 -- thiscall, two stack words, `ret 0x8`: one delta byte in ecx
// read against the table into four floats.
using Delta498420Fn = void NFS_THISCALL(const void* delta, const void* table,
                                        float* out);
// 0x00496C10 -- three pointers in eax, edx, ecx and the factor on the stack,
// bare `ret`: regparm(3), caller cleans up.
using Blend498420Fn = void NFS_REGPARM3(const float* from, const float* to,
                                        float* out, float at);



// 0x00498420, 2259 bytes. Samples the clip at `time` into `output` (+0x10,
// 0x30 bytes a channel id), only the channels whose bit is set in `mask`.
// Answers 1 (`mov al,0x1` at 0x00498924, 0x00498B23, 0x00498CEA).
// thiscall, three stack words, `ret 0xc`.
unsigned char NFS_THISCALL SampleMasked_498420(void* self, float time,
                                               const unsigned* mask,
                                               void* output) {
    auto* const obj = static_cast<Class_00895908*>(self);
    // 0x00498427..0x004984C7: the key number and its position.
    ::nfs::Named<Prepare498420Fn>(&::nfs::sweep39::BuildEntryRotations_497860)(self);
    void* const clip = obj->field_c;
    const int frameKey =
        ::nfs::math::IntegerConversion::ToInt32(static_cast<long double>(time));
    const unsigned short* const times =
        At<const unsigned short*>(clip, 0x08);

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

    // 0x004984CB..0x0049852D: frame, fraction, and where to start.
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
        // 0x00498536..0x004985C2: every wanted channel primed from its
        // record; the record cursor moves on for every channel.
        if (At<unsigned char>(clip, 0x06) != 0) {
            unsigned entry = 0;
            unsigned offset = 0;
            const unsigned char* record = base;
            int taken = 0;
            do {
                if (Wanted_498420(mask, ids[taken])) {
                    ::nfs::CodeAt<Record498420Fn>(0x00494c70u)(
                        record,
                        At<unsigned short>(
                            obj->field_10 + entry, 0xc),
                        reinterpret_cast<float*>(
                            obj->field_24 + offset));
                }
                entry += 0xe;
                ++taken;
                offset += 0x10;
                record += 2;
            } while (taken < static_cast<int>(At<unsigned char>(clip, 0x06)));
        }
        from = 0;
    }

    // 0x004985C4..0x0049869A: deltas added, step by step forwards; the
    // delta cursor moves on for every channel.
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
                    if (Wanted_498420(mask, ids[taken])) {
                        ::nfs::Named<Table498420Fn>(&::nfs::math::UnpackSixteenBitFields)(
                            obj->field_10 + entry, table);
                        ::nfs::CodeAt<Delta498420Fn>(0x00494d10u)(
                            walk, table, delta);
                        for (unsigned lane = 0; lane < 0x10; lane += 4) {
                            float* const cell = reinterpret_cast<float*>(
                                obj->field_24 + offset +
                                lane);
                            cell[0] = static_cast<float>(
                                static_cast<long double>(delta[lane / 4]) +
                                cell[0]);
                        }
                    }
                    ++walk;
                    ++taken;
                    entry += 0xe;
                    offset += 0x10;
                } while (taken <
                         static_cast<int>(At<unsigned char>(clip, 0x06)));
            }
        } while (--steps != 0);
    }

    // 0x004986A0..0x0049874C: the blend factor between the two keys (the
    // key times re-read from the clip at 0x004986A7).
    obj->field_1c = index;
    const int next = index + 1;
    const unsigned short* const keyTimes =
        At<const unsigned short*>(clip, 0x08);

    bool exact;
    volatile float blend = 0.0f;
    if (keyTimes == nullptr) {
        exact = static_cast<long double>(time) ==
                static_cast<long double>(frameKey);
        if (!exact) {
            blend = static_cast<float>(static_cast<long double>(time) -
                                       static_cast<long double>(frameKey));
        }
    } else if (index == 0) {
        exact = static_cast<long double>(time) ==
                static_cast<long double>(
                    *reinterpret_cast<const float*>(NFS_LOCATION_ADDRESS(kZero_498420)));
        if (!exact) {
            const int first = keyTimes[0];
            blend = static_cast<float>(static_cast<long double>(time) /
                                       static_cast<long double>(first));
        }
    } else {
        const int low = keyTimes[index - 1];
        exact = static_cast<long double>(time) ==
                static_cast<long double>(low);
        if (!exact) {
            const int high = keyTimes[index];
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
        // 0x00498B2E..0x00498CE1: the buffer composed as it is.
        if (At<unsigned char>(clip, 0x06) != 0) {
            unsigned entry = 0;
            unsigned offset = 0;
            int taken = 0;
            do {
                const unsigned id = ids[taken];
                if (Wanted_498420(mask, id)) {
                    const unsigned kind = At<unsigned short>(
                        obj->field_10 + entry, 0xc);
                    float* const out =
                        reinterpret_cast<float*>(slots + id * 0x30);
                    const float* const q = reinterpret_cast<const float*>(
                        obj->field_24 + offset);
                    if (kind == 0) {
                        ComposeLeft_498420(
                            out, q,
                            reinterpret_cast<const float*>(
                                obj->field_2c + offset));
                    } else if (kind == 1) {
                        ComposeBoth_498420(
                            out, q,
                            reinterpret_cast<const float*>(
                                obj->field_28 + offset),
                            reinterpret_cast<const float*>(
                                obj->field_2c + offset));
                    } else {
                        ComposeRight_498420(
                            out, q,
                            reinterpret_cast<const float*>(
                                obj->field_28 + offset));
                    }
                }
                entry += 0xe;
                ++taken;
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
        // 0x00498778..0x0049891B: the next key opens a new frame; its
        // two-byte record is the target.
        if (At<unsigned char>(clip, 0x06) != 0) {
            unsigned entry = 0;
            unsigned offset = 0;
            const unsigned char* record = nextBase;
            int taken = 0;
            do {
                const unsigned id = ids[taken];
                if (Wanted_498420(mask, id)) {
                    const unsigned kind = At<unsigned short>(
                        obj->field_10 + entry, 0xc);
                    ::nfs::CodeAt<Record498420Fn>(0x00494c70u)(record, kind,
                                                               delta);
                    const float* const q = reinterpret_cast<const float*>(
                        obj->field_24 + offset);
                    ::nfs::Named<Blend498420Fn>(&::nfs::math::LerpFourAndNormalise)(q, delta,
                                                              mixed, blend);
                    float* const out =
                        reinterpret_cast<float*>(slots + id * 0x30);
                    if (kind == 0) {
                        ComposeLeft_498420(
                            out, mixed,
                            reinterpret_cast<const float*>(
                                obj->field_2c + offset));
                    } else if (kind == 1) {
                        SkeletonPose::ComposeRotation(
                            out,
                            reinterpret_cast<const float*>(
                                obj->field_28 + offset),
                            reinterpret_cast<const float*>(
                                obj->field_2c + offset),
                            mixed);
                    } else {
                        ComposeRight_498420(
                            out, mixed,
                            reinterpret_cast<const float*>(
                                obj->field_28 + offset));
                    }
                }
                entry += 0xe;
                ++taken;
                record += 2;
                offset += 0x10;
            } while (taken < static_cast<int>(At<unsigned char>(clip, 0x06)));
        }
        return 1;
    }

    // 0x0049892D..0x00498B1A: the next key is one more step of the same
    // frame; the target is the buffer plus its delta, each sum rounded into
    // the delta words before the blend reads them.
    const unsigned char* walk =
        nextBase + (fraction + 2) * At<unsigned char>(clip, 0x06);
    if (At<unsigned char>(clip, 0x06) != 0) {
        unsigned entry = 0;
        unsigned offset = 0;
        int taken = 0;
        do {
            const unsigned id = ids[taken];
            if (Wanted_498420(mask, id)) {
                unsigned char* const descriptor =
                    obj->field_10 + entry;
                ::nfs::Named<Table498420Fn>(&::nfs::math::UnpackSixteenBitFields)(descriptor, table);
                ::nfs::CodeAt<Delta498420Fn>(0x00494d10u)(walk, table,
                                                          delta);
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
                ::nfs::Named<Blend498420Fn>(&::nfs::math::LerpFourAndNormalise)(q, delta, mixed,
                                                          blend);
                const unsigned kind = At<unsigned short>(descriptor, 0xc);
                float* const out =
                    reinterpret_cast<float*>(slots + id * 0x30);
                if (kind == 0) {
                    ComposeLeft_498420(
                        out, mixed,
                        reinterpret_cast<const float*>(
                            obj->field_2c + offset));
                } else if (kind == 1) {
                    SkeletonPose::ComposeRotation(
                        out,
                        reinterpret_cast<const float*>(
                            obj->field_28 + offset),
                        reinterpret_cast<const float*>(
                            obj->field_2c + offset),
                        mixed);
                } else {
                    ComposeRight_498420(
                        out, mixed,
                        reinterpret_cast<const float*>(
                            obj->field_28 + offset));
                }
            }
            ++walk;
            ++taken;
            entry += 0xe;
            offset += 0x10;
        } while (taken < static_cast<int>(At<unsigned char>(clip, 0x06)));
    }
    return 1;
}

}  // namespace nfs::anim

NFS_BIND_CODE(0x00498420, nfs::anim::SampleMasked_498420);
NFS_DIAGNOSTIC_CODE(0x00498420, nfs::anim::SampleMasked_498420);

#endif
