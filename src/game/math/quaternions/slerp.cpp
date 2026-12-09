#include "game/math/calculation.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/scalar/sine.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
float* NFS_THISCALL PublishQuaternionProduct(const void* self, float* result, const float* other);
float* Scale4Loose(float* result, const float* source, float scale);
int ArcSine_45dd10(float sine);
void NormaliseQuaternionInPlace(float* quaternion);
}  // namespace nfs::math



namespace nfs::math {
namespace {

// The four constants the body reaches for, written out as their exact bit
// patterns rather than as decimals: every one of them is the float the
// original loads, and nothing rounds on the way in.
constexpr float kZero = 0.0f;             // 0x00890968
constexpr float kOne = 1.0f;              // 0x0089096C
constexpr float kNearlyOne = 0x1.ff7ceep-1f;   // 0x008A2D18, 0.999
constexpr float kRadiansPerUnit = 0x1.921fb6p-14f;  // 0x008941F4, pi/0x8000

// One `fstp` of the original into four bytes. Naming the type is not enough at
// -O3 -- GCC drops the conversion often enough that half of the arc path came
// back a few bits wide; the volatile slot is what makes the store happen.
inline float Narrow(Calculation value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}

}  // namespace

// 0x0045DD10 -- arc sine of a value in [-1,1], answered as a binary angle in
// eax where 0x4000 is a right angle. Cdecl, bare `ret`, one float argument.
using ArcSineFn = int(float value);

// 0x0045DBD0 -- sine of an angle in radians. Cdecl (it ends in a tail jump to
// 0x0045DB30 and the caller's own stack accounting proves nothing is popped),
// answer on the register stack.
using SineFn = decltype(::nfs::math::SineOfRadians);

// 0x005AD1B0 -- four floats times one. Cdecl, bare `ret`; the destination is
// the first argument and comes back in eax.
using ScaleFn = float*(float* out, const float* value, float scale);

// 0x005B3A70 -- bring four floats to unit length in place, or leave the
// identity 0,0,0,1 behind when they are shorter than 1e-5. Cdecl, bare `ret`.
using NormalizeFn = void(float* value);

// 0x005AD0F0 -- quaternion product. This in ecx, the destination and the right
// operand on the stack, `ret 8`; the destination comes back in eax.
using QuatMulFn = float* NFS_THISCALL(const float* self, float* out,
                                      const float* other);

// 0x005B54D0. Cdecl, five stack words, bare RET. The caller5B9D10
// discards the arguments and does not read EAX. The numeric blocks keep the
// original x87 order and DWORD stores; raw vector copies use MOV.
//
// Dot is summed x,z,w,y and stays wide across its FCOM/FST/status-word gate.
// A negative dot flips only the local far copy. The linear path rereads the
// caller's unflipped far vector before normalising its blend.
//
// Original uses its first two incoming argument slots as scratch: dot/units/
// ahead overwrite the far pointer word, angle/behind overwrite the near
// pointer word. Their original pointer values remain live separately.
// Three Sine responses are each consumed by a single immediate FSTP. All
// local FP is drained before calls, including the one reciprocal shared by
// the four final arc products. The frame's vector neighbours stay together,
// and the final copy reads the pointer returned by QuatMul, in raw words.

void SlerpThenTurn_5b54d0(const float* from, const float* to, float mix,
                          const float* turn, float* out) {
    return ::nfs::math::WithPrecision([&]<class Real>() {
        // Keep the original x,z,w,y sum and the unrounded branch test.
        Real dot = ((Real(to[0]) * from[0] +
                             Real(to[2]) * from[2]) +
                            Real(to[3]) * from[3]) +
                           Real(to[1]) * from[1];
        float far[4] = {to[0], to[1], to[2], to[3]};
        if (dot < kZero) {
            dot = -dot;
            for (float& component : far) component = -component;
        }
        const float roundedDot = Narrow(dot);
        float blend[4];
        if (dot < kNearlyOne) {
            const int arc = ::nfs::math::ArcSine_45dd10(roundedDot);
            const unsigned units = (0x4000u - static_cast<unsigned>(arc)) & 0xffffu;
            const float angle = Narrow(Real(units) * kRadiansPerUnit);
            const float whole = Narrow(::nfs::math::SineOfRadians(angle));
            const float ahead = Narrow(::nfs::math::SineOfRadians(
                Narrow(Real(angle) * mix)));
            const float behind = Narrow(::nfs::math::SineOfRadians(
                Narrow((Real(kOne) - mix) * angle)));
            float near[4];
            ::nfs::math::Scale4Loose(near, from, behind);
            const Real inverse = Real(kOne) / whole;
            for (unsigned i = 0; i != 4; ++i) {
                const float weighted = Narrow(Real(ahead) * far[i]);
                const float sum = Narrow(Real(weighted) + near[i]);
                blend[i] = Narrow(Real(sum) * inverse);
            }
        } else {
            // This branch intentionally rereads the unflipped far input.
            for (unsigned i = 0; i != 4; ++i) {
                const float difference = Narrow(Real(to[i]) - from[i]);
                const float weighted = Narrow(Real(difference) * mix);
                blend[i] = Narrow(Real(weighted) + from[i]);
            }
            ::nfs::math::NormaliseQuaternionInPlace(blend);
        }
        float turned[4];
        const float* answer = ::nfs::math::PublishQuaternionProduct(blend, turned, turn);
        for (unsigned i = 0; i != 4; ++i) out[i] = answer[i];
        });
}

}  // namespace nfs::math

#if defined(__i386__)
NFS_BIND_CODE(0x005b54d0, nfs::math::SlerpThenTurn_5b54d0);
NFS_DIAGNOSTIC_CODE(0x005b54d0, nfs::math::SlerpThenTurn_5b54d0);

#endif
