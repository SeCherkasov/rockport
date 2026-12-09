#include "game/runtime/flow/manager.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/math/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// 0x006C3870 -- 98 bytes, cdecl, no arguments (plain `ret`, nothing is read
// from the caller's frame; the `push ecx` at 0x006C38B7 opens the four bytes
// the call below needs and `pop ecx` at 0x006C38D0 takes them back).
//
// It picks one blend and hands the blended level to 0x006C37F0. The blend is
// chosen by three questions asked in order:
//
//   the byte at 0x00982C70 set          -> 0.2  from 0x008F9B58
//   otherwise the word at 0x00925E90
//     is not 6                          -> 0.45 from 0x00899D6C
//     is 6 and [state+0x30] is set      -> the float at [state+0x140]
//     is 6 and [state+0x30] is clear    -> 0.0  from 0x00890968
//
// The last of those is not a branch of its own: 0.0 is loaded at 0x006C3876
// before anything is asked, and the three other answers replace it. The state
// pointer at 0x009196B4 is read before the questions too, and dereferenced
// only on the one path that needs it.
//
// The level handed over is `(high - low) * blend + low` with low and high read
// from 0x008F9460 and 0x008F9464 -- 0.2 and 1.0 as the image ships, but both
// live in writable data, so they are read and not written out as numbers.
//
// 0x006C37F0 is cdecl with one float, and it is reached with CodeAt: the
// original calls it by address. What it does with the level is a smoothing
// step: it carries the global at 0x00988544 towards it and turns the result
// into two counts, at 0x008F9478 and 0x008F9470, each spread over its own
// pair of bounds. Its answer is left in eax; the only caller of this
// function does not read it (0x006E75A6 pushes edi and calls straight on), so
// nothing is answered here.
//
// The only `fst` of the original is 0x006C38C6, the argument itself, and the
// whole expression above it is worked out at the register stack's width. The
// blend is never rounded: all four of its candidates are floats already, read
// whole out of memory.

namespace nfs::math {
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


// 0x006C37F0: one float on the stack, plain `ret`.
using StepFn = void(float level);

}  // namespace

// 0x006C37F0 -- the smoothing step. The level at 0x00988544 is carried toward
// the argument by the weight at 0x009018C0, `(1 - w) * level + w * x` at the
// register stack's width, and stored; the two counts at 0x008F9478 and
// 0x008F9470 are then spread over their bounds (0x008F947C..0x008F9480 and
// 0x008F9484..0x008F9488) by the stored, rounded level and truncated through
// the CRT. The original reads the level back from memory for both, so the
// rounding happens before either product.
void StepSmoothedLevel_6c37f0(float target) {
    const float smoothed = Narrow(
        (Wide(Global<const float>(NFS_AT(sharedUnitAndBaseInterface))) -
         Global<const float>(NFS_AT(data_009018C0))) *
            Global<const float>(NFS_AT(bss_00988544)) +
        Wide(Global<const float>(NFS_AT(data_009018C0))) * target);
    Global<float>(NFS_AT(bss_00988544)) = smoothed;

    const int firstLow = Global<const int>(NFS_AT(data_008F947C));
    const int firstSpan = Global<const int>(NFS_AT(data_008F9480)) - firstLow;
    Global<int>(NFS_AT(data_008F9478)) = ::nfs::math::IntegerConversion::ToInt32(
        static_cast<long double>(firstSpan) * smoothed + firstLow);

    const int secondLow = Global<const int>(NFS_AT(data_008F9484));
    const int secondSpan = Global<const int>(NFS_AT(data_008F9488)) - secondLow;
    Global<int>(NFS_AT(data_008F9470)) = ::nfs::math::IntegerConversion::ToInt32(
        static_cast<long double>(secondSpan) * smoothed + secondLow);
}

void SubmitBlendedLevel() {
    void* const state = NFS_OBJ(bss_00919650, .field_64);

    float blend = Global<const float>(NFS_AT(sharedFloatZero));  // 0.0
    if (Global<const unsigned char>(NFS_AT(bss_00982C70)) != 0) {
        blend = Global<const float>(NFS_AT(data_008F9B58));  // 0.2
    } else if (Global<const int>(NFS_AT(publishedGameFlow, __builtin_offsetof(::nfs::game::GameFlowManager, state))) != 6) {
        blend = Global<const float>(NFS_AT(rdata_00899D6C));  // 0.45
    } else if (At<int>(state, 0x30) != 0) {
        blend = At<float>(state, 0x140);
    }

    const float low = Global<const float>(NFS_AT(data_008F9460));
    const float level =
        Narrow((Wide(Global<const float>(NFS_AT(data_008F9464))) - low) * blend + low);
    ::nfs::Named<StepFn>(&::nfs::math::StepSmoothedLevel_6c37f0)(level);
}

}  // namespace nfs::math

NFS_BIND_CODE(0x006c37f0, nfs::math::StepSmoothedLevel_6c37f0);
NFS_DIAGNOSTIC_CODE(0x006c37f0, nfs::math::StepSmoothedLevel_6c37f0);
NFS_BIND_CODE(0x006c3870, nfs::math::SubmitBlendedLevel);
NFS_DIAGNOSTIC_CODE(0x006c3870, nfs::math::SubmitBlendedLevel);
