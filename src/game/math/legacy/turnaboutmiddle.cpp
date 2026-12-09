#if defined(__x86_64__)
#include "game/math/calculation.h"
#include "game/math/native_transcendentals.h"
#include "game/math/scalar/turn_units.h"
#include <cstring>
namespace nfs::math {
void TurnAboutMiddle(float turns, const void* source, void* result) {
    return WithPrecision([&]<class Real>() -> void {
        const auto* in = static_cast<const float*>(source);
        auto* out = static_cast<float*>(result);
        const Real angle = static_cast<Real>(turns) * static_cast<Real>(turnUnits.radiansPerTurn);
        volatile float cosineSlot = static_cast<float>(::nfs::Cosine(angle));
        // FSIN ignores PC; its first multiply rounds, rather than its result.
        const Calculation sine = ::nfs::Sine(angle);
        const Real cosine = cosineSlot;
        const Real cz = cosine * static_cast<Real>(in[2]);
        const Real sx = static_cast<Real>(sine * in[0]);
        const Real z = cz + sx;
        const Real cx = cosine * static_cast<Real>(in[0]);
        const Real sz = static_cast<Real>(sine * in[2]);
        const Real x = cx - sz;
        out[0] = static_cast<float>(x);
        out[2] = static_cast<float>(z);
        // 0x004050A0 reads Y after the floating-point stores, as a raw word.
        std::memmove(out + 1, in + 1, sizeof(float));
    });
}
}
#else
#include "game/math/scalar/turn_units.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/x87.h"
#include "core/original_data/shared/objects.h"

// TurnAboutMiddle, zAI.obj.

namespace nfs::math {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) + offset);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

}  // namespace

// 0x004050A0. The vector turned about its middle axis by a whole turn's worth
// of angle: ds:0x00890510 holds two pi. The cosine goes out to a slot and
// comes back narrowed, the sine stays wide, and the middle component crosses
// as a word once both other cells are published.
__attribute__((naked)) void TurnAboutMiddle(float turns, const void* source, void* result) {
    asm volatile(
        "flds 4(%esp)\n\t"
        "movl 8(%esp), %eax\n\t"
        "fmuls nfs_math_turn_units\n\t"
        "movl 12(%esp), %ecx\n\t"
        "fld %st(0)\n\t"
        "fcos\n\t"
        "fstps 4(%esp)\n\t"
        "fsin\n\t"
        "flds 4(%esp)\n\t"
        "fmuls 8(%eax)\n\t"
        "fld %st(1)\n\t"
        "fmuls (%eax)\n\t"
        "faddp %st, %st(1)\n\t"
        "flds 4(%esp)\n\t"
        "fmuls (%eax)\n\t"
        "fxch %st(2)\n\t"
        "fmuls 8(%eax)\n\t"
        "fsubrp %st, %st(2)\n\t"
        "fxch %st(1)\n\t"
        "fstps (%ecx)\n\t"
        "fstps 8(%ecx)\n\t"
        "movl 4(%eax), %eax\n\t"
        "movl %eax, 4(%ecx)\n\t"
        "ret");
}

}  // namespace nfs::math

NFS_BIND_CODE(0x004050a0, nfs::math::TurnAboutMiddle);
NFS_DIAGNOSTIC_CODE(0x004050a0, nfs::math::TurnAboutMiddle);

#endif
