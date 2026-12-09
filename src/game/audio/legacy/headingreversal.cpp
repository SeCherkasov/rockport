#include "core/original_data/shared/shared_float_operands.h"
#include "game/time/published_clock_ticks.h"
#include "game/audio/speech/current_sound_ai.h"
#include "game/audio/legacy/soundai.h"
#include "game/math/vectors/vector_constants.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sweep06 {
long double Distance_4100a0(const float* a, const float* b);;
using Distance_4100a0Fn = long double(const float* a, const float* b);;
}  // namespace nfs::sweep06

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
long double NFS_THISCALL ForwardSpeed_70a600(void* self);
}  // namespace nfs::audio
namespace nfs::sweep28 {
}  // namespace nfs::sweep28



// 0x0070A840 -- one frame of the watch that notices a car driving against the
// heading it was last seen holding, and asks the nearest cop to say something
// about it. thiscall, no stack words, a bare `ret`, and 0x0071E8A0 is the
// only caller.
//
// The band it sits in is the game's speech: 0x00708390 next door is
// SoundAI::FindClosestCop by the reference map, and the manager this body
// reads out of 0x00993CC8 is the same one that body takes as its object.
//
// The state is a block of globals rather than fields, because there is one
// watch at a time: 0x00993F24 counts the frames the car has been facing the
// wrong way, 0x00993F28 holds the place it was standing when the watch
// opened, 0x00993F34 the heading it held then, and 0x00993F40 two bits that
// say those two vectors have been cleared once since the level started. The
// zero vector they are cleared to is the one at 0x008A2FB4, read out of the
// image the way the original reads it -- once, above both tests.
//
// Fields of the object: +0x4C the two flags, bit 0 "watching" and bit 4
// "told"; +0x30 the time the watch was last disturbed; +0x40 the alignment
// last seen; +0x78 the heading now.
//
// Polarity, and it is four different questions against two constants:
//
//  * 0x0070A86A `test ah,0x1` with `jne` keeps C0 alone, which "less" and
//    "unordered" raise together, so what falls through is the plain
//    `level >= 0.7`.
//  * 0x0070A8DA `test ah,0x5` with `jp` lets only "less" fall through.
//  * 0x0070A944, 0x0070A953, 0x0070AA09, 0x0070AA9D and 0x0070AAD5
//    `test ah,0x41` with `jne` leave only "greater" falling through.
//  * 0x0070A9A7 is the same mask with `jp`, which is the other way about:
//    "greater" and "unordered" take the jump and "less" and "equal" fall
//    through.
//
// The alignment stays on the register stack across all of it -- `fcom` and
// `fst`, not `fcomp` and `fstp`, until 0x0070A99F finally takes it off -- so
// it is a wide value here, and the copy at +0x40 is the narrow one the
// original parks with `fst`.

namespace nfs::audio {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
inline Fn* Vt(void* object, unsigned offset) {
    unsigned char* const table = *reinterpret_cast<unsigned char**>(object);
    return *reinterpret_cast<Fn**>(table + offset);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

inline long double Wide(float value) { return value; }

// 0x0070A600 -- not restored yet. thiscall, no stack words, bare `ret`, and
// the answer is left on the register stack; the caller's next instruction is
// `fcom`, so the alias says the wide type.
using AlignmentFn = long double NFS_THISCALL(void* self);
// 0x004100A0 -- the distance between two points of three floats, cdecl.
using DistanceFn = long double(const float* left, const float* right);
// 0x00708390 -- SoundAI::FindClosestCop by the reference map.
// The direct SoundAI owner keeps its native thiscall/RET8 front separate.
// Slot +0xCC of whatever that answers: thiscall, no stack words.
using TellFn = void NFS_THISCALL(void* cop);

// Everything that closes the watch does these three, and the two exits that
// do not are the ones that never opened it.
inline void CloseWatch(void* self, unsigned flags) {
    At<unsigned>(self, 0x4cu) = flags & 0xffffffeeu;
    At<int>(self, 0x30u) = NFS_OBJ(publishedWorldClockTicks);
}

}  // namespace

void NFS_THISCALL TrackHeadingReversal_70a840(void* self) {
    void* const manager = Global<void*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
    if (At<short>(manager, 0x148u) <= 0) {
        CloseWatch(self, At<unsigned>(self, 0x4cu));
        return;
    }

    const long double level =
        ::nfs::Named<AlignmentFn>(&::nfs::audio::ForwardSpeed_70a600)(self);
    if (level >= Constant(NFS_AT(sharedFloat0p7)) &&
        (At<unsigned>(self, 0x4cu) & 0x10u) == 0u) {
        At<int>(self, 0x30u) = NFS_OBJ(publishedWorldClockTicks);
    }

    const unsigned zeroFirst = ::nfs::math::vectorConstants.ZeroVectorBits(0);
    const unsigned zeroSecond = ::nfs::math::vectorConstants.ZeroVectorBits(1);
    const unsigned zeroThird = ::nfs::math::vectorConstants.ZeroVectorBits(2);
    unsigned once = NFS_OBJ(bss_00993F40);
    if ((once & 1u) == 0u) {
        once |= 1u;
        NFS_OBJ(bss_00993F40) = once;
        Global<unsigned>(NFS_AT(bss_00993F34)) = zeroFirst;
        Global<unsigned>(NFS_AT(bss_00993F38)) = zeroSecond;
        Global<unsigned>(NFS_AT(bss_00993F3C)) = zeroThird;
    }
    if ((once & 2u) == 0u) {
        once |= 2u;
        NFS_OBJ(bss_00993F40) = once;
        Global<unsigned>(NFS_AT(bss_00993F28)) = zeroFirst;
        Global<unsigned>(NFS_AT(bss_00993F28, __builtin_offsetof(::nfs::copy::Bss_00993F28, field_04))) = zeroSecond;
        Global<unsigned>(NFS_AT(bss_00993F28, __builtin_offsetof(::nfs::copy::Bss_00993F28, field_08))) = zeroThird;
    }

    if (level < Constant(NFS_AT(sharedFloat0p7)) &&
        (At<unsigned>(self, 0x4cu) & 0x11u) == 0u) {
        At<float>(self, 0x40u) = static_cast<float>(level);
        Global<unsigned>(NFS_AT(bss_00993F34)) = At<unsigned>(self, 0x84u);
        Global<unsigned>(NFS_AT(bss_00993F38)) = At<unsigned>(self, 0x88u);
        Global<unsigned>(NFS_AT(bss_00993F3C)) = At<unsigned>(self, 0x8cu);
        At<unsigned>(self, 0x4cu) |= 1u;
        Global<unsigned>(NFS_AT(bss_00993F28)) = At<unsigned>(manager, 0x10cu);
        Global<unsigned>(NFS_AT(bss_00993F28, __builtin_offsetof(::nfs::copy::Bss_00993F28, field_04))) = At<unsigned>(manager, 0x110u);
        Global<unsigned char>(NFS_AT(bss_00993F24)) = 0u;
        Global<unsigned>(NFS_AT(bss_00993F28, __builtin_offsetof(::nfs::copy::Bss_00993F28, field_08))) = At<unsigned>(manager, 0x114u);
    }

    const unsigned opened = At<unsigned>(self, 0x4cu);
    if ((opened & 1u) == 0u) { return; }

    if (level > Constant(NFS_AT(sharedFloatNegative0p7)) && (opened & 0x10u) == 0u) {
        if (level > At<float>(self, 0x40u)) {
            At<unsigned>(self, 0x4cu) = opened & 0xfffffffeu;
            At<int>(self, 0x30u) = NFS_OBJ(publishedWorldClockTicks);
            Global<unsigned char>(NFS_AT(bss_00993F24)) = 0u;
            Global<unsigned>(NFS_AT(bss_00993F28)) = ::nfs::math::vectorConstants.ZeroVectorBits(0);
            Global<unsigned>(NFS_AT(bss_00993F28, __builtin_offsetof(::nfs::copy::Bss_00993F28, field_04))) = ::nfs::math::vectorConstants.ZeroVectorBits(1);
            Global<unsigned>(NFS_AT(bss_00993F28, __builtin_offsetof(::nfs::copy::Bss_00993F28, field_08))) = ::nfs::math::vectorConstants.ZeroVectorBits(2);
        } else {
            const unsigned char counted = Global<unsigned char>(NFS_AT(bss_00993F24));
            At<float>(self, 0x40u) = static_cast<float>(level);
            Global<unsigned char>(NFS_AT(bss_00993F24)) =
                static_cast<unsigned char>(counted + 1u);
        }
    }

    if (level <= Constant(NFS_AT(sharedFloatNegative0p7))) {
        void* const settings = At<void*>(manager, 0x184u);
        const signed char counted =
            static_cast<signed char>(Global<unsigned char>(NFS_AT(bss_00993F24)));
        if (counted >= At<signed char>(settings, 0xb1u) &&
            (At<unsigned>(self, 0x4cu) & 0x10u) == 0u) {
            unsigned place[3];
            place[0] = At<unsigned>(manager, 0x10cu);
            place[1] = At<unsigned>(manager, 0x110u);
            place[2] = At<unsigned>(manager, 0x114u);
            const long double apart = ::nfs::Named<::nfs::sweep06::Distance_4100a0Fn>(&::nfs::sweep06::Distance_4100a0)(
                reinterpret_cast<const float*>(NFS_AT(bss_00993F28)),
                reinterpret_cast<const float*>(place));
            const unsigned flags = At<unsigned>(self, 0x4cu);
            void* const again = At<void*>(manager, 0x184u);
            if (apart > At<float>(again, 0x4cu)) {
                At<unsigned>(self, 0x4cu) = flags & 0xfffffffeu;
                At<int>(self, 0x30u) = NFS_OBJ(publishedWorldClockTicks);
                Global<unsigned char>(NFS_AT(bss_00993F24)) = 0u;
                Global<unsigned>(NFS_AT(bss_00993F28)) = ::nfs::math::vectorConstants.ZeroVectorBits(0);
                Global<unsigned>(NFS_AT(bss_00993F28, __builtin_offsetof(::nfs::copy::Bss_00993F28, field_04))) = ::nfs::math::vectorConstants.ZeroVectorBits(1);
                Global<unsigned>(NFS_AT(bss_00993F28, __builtin_offsetof(::nfs::copy::Bss_00993F28, field_08))) = ::nfs::math::vectorConstants.ZeroVectorBits(2);
            } else {
                At<unsigned>(self, 0x4cu) = flags | 0x10u;
                At<int>(self, 0x30u) = NFS_OBJ(publishedWorldClockTicks);
            }
        }
    }

    const unsigned told = At<unsigned>(self, 0x4cu);
    if ((told & 0x10u) == 0u) { return; }

    const int elapsed = NFS_OBJ(publishedWorldClockTicks) - At<int>(self, 0x30u);
    const long double aligned =
        Wide(NFS_OBJ(bss_00993F3C)) * At<float>(self, 0x80u) +
        Wide(NFS_OBJ(bss_00993F38)) * At<float>(self, 0x7cu) +
        Wide(NFS_OBJ(bss_00993F34)) * At<float>(self, 0x78u);
    if (aligned > Constant(NFS_AT(sharedFloatNegative0p7))) {
        CloseWatch(self, told);
        Global<unsigned char>(NFS_AT(bss_00993F24)) = 0u;
        return;
    }

    void* const settings = At<void*>(manager, 0x184u);
    const long double waited =
        static_cast<long double>(elapsed) * Constant(NFS_AT(sharedQuarterMillisecond));
    if (!(waited > At<float>(settings, 0xa4u))) { return; }

    void* const cop =
        ::nfs::audio::SoundAI::FindClosestCop(manager, 1, 1);
    if (cop == nullptr) { return; }
    Vt<TellFn>(cop, 0xccu)(cop);

    CloseWatch(self, At<unsigned>(self, 0x4cu));
    Global<unsigned char>(NFS_AT(bss_00993F24)) = 0u;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0070a840, nfs::audio::TrackHeadingReversal_70a840);
NFS_DIAGNOSTIC_CODE(0x0070a840, nfs::audio::TrackHeadingReversal_70a840);
