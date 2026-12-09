#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/audio/state/audio_clock_state.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
int WaveAt_81f81a(int code);
}  // namespace nfs::audio



// 0x0081A61D -- 234 bytes, cdecl (plain `ret`), one stack word: the object.
// It takes one step of a low-frequency oscillator and answers the shaped value
// as a whole number.
//
// The object:
//
//   +0x00  byte   which shape: 0 sine, 1 square, 2 saw, anything else triangle
//   +0x04  float  where in the period we are, nought to one
//   +0x08  int    how many steps the period takes; nought or less means off
//   +0x0C  int    how far it swings
//
// Nothing happens when the period is not above nought: 0x0081A62F answers 0
// and leaves the phase where it is.
//
// The step is `0x009C1B54 / period`, worked out once at 0x0081A63B with the
// period converted whole, and it is added to the phase at the very end. The
// phase is brought back into range first, and by repeated subtraction rather
// than by a remainder: 0x0081A65D takes one away at a time for as long as what
// is left is still one or more.
//
// The four shapes, each written from the swing and the phase:
//
//   sine      the quarter-wave table at 0x0081F81A, entered with the phase
//             times 1024 turned into a whole number, and its answer scaled by
//             the swing and by 1/65536
//   square    the swing when the phase has reached a half, nought before that
//   saw       the swing times the phase
//   triangle  twice the swing times the phase up to the half, twice the swing
//             times what is left of the phase after it
//
// Where an unordered comparison goes is decided by the mask and the branch,
// and the three of them here go three different ways:
//
//   0x0081A655  `test ah,0x41` with `jp`   the wrap is not entered by a NaN
//   0x0081A667  `test ah,0x1`  with `je`   plain `>=`; a NaN leaves the loop
//   0x0081A6B4  `test ah,0x1`  with `jne`  plain `>=`; a NaN answers nought
//   0x0081A6D8  `test ah,0x5`  with `jp`   `!(phase < 0.5)`; a NaN takes the
//                                          falling half of the triangle
//
// Written as `>=` and `<` against the halfway constant, those are what C++
// gives on a NaN of its own accord, which is why none of them is negated here.
//
// Rounding. Every `fst`/`fstp` of the original and what stands for it:
//
//   0x0081A641  fstp [ebp-0xc]  the step; nothing above it is reused
//   0x0081A647  fst  [ebp-0x8]  the swing, rounded -- and the sine path below
//                               multiplies by THIS copy while the other three
//                               multiply by the eighty-bit one, so both are
//                               kept. The wide one is exact anyway: it comes
//                               from an integer
//   0x0081A66C  fstp [esi+0x4]  the wrapped phase. The subtraction loop runs
//                               at the register stack's width and only the
//                               value that leaves it is rounded
//   0x0081A682  fstp [ebp+0x8]  the table index before it is made whole
//   0x0081A6B9  fstp [ebp+0x8]  the shaped value, on four of the five paths
//   0x0081A6ED  fstp [ebp+0x8]  the shaped value, on the falling half
//   0x0081A6F8  fstp [esi+0x4]  the phase moved on by one step
//   0x0081A6FE  fistp[ebp-0xc]  the answer
//
// The two `fistp` are not casts: they round by the control word, which is to
// nearest, where a cast would cut towards nought.

namespace nfs::audio {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *::nfs::OpaqueAt<T>(address);
}

inline long double Wide(float value) { return value; }

inline float Narrow(long double value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}

// `fistp` under the running control word: to nearest, not towards nought.
inline int RoundToInt(float value) {
    int answer;
    __asm__ volatile("fistpl %0" : "=m"(answer) : "t"(value) : "st");
    return answer;
}

// 0x0081F81A: the quarter-wave table, one whole number in and one out.
using TableFn = int(int index);

}  // namespace

int SNDAEMSI_updateoscillator(void* self) {
    const int period = At<int>(self, 0x08);
    if (period <= 0) {
        return 0;
    }

    const float step = Narrow(Wide(::nfs::audio::AudioUpdateRate()) / period);

    const int swing = At<int>(self, 0x0c);
    const long double swing_wide = swing;
    const float swing_narrow = static_cast<float>(swing);

    const float one = Global<const float>(NFS_AT(sharedUnitAndBaseInterface));
    if (one <= At<float>(self, 0x04)) {
        long double left = At<float>(self, 0x04);
        do {
            left -= one;
        } while (left >= one);
        At<float>(self, 0x04) = Narrow(left);
    }

    const float half = Global<const float>(NFS_AT(sharedGeneralHalf));
    float shaped;
    switch (At<unsigned char>(self, 0x00)) {
        case 0: {
            const float turn =
                Narrow(Wide(At<float>(self, 0x04)) *
                       Global<const float>(NFS_AT(sharedFloat1024)));  // 1024.0
            const int sample = ::nfs::Named<TableFn>(&::nfs::audio::WaveAt_81f81a)(RoundToInt(turn));
            shaped = Narrow(static_cast<long double>(sample) * swing_narrow *
                            Global<const float>(NFS_AT(sharedFixed16Unit)));  // 1/65536
            break;
        }
        case 1:
            shaped = At<float>(self, 0x04) >= half ? swing_narrow : 0.0f;
            break;
        case 2:
            shaped = Narrow(swing_wide * At<float>(self, 0x04));
            break;
        default:
            if (At<float>(self, 0x04) < half) {
                const long double rise = swing_wide * At<float>(self, 0x04);
                shaped = Narrow(rise + rise);
            } else {
                const long double fall =
                    (1.0L - At<float>(self, 0x04)) * swing_wide;
                shaped = Narrow(fall + fall);
            }
            break;
    }

    At<float>(self, 0x04) = Narrow(Wide(step) + At<float>(self, 0x04));
    return RoundToInt(shaped);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0081a61d, nfs::audio::SNDAEMSI_updateoscillator);
NFS_DIAGNOSTIC_CODE(0x0081a61d, nfs::audio::SNDAEMSI_updateoscillator);
