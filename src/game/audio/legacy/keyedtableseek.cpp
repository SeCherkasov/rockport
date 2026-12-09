#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/anim/resources/animation_allocator_storage.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/anim/blending/blended_clip_sampler.h"
#include "core/original_data/shared/objects.h"

// Seek, zEAXSound.obj.

// zEAXSound.obj: the seek of a keyed sample table to a position.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}


// Every `fst`/`fstp DWORD` of the original is a rounding to float; a
// volatile slot is the only form GCC always honours.
float Round49a540(long double value) {
    volatile float slot = value;
    return slot;
}

using Release49a540Fn = void NFS_THISCALL(void* bank, unsigned handle);
using Acquire49a540Fn = unsigned NFS_THISCALL(void* bank, unsigned key);
using Free49a540Fn = void(unsigned handle);

// The sample bank at 0x009117F4 (read again for every call): slot 0x2C
// releases a handle, slot 0x24 acquires one for a key; both `ret 0x4`.
void Release49a540(unsigned handle) {
    void* const bank = ::nfs::anim::CurrentAnimationChannelManager();
    (*reinterpret_cast<Release49a540Fn**>(At<unsigned char*>(bank, 0x0) +
                                          0x2c))(bank, handle);
}

unsigned Acquire49a540(unsigned key) {
    void* const bank = ::nfs::anim::CurrentAnimationChannelManager();
    return (*reinterpret_cast<Acquire49a540Fn**>(
        At<unsigned char*>(bank, 0x0) + 0x24))(bank, key);
}

unsigned Key49a540(void* self, unsigned table, int index) {
    return At<unsigned*>(self, table)[index];
}

// The blend weight +0x48 from the fraction +0x28 and the two spans +0x40
// and +0x44, and the level +0x50 rescaled from the old weight: the sum
// stays wide for the division, as the original keeps it on the stack.
void Blend49a540(void* self, long double second) {
    const float previous = At<float>(self, 0x48);
    const float fraction = At<float>(self, 0x28);
    const long double sum =
        (static_cast<long double>(NFS_OBJ(sharedUnitAndBaseInterface, .unity)) - fraction) /
            At<float>(self, 0x40) +
        static_cast<long double>(fraction) / second;
    At<float>(self, 0x48) = Round49a540(sum);
    At<float>(self, 0x50) = Round49a540(
        (static_cast<long double>(At<float>(self, 0x4c)) +
         At<float>(self, 0x50)) /
            sum * previous -
        At<float>(self, 0x4c));
}

}  // namespace

// 0x0049A540, 684 bytes. Seeks the table to a position: the index is the
// position truncated by _ftol and kept within [0, count - 2] (count at
// +0x2C; the lower bound first), and the fraction +0x28 is the position
// less the index. At the same index (+0x30) only the weights are redone,
// dividing by the stored span +0x44. Otherwise the pair of handles
// +0x18/+0x1C (keys from +0x0C) is rolled one step forward or back through
// the bank at 0x009117F4, or both are released and acquired anew; the
// optional second pair +0x20/+0x24 (keys from +0x14) likewise, except that
// a full refill releases through 0x00445300. The spans come from the two
// entries at the index in the table +0x10: +0x38 is the word +0x06 plus,
// unless bit 0 of byte +0x08 is set, the byte +0x0A of the first; +0x3C
// the same of the second; the index goes to +0x30; +0x40 and +0x44 are
// half the sum of the bytes +0x0A and +0x0B of each, and the weights are
// redone dividing by the second span unrounded. thiscall, one stack word,
// `ret 0x4`.
void NFS_THISCALL Seek_49a540(void* self, float position) {
    auto* const obj = static_cast<nfs::anim::BlendedClipSampler*>(self);
    int index = ::nfs::math::IntegerConversion::ToInt32(static_cast<long double>(position));
    if (index < 0) {
        index = 0;
    }
    const int count = At<int>(self, 0x2c);
    if (index >= count - 1) {
        index = count - 2;
    }
    const float fraction =
        Round49a540(static_cast<long double>(position) - index);
    At<float>(self, 0x28) = fraction;
    if (index == obj->field_30) {
        Blend49a540(self, obj->field_44);
        return;
    }
    const int old = obj->field_30;
    if (index == old + 1) {
        Release49a540(At<unsigned>(self, 0x18));
        At<unsigned>(self, 0x18) = At<unsigned>(self, 0x1c);
        At<unsigned>(self, 0x1c) =
            Acquire49a540(Key49a540(self, 0xc, index + 1));
    } else if (index == old - 1) {
        Release49a540(At<unsigned>(self, 0x1c));
        At<unsigned>(self, 0x1c) = At<unsigned>(self, 0x18);
        At<unsigned>(self, 0x18) = Acquire49a540(Key49a540(self, 0xc, index));
    } else {
        if (At<unsigned>(self, 0x18) != 0) {
            Release49a540(At<unsigned>(self, 0x18));
        }
        if (At<unsigned>(self, 0x1c) != 0) {
            Release49a540(At<unsigned>(self, 0x1c));
        }
        At<unsigned>(self, 0x18) = Acquire49a540(Key49a540(self, 0xc, index));
        At<unsigned>(self, 0x1c) =
            Acquire49a540(Key49a540(self, 0xc, index + 1));
    }
    if (obj->field_14 != nullptr) {
        const int again = obj->field_30;
        if (index == again + 1) {
            Release49a540(At<unsigned>(self, 0x20));
            At<unsigned>(self, 0x20) = obj->field_24;
            obj->field_24 =
                Acquire49a540(Key49a540(self, 0x14, index + 1));
        } else if (index == again - 1) {
            Release49a540(obj->field_24);
            obj->field_24 = At<unsigned>(self, 0x20);
            At<unsigned>(self, 0x20) =
                Acquire49a540(Key49a540(self, 0x14, index));
        } else {
            if (At<unsigned>(self, 0x20) != 0) {
                ::nfs::CodeAt<Free49a540Fn>(0x00445300u)(
                    At<unsigned>(self, 0x20));
            }
            if (obj->field_24 != 0) {
                ::nfs::CodeAt<Free49a540Fn>(0x00445300u)(
                    obj->field_24);
            }
            At<unsigned>(self, 0x20) =
                Acquire49a540(Key49a540(self, 0x14, index));
            obj->field_24 =
                Acquire49a540(Key49a540(self, 0x14, index + 1));
        }
    }
    unsigned char** const entries = At<unsigned char**>(self, 0x10) + index;
    unsigned char* const first = entries[0];
    int start = At<unsigned short>(first, 0x6);
    if ((At<unsigned char>(first, 0x8) & 1) == 0) {
        start = At<unsigned char>(entries[0], 0xa) +
                At<unsigned short>(entries[0], 0x6);
    }
    obj->field_38 = Round49a540(start);
    unsigned char* const second = entries[1];
    int end = At<unsigned short>(second, 0x6);
    if ((At<unsigned char>(entries[1], 0x8) & 1) == 0) {
        end += At<unsigned char>(entries[1], 0xa);
    }
    obj->field_3c = Round49a540(end);
    obj->field_30 = index;
    const int near = At<unsigned char>(entries[0], 0xb) +
                     At<unsigned char>(entries[0], 0xa);
    obj->field_40 = Round49a540(static_cast<long double>(near) *
                                        NFS_OBJ(sharedGeneralHalf));
    const int far = At<unsigned char>(entries[1], 0xb) +
                    At<unsigned char>(entries[1], 0xa);
    const long double span =
        static_cast<long double>(far) * NFS_OBJ(sharedGeneralHalf);
    obj->field_44 = Round49a540(span);
    Blend49a540(self, span);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0049a540, nfs::audio::Seek_49a540);
NFS_DIAGNOSTIC_CODE(0x0049a540, nfs::audio::Seek_49a540);
