#include "game/math/scalar/integer_conversion.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/anim/legacy/class_00895b60.h"
#include "core/original_data/shared/objects.h"




// Remaining packed vector clip sampler. Its whole numerical body is unchanged.
namespace nfs::anim {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

inline long double Wide(float value) { return value; }


}  // namespace

// 0x0049AF00 -- the full frame unpacker; thiscall, `ret 0x18`, answer in
// eax that the tail path hands back unchanged.
using Unpack4a6d10Fn = bool NFS_THISCALL(void* self, float time,
                                         float* answer, const void* bitmap,
                                         bool blend, int index, float amount);

// 0x004A6D10, 1977 bytes. Samples a packed clip at `time` into `answer`.
// thiscall, three stack words, `ret 0xC`, al = 1 (or the unpacker's eax
// when a channel bitmap is given).
//
// The clip is the object at +0xC: key times at +0x8 (none: one key a
// frame), key count at +0x10, bone count at +0x12, raw channels at +0x13,
// the per-bone slot table at +0xC, per-bone scale triples every 32 bytes
// from +0x28, and the 16-bit samples, three a bone, from +0x18 plus 32
// bytes a bone. The key found last is cached at +0x10 of the sampler.
bool NFS_THISCALL Sample_4a6d10(void* self, float time, float* answer,
                                const void* bitmap) {
    auto* const obj = static_cast<::nfs::anim::Class_00895B60*>(self);
    // 0x004A6D16..0x004A6D34: the time runs faster by the byte at +0x13
    // when +0x12 says so; the scaled time is written back to the slot.
    if (obj->field_12 != 0u) {
        volatile float scaled =
            static_cast<long double>(obj->field_13) *
            Wide(time);
        time = scaled;
    }
    unsigned char* const clip = At<unsigned char*>(self, 0xc);
    const int frame = ::nfs::math::IntegerConversion::ToInt32(Wide(time));
    const unsigned short* const keys =
        At<const unsigned short*>(clip, 0x8);
    volatile float amount = 0.0f;
    bool blend;
    int index;
    if (keys == nullptr) {
        // 0x004A6D5B..0x004A6DA0: one key a frame, clamped to the count.
        const int count = At<unsigned short>(clip, 0x10);
        if (frame < 0) {
            index = 0;
        } else if (frame >= count) {
            index = count - 1;
        } else {
            index = frame;
        }
        const long double at = static_cast<long double>(frame);
        blend = !(Wide(time) == at);
        amount = static_cast<float>(Wide(time) - at);
        if (index >= At<unsigned short>(clip, 0x10) - 1) {
            blend = false;
        }
    } else {
        // 0x004A6DA5..0x004A6E3F: search from the cached key, forward or
        // backward; before the first key the index is zero.
        index = 0;
        if (frame >= keys[0]) {
            const unsigned short cached = obj->field_10;
            int k = cached < 1u ? 0 : cached - 1;
            if (!(keys[k] > frame)) {
                const int limit = At<unsigned short>(clip, 0x10) - 2;
                while (k < limit && !(keys[k + 1] > frame)) {
                    ++k;
                }
            } else {
                while (k > 0 && keys[k] > frame) {
                    --k;
                }
            }
            index = k + 1;
        }
        if (index == 0) {
            // 0x004A6DFC: before the first key, the fraction of the way
            // from zero, unless the time is exactly 0.0 (0x00890968).
            if (Wide(time) == Wide(Constant(NFS_AT(sharedFloatZero)))) {
                blend = false;
            } else {
                blend = true;
                amount = static_cast<float>(
                    Wide(time) / static_cast<long double>(keys[0]));
            }
        } else {
            // 0x004A6E49..0x004A6E8A: between keys index-1 and index,
            // unless the time sits exactly on the first of them.
            const long double early = static_cast<long double>(
                keys[index - 1]);
            if (Wide(time) == early) {
                blend = false;
            } else {
                const long double late =
                    static_cast<long double>(keys[index]);
                blend = true;
                amount = static_cast<float>((Wide(time) - early) /
                                            (late - early));
            }
        }
        if (index >= At<unsigned short>(clip, 0x10) - 1) {
            blend = false;
        }
    }

    obj->field_10 = static_cast<unsigned short>(index);
    if (bitmap != nullptr) {
        // 0x004A74A2: channels picked by a bitmap go to the unpacker.
        return ::nfs::CodeAt<Unpack4a6d10Fn>(0x0049af00u)(self, time, answer, bitmap,
                                                   blend, index, amount);
    }

    const int bones = clip[0x12];
    unsigned char* const base = clip + 0x18 + bones * 32;
    const unsigned short* const slots =
        At<const unsigned short*>(clip, 0xc);
    const short* from = reinterpret_cast<const short*>(base + index * bones *
                                                               6);
    if (blend) {
        // 0x004A6EDB..0x004A727F: lerp two keys. The first two terms of
        // the early key and the first of the late key stay wide; the rest
        // pass through float slots, as the original's stores do.
        const short* to = reinterpret_cast<const short*>(
            base + (index + 1) * bones * 6);
        for (int i = 0; i < bones; ++i) {
            const float* const scale =
                reinterpret_cast<const float*>(clip + 0x28 + i * 32);
            const long double a0 = static_cast<long double>(from[0]) *
                                   Wide(scale[0]);
            const long double a1 = static_cast<long double>(from[1]) *
                                   Wide(scale[1]);
            volatile float a2 = static_cast<long double>(from[2]) *
                                Wide(scale[2]);
            const long double b0 = static_cast<long double>(to[0]) *
                                   Wide(scale[0]);
            volatile float b1 = static_cast<long double>(to[1]) *
                                Wide(scale[1]);
            volatile float b2 = static_cast<long double>(to[2]) *
                                Wide(scale[2]);
            const unsigned slot = slots[i];
            answer[slot] =
                static_cast<float>((b0 - a0) * Wide(amount) + a0);
            answer[slot + 1] =
                static_cast<float>((Wide(b1) - a1) * Wide(amount) + a1);
            const float early = a2;
            answer[slot + 2] = static_cast<float>(
                (Wide(b2) - Wide(early)) * Wide(amount) + Wide(early));
            from += 3;
            to += 3;
        }
    } else {
        // 0x004A7293..0x004A7441: one key, scaled straight.
        for (int i = 0; i < bones; ++i) {
            const float* const scale =
                reinterpret_cast<const float*>(clip + 0x28 + i * 32);
            const unsigned slot = slots[i];
            answer[slot] = static_cast<float>(
                static_cast<long double>(from[0]) * Wide(scale[0]));
            answer[slot + 1] = static_cast<float>(
                static_cast<long double>(from[1]) * Wide(scale[1]));
            answer[slot + 2] = static_cast<float>(
                static_cast<long double>(from[2]) * Wide(scale[2]));
            from += 3;
        }
    }

    // 0x004A7443..0x004A7494: raw channels, three words each, copied as
    // words from the word-aligned block after all the samples.
    if (clip[0x13] != 0u) {
        const unsigned short* const extra = slots + bones;
        const unsigned* record = reinterpret_cast<const unsigned*>(
            (reinterpret_cast<unsigned>(base) +
             At<unsigned short>(clip, 0x10) * bones * 6 + 3u) &
            ~3u);
        for (int j = 0; j < clip[0x13]; ++j) {
            const unsigned slot = extra[j];
            ::nfs::StoreWord<unsigned>(answer, slot * 4u, record[0]);
            ::nfs::StoreWord<unsigned>(answer, slot * 4u + 4u, record[1]);
            ::nfs::StoreWord<unsigned>(answer, slot * 4u + 8u, record[2]);
            record += 3;
        }
    }
    return true;
}

}  // namespace nfs::anim

NFS_BIND_CODE(0x004a6d10, nfs::anim::Sample_4a6d10);
NFS_DIAGNOSTIC_CODE(0x004a6d10, nfs::anim::Sample_4a6d10);
