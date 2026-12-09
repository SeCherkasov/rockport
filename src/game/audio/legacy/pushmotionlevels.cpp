#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/audio/banks/message_bank_node_lists.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/legacy/class_0089983c.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
int PitchMultiplier_4ea620(unsigned cents);
}  // namespace nfs::audio



// The rest of the 0x004A8BA0..0x005848B0 sweep. These bodies sit on the seam
// between the simulation and the mixer: they read floats out of the world and
// write integers in mixer units into a parameter block, then hand the block to
// whoever is listening.
//
// Three things recur and each is transcribed the same way throughout.
//
// The clamps. MSVC 7.1 writes `x < 0 ? 0 : (x > hi ? hi : x)` as two compares
// against the register and never as a pair of cmov, and the order of the two
// compares is visible in which branch keeps the value. Both helpers below have
// that order.
//
// _ftol. Every float that becomes an integer goes through the CRT routine at
// 0x007C4B80, which truncates toward zero through a 64-bit intermediate --
// not a rounding conversion, and not a 32-bit one.
//
// The x87 register. `fst DWORD` writes a rounded copy and leaves the register
// alone, so the value compared next is eighty bits wide while the value
// reloaded a few instructions later is thirty-two. Where the original spills
// and reloads, so does this; where it keeps the register, the intermediate
// stays `long double`.

namespace nfs::audio {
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

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline long double Wide(float value) {
    return value;
}

inline int TruncateToInt(long double value) {
    return static_cast<int>(static_cast<long long>(value));
}

inline int ClampToRange(int value, int highest) {
    if (value < 0) {
        return 0;
    }
    if (value > highest) {
        return highest;
    }
    return value;
}

inline int ClampSignedRange(int value, int lowest, int highest) {
    if (value < lowest) {
        return lowest;
    }
    if (value > highest) {
        return highest;
    }
    return value;
}

}  // namespace

// 0x004EFBE0 -- thiscall, bare `ret`: no stack arguments. Slot 128 of
// vtable_00899664. Turns the emitter's speed through the world into the pitch,
// volume, rate and detune the mixer wants, and posts the block.
//
// Object fields:
//
//   +0x10  the packed control word. Its first dword carries the volume in the
//          low half and a pitch in the high half; its +0x08 carries a detune
//          in the low half, which 0x004EA620 sign-extends from bit 15 before
//          turning it into a number of cents.
//   +0x14  the emitter. Its +0x38 is a live flag -- clear and nothing happens
//          at all -- and its +0x34 is the moving body, whose +0x50, +0x54 and
//          +0x58 are its velocity and whose +0x22C says the body is parked.
//   +0x28  the parameter block: +0x08 pitch, +0x0C detune, +0x10 volume,
//          +0x14 rate. Its first word is the listener and its payload starts
//          four bytes in.
//   +0x30  where the listener's own handle is copied back.
//
// A body that exists and is not parked means silence: the block is zeroed and
// posted, and nothing is computed. Everything else -- including no body at all
// -- goes down the computing path.
//
// That last word is not a figure of speech. `cmp eax,edx; je` sends a null
// +0x34 straight into `fld DWORD PTR [eax+0x58]`, and the three loads below
// dereference the same null for the same reason. It is reproduced rather than
// guarded because a guard would change which values the mixer receives on
// whatever path reaches here with no body; if that path is ever taken the
// original crashes too, and hiding it here would only move the crash.
//
// The speed is scaled by two constants and clamped into [0, 1024]. The zero end
// is the sign test on the eighty-bit product; the top end reloads the rounded
// copy, so the value handed to _ftol is a float either way. Both comparisons
// are written as the negation the original's `fnstsw` gives, which puts a NaN
// product on the zero side exactly as `test ah,0x41; jne` does.
void NFS_THISCALL PushMotionLevels_4efbe0(void* self) {
    auto* const obj = static_cast<Class_0089983C*>(self);
    using SubmitFn = void* NFS_THISCALL(void*, void*);
    using CentsFn = int(unsigned);
    using ReadHandleFn = int NFS_THISCALL(void*, int*);

    void* const emitter = obj->field_14;
    if (At<unsigned char>(emitter, 0x38) == 0) {
        return;
    }

    void* const body = At<void*>(emitter, 0x34);
    if (body != nullptr && At<unsigned char>(body, 0x22c) == 0) {
        void* const block = obj->field_28;
        if (block == nullptr) {
            return;
        }
        At<int>(block, 0x08) = 0;
        At<int>(obj->field_28, 0x10) = 0;
        void* const post = obj->field_28;
        if (At<void*>(post, 0x00) == nullptr) {
            return;
        }
        ::nfs::CodeAt<SubmitFn>(0x0083179cu)(
            At<void*>(post, 0x00), static_cast<unsigned char*>(post) + 4);
        return;
    }

    void* const block = obj->field_28;
    if (block == nullptr) {
        return;
    }

    // Null `body` reaches here. See the note above.
    const long double vx = Wide(At<float>(body, 0x50));
    const long double vy = Wide(At<float>(body, 0x54));
    const long double vz = Wide(At<float>(body, 0x58));
    const long double speed = __builtin_sqrtl((vx * vx + vy * vy) + vz * vz);

    // ds:0x008967E0 is 2.23699f, ds:0x008991BC is 7.31429f.
    const long double scaled = speed * Wide(NFS_OBJ(sharedMilesPerHourPerMetrePerSecond)) *
                               Wide(NFS_OBJ(rdata_008991BC));
    const float narrowed = static_cast<float>(scaled);

    long double chosen = 0.0L;
    // ds:0x00890968 is 0.0f, ds:0x00898760 is 1024.0f.
    if (scaled > 0.0L) {
        const float ceiling = NFS_OBJ(sharedFloat1024);
        chosen = (ceiling < narrowed) ? Wide(ceiling) : Wide(narrowed);
    }
    const int rate = TruncateToInt(chosen);

    void* const control = obj->field_10;
    int cents = 0;
    if (control != nullptr) {
        cents = ::nfs::Named<CentsFn>(&::nfs::audio::PitchMultiplier_4ea620)(At<unsigned>(control, 0x08) &
                                                    0xffffu);
    }
    const int detune = cents - 0x1000;

    int pitch = 0;
    if (control != nullptr) {
        pitch = (At<int>(control, 0x00) >> 16) & 0x7fff;
    }
    At<int>(block, 0x08) = ClampToRange(pitch, 0x7fff);

    int volume = 0;
    void* const control_again = obj->field_10;
    if (control_again != nullptr) {
        void* const gate = At<void*>(
            At<void*>(*reinterpret_cast<void**>(NFS_AT(bss_00911FA8)), 0x24), 0x24);
        const int packed = At<int>(control_again, 0x00);
        if (gate != nullptr) {
            volume = packed & 0xffff;
        }
    }

    At<int>(obj->field_28, 0x10) = ClampToRange(volume, 0xffff);
    At<int>(obj->field_28, 0x14) = ClampToRange(rate, 0x3ff);
    At<int>(obj->field_28, 0x0c) =
        ClampSignedRange(detune, -0x3fff, 0x3fff);

    void* const post = obj->field_28;
    if (At<void*>(post, 0x00) != nullptr) {
        ::nfs::CodeAt<SubmitFn>(0x0083179cu)(
            At<void*>(post, 0x00), static_cast<unsigned char*>(post) + 4);
    }

    // The slot is zeroed before the test, not inside it, so a listenerless
    // block still writes a zero into +0x30.
    void* const holder = obj->field_28;
    int handle = 0;
    if (At<void*>(holder, 0x00) != nullptr) {
        MessageBankNodeLists::ReadReferenceCount(At<void*>(holder, 0x00), &handle);
    }
    obj->field_30 = handle;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004EFBE0, nfs::audio::PushMotionLevels_4efbe0);
NFS_DIAGNOSTIC_CODE(0x004EFBE0, nfs::audio::PushMotionLevels_4efbe0);
