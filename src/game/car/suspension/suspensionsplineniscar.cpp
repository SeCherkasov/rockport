#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/car/suspension/suspensionspline.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
}  // namespace nfs::math



// SuspensionSpline_NISCarTweaks, zPhysicsBehaviors.obj.

namespace nfs::car {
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

// 0x0045DBF0, the cosine of a sixteen-bit packed angle. The original pushes a
// whole dword and the callee reads the low word of it, so the argument is
// written as an int here: that is the push the original makes.
using CosineFn = float(int);

}  // namespace

// ---------------------------------------------------------------------------
// 0x00690EA0. One step of three envelope channels of an object whose fields
// run from +0x148 to +0x17C. It is slot 98 of the table at 0x008ABCE0, takes
// the step in seconds as its only stack argument and answers nothing that any
// path leaves in eax on purpose.
//
// The first two channels are the same four fields twice over:
//
//   +0x148 / +0x158  length; zero means the channel is off
//   +0x14C / +0x15C  output
//   +0x150 / +0x160  amplitude
//   +0x154 / +0x164  time spent
//
// and the same shape: a triangle that rises to half the length and falls back,
// scaled by the amplitude, with the channel cleared the moment the time runs
// past the length.
//
// The third channel is an oscillator, and has two fields more:
//
//   +0x168 length, +0x16C period, +0x170 ramp length,
//   +0x174 output, +0x178 amplitude, +0x17C time spent
//
// Its output is the cosine of the phase inside the current period, scaled by
// the amplitude and by a ramp that fades the whole thing in over the first
// few periods and back out over the last few. The three counts it needs --
// how many periods the channel lasts, how many have gone by, how many the
// ramp covers -- are all `_ftol` of a product, that is, truncated towards
// zero; the ramp count has 0.99 added before the truncation, so a ramp of a
// fraction of a period still counts as one.
//
// The phase reaches the cosine the long way round: the original multiplies it
// by 23592960, which is 360*65536, truncates, and divides by 360. The divide
// is the constant-magic sequence for 360 and is written as one here. What
// comes out is a sixteen-bit packed angle, the unit 0x0045DBF0 takes.
//
// The channel is cleared through ::nfs::StoreWord: the same four bytes are
// read as floats above, and an `unsigned` lvalue over them is two types at one
// address, which -O3 is allowed not to notice.
void NFS_THISCALL SuspensionSpline_NISCarTweaks(void* self, float step) {
    auto* const obj = static_cast<::nfs::car::SuspensionSpline*>(self);
    // The equality against zero is `fucompp` plus a parity test, and it skips
    // the channel only when the two ARE equal: a length that is a NaN falls
    // through into the body, exactly as `!=` does here.
    if (obj->field_148 != 0.0f) {
        const float spent = step + obj->field_154;
        obj->field_154 = spent;

        if (spent < obj->field_148) {
            const float half = obj->field_148 * 0.5f;
            const float rise = spent * 0.5f;
            obj->field_14c =
                ((spent <= half) ? rise : half - rise) / half *
                obj->field_150;
        } else {
            ::nfs::StoreWord(self, 0x14cu, 0u);
            ::nfs::StoreWord(self, 0x148u, 0u);
        }
    }

    if (obj->field_158 != 0.0f) {
        const float spent = step + obj->field_164;
        obj->field_164 = spent;

        if (spent < obj->field_158) {
            const float half = obj->field_158 * 0.5f;
            const float rise = spent * 0.5f;
            obj->field_15c =
                ((spent <= half) ? rise : half - rise) / half *
                obj->field_160;
        } else {
            ::nfs::StoreWord(self, 0x15cu, 0u);
            ::nfs::StoreWord(self, 0x158u, 0u);
        }
    }

    if (obj->field_168 == 0.0f) {
        return;
    }
    if (obj->field_16c == 0.0f) {
        return;
    }

    const float spent = step + obj->field_17c;
    obj->field_17c = spent;

    if (!(spent < obj->field_168)) {
        ::nfs::StoreWord(self, 0x174u, 0u);
        ::nfs::StoreWord(self, 0x178u, 0u);
        ::nfs::StoreWord(self, 0x170u, 0u);
        ::nfs::StoreWord(self, 0x168u, 0u);
        return;
    }

    const float inverse = 1.0f / obj->field_16c;
    const float periods =
        static_cast<float>(static_cast<int>(inverse * obj->field_168));
    const float gone = static_cast<float>(static_cast<int>(spent * inverse));
    const float ramped = static_cast<float>(
        static_cast<int>(inverse * obj->field_170 + 0.99f));

    const float inside = spent - gone * obj->field_16c;

    float ramp = 1.0f;
    if (ramped > 0.0f) {
        if (gone < ramped) {
            ramp = gone / ramped;
        } else if (periods - ramped < gone) {
            ramp = (periods - gone) / ramped;
        }
    }

    const int packed = static_cast<int>(inverse * inside * 23592960.0f) / 360;
    obj->field_174 = ::nfs::CodeAt<CosineFn>(0x0045dbf0u)(packed) *
                              obj->field_178 * ramp;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00690ea0, nfs::car::SuspensionSpline_NISCarTweaks);
NFS_DIAGNOSTIC_CODE(0x00690ea0, nfs::car::SuspensionSpline_NISCarTweaks);
