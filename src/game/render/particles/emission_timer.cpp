#include "game/render/device/scene_effect_settings.h"
#include <bit>
#include "game/render/particles/emission_timer.h"
#include "game/render/particles/emitter.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
long double RandomScaled(float scale);
}  // namespace nfs::math



// 0x004FF190 -- one step of a small state machine that counts a float down and,
// each time it reaches nought, hands the leftover out and reloads itself with a
// randomised interval. thiscall, `ret 0xc`, and the answer is the byte in al:
// nought means the machine did nothing this step.
//
// The object is two words: the state at +0x00, one of six, and the countdown at
// +0x04. The three stack arguments are the elapsed time, the owner the settings
// hang off, and the float the leftover is written to.
//
// Two gates stand in front of everything, and both belong to the body: the byte
// at 0x008F86EC, and bit 4 of the owner's word at +0x18 (`shr eax,0x4` then
// `test al,0x1` on 0x004FF1AB). Either one clear and the call answers nought
// without touching a thing -- not even the leftover, which the first line past
// the gates clears.
//
// The settings are five floats and two bytes at the block the owner reaches
// through +0x7C and then +0x08. The original walks that pair three times over;
// it is written out here the same way, because nothing in between could move
// it and reading it once would be a different program on paper only.
//
//   delay   +0xf4     the first interval, and the only one that is randomised
//                     here rather than on reload -- the byte at +0x113 says so
//   restA   +0xb8 and +0xcc    the pair the state-3 reload is built from
//   restB   +0xd8 and +0xd0    the pair the state-4 reload is built from
//
// Out of those come three flags. Each asks whether its values are non-zero, and
// asks it the way the original does -- `fcomp` against the image's nought at
// 0x00890968, once with `test ah,0x41` and `je` for "greater" and once with
// `test ah,0x5` and `jnp` for "less". Neither branch takes an unordered compare,
// so a not-a-number counts as zero, which is what `> 0.0f || < 0.0f` says in
// C++ as well.
//
// The fourth flag is the byte at +0x112 of the settings or bit 22 of the
// owner's word, and it is the one that decides whether the machine has a second
// half at all. The odd little dance on 0x004FF2F0..0x004FF315 reads, once its
// two entries are put side by side, as the single line it is written as below:
// with no second pair and no flag, the first pair is dropped too.
//
// The dispatch is `jmp DWORD PTR [eax*4+0x4FF4C0]` over states 1..6; the six
// entries of that table are 0x4FF317, 0x4FF39E, 0x4FF3EA, 0x4FF459, 0x4FF375
// and 0x4FF32C, and anything outside 1..6 lands on the last of them.
//
// Every countdown step is the same three instructions -- `fld`, `fsub`, `fcom`
// -- and the store that follows them is `fst`, not `fstp`: the rounded word
// goes to +0x04 and the eighty-bit value stays on the register stack for the
// compare and, in state 3, for the addition that puts the elapsed time back.
// So the wide value and the rounded one are two variables here. The compare is
// `test ah,0x41` with `jp`, which takes "greater" and "unordered" together --
// that is `!(value <= 0)`, not `value > 0`.
//
// 0x0045D9E0 and 0x0045DA70 are the same generator with and without an explicit
// seed: they fold 0x1D872B41 into the word, scale the remainder and answer with
// `fmul` as the last thing they do, so the answer is eighty bits wide and the
// name it is called by here says so. 0x008F3214 is the seed the explicit form
// is given.

namespace nfs::render {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline long double Wide(float value) { return value; }

// Keep the forwarded time word untouched until an arithmetic arm uses it.
float Elapsed(unsigned bits) {
    volatile unsigned slot = bits;
    return std::bit_cast<float>(static_cast<unsigned>(slot));
}

// One rounding to float, forced through memory. Naming the type is not enough
// at -O3: a value the compiler is free to keep on the register stack stays
// eighty bits wide, and the original's `fst DWORD PTR` does not.
inline float Narrow(long double wide) {
    volatile float slot = static_cast<float>(wide);
    return slot;
}

// 0x0045DA70 -- a random fraction of the value, on the shared seed.
using RollFn = long double(float value);

// 0x0045D9E0 -- the same on a seed of its own.
using RollSeededFn = long double(float value, void* seed);

constinit unsigned emissionRandomState = 0xfeed0123u;
void* const kSeed = &emissionRandomState;

// `fcomp` against the image's nought twice over: once for "greater" and once
// for "less". An unordered compare falls on neither branch.
inline bool NonZero(float value) {
    const float zero = Global<const float>(NFS_AT(sharedFloatZero));
    return value > zero || value < zero;
}

// The block the settings live in. The original reaches it afresh every time,
// and so does this.
inline void* SettingsOf(void* owner) {
    return At<void*>(At<void*>(owner, 0x7c), 0x8);
}

}  // namespace

int EmissionTimer::Advance(unsigned elapsedBits, void* owner, float* leftover) {
    void* const self = this;
    if (::nfs::render::ParticleEmissionEnabled() == 0u) {
        return 0;
    }
    if (((At<unsigned>(owner, 0x18) >> 4) & 1u) == 0u) {
        return 0;
    }

    ::nfs::StoreWord(leftover, 0u, 0u);

    float delay = At<float>(SettingsOf(owner), 0xf4);
    if (At<unsigned char>(SettingsOf(owner), 0x113) != 0u) {
        delay = Narrow(::nfs::Named<RollFn>(&::nfs::math::RandomScaled)(delay));
    }

    void* const settings = SettingsOf(owner);
    const float restAbase = At<float>(settings, 0xb8);
    const float restAspan = At<float>(settings, 0xcc);
    const float restBspan = At<float>(settings, 0xd0);
    const float restBbase = At<float>(settings, 0xd8);

    const bool halved = At<unsigned char>(SettingsOf(owner), 0x112) != 0u ||
                        ((At<unsigned>(owner, 0x18) >> 22) & 1u) != 0u;

    const bool hasDelay = NonZero(delay);
    bool hasRestA = NonZero(restAbase) || NonZero(restAspan);
    const bool hasRestB = NonZero(restBbase) || NonZero(restBspan);

    // 0x004FF2F0..0x004FF315 written out: the first pair survives only when
    // there is a second pair or the flag is up.
    if (!hasRestB && hasRestA && !halved) {
        hasRestA = false;
    }

    switch (state) {
    case Initial:
        if (hasDelay) {
            state = Delay;
            remainingSeconds = Narrow(Wide(delay) - Elapsed(elapsedBits));
            return 0;
        }
        if (hasRestA) {
            state = Emitting;
            const long double raised =
                ::nfs::CodeAt<RollSeededFn>(0x0045d9e0u)(restAspan, kSeed) +
                restAbase - Elapsed(elapsedBits);
            remainingSeconds = Narrow(raised);
            if (raised < 0.0L) {
                ::nfs::StoreWord(self, 4u, 0u);
            }
            return 1;
        }
        state = Continuous;
        ::nfs::StoreWord(self, 4u, 0u);
        return 1;

    case Delay: {
        const long double left = Wide(remainingSeconds) - Elapsed(elapsedBits);
        const float rounded = Narrow(left);
        remainingSeconds = rounded;
        if (!(left <= 0.0L)) {
            return 0;
        }
        *leftover = rounded;
        if (hasRestA) {
            state = Emitting;
            remainingSeconds = Narrow(
                ::nfs::CodeAt<RollSeededFn>(0x0045d9e0u)(restAspan, kSeed) +
                restAbase + remainingSeconds);
            return 1;
        }
        state = Continuous;
        ::nfs::StoreWord(self, 4u, 0u);
        return 1;
    }

    case Emitting: {
        const long double left = Wide(remainingSeconds) - Elapsed(elapsedBits);
        remainingSeconds = Narrow(left);
        if (!(left <= 0.0L)) {
            return 1;
        }
        *leftover = Narrow(left + Elapsed(elapsedBits));
        if (halved) {
            state = Finished;
            ::nfs::StoreWord(self, 4u, 0u);
            return 1;
        }
        state = Rest;
        remainingSeconds =
            Narrow(::nfs::CodeAt<RollSeededFn>(0x0045d9e0u)(restBspan, kSeed) +
                   restBbase + remainingSeconds);
        return 1;
    }

    case Rest: {
        const long double left = Wide(remainingSeconds) - Elapsed(elapsedBits);
        const float rounded = Narrow(left);
        remainingSeconds = rounded;
        if (!(left <= 0.0L)) {
            return 0;
        }
        *leftover = rounded;
        state = Emitting;
        remainingSeconds = Narrow(
            ::nfs::CodeAt<RollSeededFn>(0x0045d9e0u)(restAspan, kSeed) +
            restAbase + remainingSeconds);
        return 1;
    }

    case Continuous:
        return 1;

    default:
        return 0;
    }
}

// 0x004FF4E0 repeats the owner's gates before advancing its embedded timer.
int Emitter::AdvanceEmission(unsigned elapsedBits, float* leftover) {
    if (::nfs::render::ParticleEmissionEnabled() == 0) {
        return 0;
    }
    if (((field_18 >> 4) & 1u) == 0u) {
        return 0;
    }
    auto* const timer = reinterpret_cast<EmissionTimer*>(
        reinterpret_cast<unsigned char*>(this) + 8);
    return timer->Advance(elapsedBits, this, leftover);
}

int NFS_THISCALL AdvanceRandomisedTimer_4ff190(void* self, unsigned elapsedBits,
                                             void* owner, float* leftover) {
    return static_cast<EmissionTimer*>(self)->Advance(elapsedBits, owner, leftover);
}
int NFS_THISCALL Advance_4ff4e0(void* self, unsigned elapsedBits, float* leftover) {
    return static_cast<Emitter*>(self)->AdvanceEmission(elapsedBits, leftover);
}

}  // namespace nfs::render

NFS_BIND_CODE(0x004ff190, nfs::render::AdvanceRandomisedTimer_4ff190);
NFS_DIAGNOSTIC_CODE(0x004ff190, nfs::render::AdvanceRandomisedTimer_4ff190);

NFS_BIND_CODE(0x004ff4e0, nfs::render::Advance_4ff4e0);
NFS_DIAGNOSTIC_CODE(0x004ff4e0, nfs::render::Advance_4ff4e0);
