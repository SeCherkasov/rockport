#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"
#include "core/original_data/shared/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::world {
}  // namespace nfs::world



// 0x0048A000, 2314 bytes. thiscall, `ret 0xC` -- the first body frame in
// ecx, then the second frame, the shared point and the number of passes.
// One caller, 0x0048C5D0 (math/bindingsettle.cpp), with 0x20 passes.
//
// The frames are the 0x114-byte records 0x00487160 builds (see
// math/contactimpulse.cpp for the fields): +0x98 the linear and +0xA4 the
// angular velocity, +0xC8 the pinned byte, +0xD0 the factor, and the two
// result vectors +0xD8 and +0xF0.
//
// Each pass takes the velocity of the point on both bodies (angular x arm
// plus linear), scales the difference by the pair's factor and, when that
// is not zero, spreads a share `pass / passes` of minus it over the first
// body and the opposite over the second, through 0x00486DA0. The first pass
// only publishes the difference and the whole push into +0xD8/+0xF0 of both
// frames. The sums of what the passes added are applied to the frames'
// velocities at the end. The answer is false only when no pass ran.
//
// Precision follows the original's x87 stack: the linear sums x and y of the
// first body, the x of the second, the differences y and z and the first
// push component stay wide between their `fstp`s.

namespace nfs::math {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

using Wide = long double;

// Every `fstp DWORD` of the original: the value leaves as a float.
inline float Round(Wide value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}

// Three words moved with integer moves, as the original does.
inline void Move3(void* destination, const void* source) {
    __builtin_memcpy(destination, source, 12);
}

// 0x00486E30: thiscall, `ret 0x8`; target minus the frame's point.
using OffsetTo_48a000Fn = void NFS_THISCALL(void* body, const void* target,
                                            float* out);
// 0x00486EC0: thiscall, `ret 0x8`; the inverse world tensor at the arm,
// sixteen floats (0x00486BD0 writes them).
using TensorAt_48a000Fn = void NFS_THISCALL(void* body, const float* arm,
                                            float* matrix);
// 0x00486DA0: thiscall, five stack words, `ret 0x14`; scaled = +0xD4 * a,
// crossed = (b x a) turned through the matrix.
using Spread_48a000Fn = void NFS_THISCALL(void* body, const float* a,
                                          const float* b,
                                          const float* matrix,
                                          float* scaled, float* crossed);
// 0x005C5E80: cdecl, bare `ret`, one float word; the root in st(0).
using Root_48a000Fn = long double(float value);

}  // namespace

bool NFS_THISCALL SolvePair_48a000(void* self, void* other,
                                   const void* point, int passes) {
    OffsetTo_48a000Fn* const offsetTo =
        ::nfs::CodeAt<OffsetTo_48a000Fn>(0x00486e30u);
    TensorAt_48a000Fn* const tensorAt =
        ::nfs::CodeAt<TensorAt_48a000Fn>(0x00486ec0u);
    Spread_48a000Fn* const spread =
        ::nfs::CodeAt<Spread_48a000Fn>(0x00486da0u);

    float armSelf[3] = {0.0f, 0.0f, 0.0f};   // E+0x94
    float armOther[3] = {0.0f, 0.0f, 0.0f};  // E+0x58
    float matrixSelf[16];                    // E+0x1A8
    float matrixOther[16];                   // E+0x1E8

    // 0x0048A015..0x0048A07C.
    const unsigned char pinnedSelf = At<unsigned char>(self, 0xc8u);
    unsigned char onlySelf =
        (pinnedSelf != 0 && At<unsigned char>(other, 0xc8u) != 0)
            ? 0
            : pinnedSelf;
    unsigned char onlyOther =
        (pinnedSelf != 0 && At<unsigned char>(other, 0xc8u) != 0)
            ? 0
            : At<unsigned char>(other, 0xc8u);
    if (onlySelf != 0 && onlyOther != 0) {
        onlySelf = 0;
        onlyOther = 0;
    }

    offsetTo(self, point, armSelf);
    tensorAt(self, armSelf, matrixSelf);
    offsetTo(other, point, armOther);
    tensorAt(other, armOther, matrixOther);

    float* const linearSelfField = &At<float>(self, 0x98u);
    float* const angularSelfField = &At<float>(self, 0xa4u);
    float* const linearOtherField = &At<float>(other, 0x98u);
    float* const angularOtherField = &At<float>(other, 0xa4u);

    float angularSelf[3];  // E+0x28
    float linearSelf[3];   // E+0x4C
    float angularOther[3];  // E+0x34
    float linearOther[3];   // E+0x70
    Move3(angularSelf, angularSelfField);
    Move3(linearSelf, linearSelfField);
    Move3(angularOther, angularOtherField);
    Move3(linearOther, linearOtherField);

    // 0x0048A146..0x0048A18C.
    float factor;
    if (onlySelf != 0) {
        factor = At<float>(other, 0xd0u);
    } else if (onlyOther != 0) {
        factor = At<float>(self, 0xd0u);
    } else {
        const Wide a = At<float>(self, 0xd0u);
        const Wide b = At<float>(other, 0xd0u);
        factor = Round(a * b / (a + b));
    }

    float linearSumSelf[3] = {0.0f, 0.0f, 0.0f};    // E+0x88
    float linearSumOther[3] = {0.0f, 0.0f, 0.0f};   // E+0x7C
    float angularSumSelf[3] = {0.0f, 0.0f, 0.0f};   // E+0xA0
    float angularSumOther[3] = {0.0f, 0.0f, 0.0f};  // E+0x40
    int pass = 0;
    if (passes <= 0) {
        return false;
    }

    do {
        // 0x0048A1F0..0x0048A298: the point on the first body.
        const float crossSelf0 = Round(Wide(armSelf[2]) * angularSelf[1] -
                                       Wide(armSelf[1]) * angularSelf[2]);
        const float crossSelf1 = Round(Wide(angularSelf[2]) * armSelf[0] -
                                       Wide(armSelf[2]) * angularSelf[0]);
        const float crossSelf2 = Round(Wide(armSelf[1]) * angularSelf[0] -
                                       Wide(angularSelf[1]) * armSelf[0]);
        const Wide pointSelf0 = Wide(crossSelf0) + linearSelf[0];
        const Wide pointSelf1 = Wide(crossSelf1) + linearSelf[1];
        const float pointSelf2 = Round(Wide(crossSelf2) + linearSelf[2]);

        // 0x0048A29F..0x0048A33C: the point on the second body.
        const float crossOther0 = Round(Wide(armOther[2]) * angularOther[1] -
                                        Wide(armOther[1]) * angularOther[2]);
        const float crossOther1 = Round(Wide(angularOther[2]) * armOther[0] -
                                        Wide(armOther[2]) * angularOther[0]);
        const float crossOther2 = Round(Wide(armOther[1]) * angularOther[0] -
                                        Wide(angularOther[1]) * armOther[0]);
        const Wide pointOther0 = Wide(crossOther0) + linearOther[0];
        const float pointOther1 = Round(Wide(crossOther1) + linearOther[1]);
        const float pointOther2 = Round(Wide(crossOther2) + linearOther[2]);

        // 0x0048A343..0x0048A39C: `fsubrp st(2),st` (DE E2) is first minus
        // second.
        const float delta0 = Round(pointSelf0 - pointOther0);
        const Wide wideDelta1 = pointSelf1 - pointOther1;
        const float delta1 = Round(wideDelta1);
        const Wide wideDelta2 = Wide(pointSelf2) - pointOther2;
        const float delta2 = Round(wideDelta2);
        const float scaled0 = Round(Wide(delta0) * factor);
        const float scaled1 = Round(wideDelta1 * factor);
        const float scaled2 = Round(wideDelta2 * factor);

        // 0x0048A3A0..0x0048A3D4: mask 0x44 with `jnp` leaves only on
        // "equal".
        const float squared = Round(Wide(scaled0) * scaled0 +
                                    Wide(scaled2) * scaled2 +
                                    Wide(scaled1) * scaled1);
        const Wide length =
            ::nfs::Named<::nfs::math::SquareRootRawFn>(&::nfs::math::SquareRootRaw)(squared);
        if (Wide(Constant(NFS_AT(sharedFloatZero))) == length) {
            break;
        }

        // 0x0048A3DA..0x0048A41D: minus the scaled difference (-1.0 at
        // 0x00890DA8); the first component stays on the stack.
        const Wide minus = Constant(NFS_AT(earlySharedFloatNegativeOne));
        const Wide widePush0 = Wide(scaled0) * minus;
        const float push1 = Round(Wide(scaled1) * minus);  // E+0xEC
        const float push2 = Round(Wide(scaled2) * minus);  // E+0xF0
        float push[3];                                     // E+0x1C
        push[0] = Round(widePush0);
        push[1] = push1;
        push[2] = push2;

        if (pass == 0) {
            // 0x0048A427..0x0048A58C.
            At<float>(self, 0xf0u) = push[0];
            At<float>(self, 0xf4u) = push[1];
            At<float>(self, 0xf8u) = push[2];
            At<float>(self, 0xd8u) = delta0;
            At<float>(self, 0xdcu) = delta1;
            At<float>(self, 0xe0u) = delta2;
            const float back0 = Round(widePush0 * minus);
            const float back1 = Round(Wide(push1) * minus);
            const float back2 = Round(Wide(push2) * minus);
            At<float>(other, 0xf0u) = back0;
            At<float>(other, 0xf4u) = back1;
            At<float>(other, 0xf8u) = back2;
            const float turned0 = Round(Wide(delta0) * minus);
            const float turned1 = Round(Wide(delta1) * minus);
            const float turned2 = Round(Wide(delta2) * minus);
            At<float>(other, 0xd8u) = turned0;
            At<float>(other, 0xdcu) = turned1;
            At<float>(other, 0xe0u) = turned2;
        } else {
            // 0x0048A591..0x0048A5C4: `fild`/`fidiv` -- the share of this
            // pass.
            const Wide share = Wide(pass) / passes;
            push[0] = Round(widePush0 * share);
            push[1] = Round(Wide(push1) * share);
            push[2] = Round(Wide(push2) * share);

            if (onlySelf == 0) {
                // 0x0048A5CC..0x0048A6F3.
                float scaled[3] = {0.0f, 0.0f, 0.0f};   // E+0xB8
                float crossed[3] = {0.0f, 0.0f, 0.0f};  // E+0xD0
                spread(self, push, armSelf, matrixSelf, scaled, crossed);
                linearSelf[0] = Round(Wide(scaled[0]) + linearSelf[0]);
                linearSelf[1] = Round(Wide(scaled[1]) + linearSelf[1]);
                linearSelf[2] = Round(Wide(scaled[2]) + linearSelf[2]);
                angularSelf[0] = Round(Wide(crossed[0]) + angularSelf[0]);
                angularSelf[1] = Round(Wide(crossed[1]) + angularSelf[1]);
                angularSelf[2] = Round(Wide(crossed[2]) + angularSelf[2]);
                linearSumSelf[0] = Round(Wide(linearSumSelf[0]) + scaled[0]);
                linearSumSelf[1] = Round(Wide(linearSumSelf[1]) + scaled[1]);
                linearSumSelf[2] = Round(Wide(linearSumSelf[2]) + scaled[2]);
                angularSumSelf[0] =
                    Round(Wide(angularSumSelf[0]) + crossed[0]);
                angularSumSelf[1] =
                    Round(Wide(angularSumSelf[1]) + crossed[1]);
                angularSumSelf[2] =
                    Round(Wide(angularSumSelf[2]) + crossed[2]);
            }

            if (onlyOther == 0) {
                // 0x0048A704..0x0048A831: the opposite push.
                push[0] = Round(-Wide(push[0]));
                push[1] = Round(-Wide(push[1]));
                push[2] = Round(-Wide(push[2]));
                float scaled[3] = {0.0f, 0.0f, 0.0f};   // E+0xC4
                float crossed[3] = {0.0f, 0.0f, 0.0f};  // E+0xAC
                spread(other, push, armOther, matrixOther, scaled, crossed);
                linearOther[0] = Round(Wide(scaled[0]) + linearOther[0]);
                linearOther[1] = Round(Wide(scaled[1]) + linearOther[1]);
                linearOther[2] = Round(Wide(scaled[2]) + linearOther[2]);
                angularOther[0] = Round(Wide(crossed[0]) + angularOther[0]);
                angularOther[1] = Round(Wide(crossed[1]) + angularOther[1]);
                angularOther[2] = Round(Wide(crossed[2]) + angularOther[2]);
                linearSumOther[0] =
                    Round(Wide(linearSumOther[0]) + scaled[0]);
                linearSumOther[1] =
                    Round(Wide(linearSumOther[1]) + scaled[1]);
                linearSumOther[2] =
                    Round(Wide(linearSumOther[2]) + scaled[2]);
                angularSumOther[0] =
                    Round(Wide(angularSumOther[0]) + crossed[0]);
                angularSumOther[1] =
                    Round(Wide(angularSumOther[1]) + crossed[1]);
                angularSumOther[2] =
                    Round(Wide(angularSumOther[2]) + crossed[2]);
            }
        }
        ++pass;
    } while (pass < passes);

    // 0x0048A84D..0x0048A907.
    if (pass == 0) {
        return false;
    }
    linearSelfField[0] = Round(Wide(linearSumSelf[0]) + linearSelfField[0]);
    linearSelfField[1] = Round(Wide(linearSumSelf[1]) + linearSelfField[1]);
    linearSelfField[2] = Round(Wide(linearSumSelf[2]) + linearSelfField[2]);
    angularSelfField[0] =
        Round(Wide(angularSumSelf[0]) + angularSelfField[0]);
    angularSelfField[1] =
        Round(Wide(angularSumSelf[1]) + angularSelfField[1]);
    angularSelfField[2] =
        Round(Wide(angularSumSelf[2]) + angularSelfField[2]);
    linearOtherField[0] =
        Round(Wide(linearSumOther[0]) + linearOtherField[0]);
    linearOtherField[1] =
        Round(Wide(linearSumOther[1]) + linearOtherField[1]);
    linearOtherField[2] =
        Round(Wide(linearSumOther[2]) + linearOtherField[2]);
    angularOtherField[0] =
        Round(Wide(angularSumOther[0]) + angularOtherField[0]);
    angularOtherField[1] =
        Round(Wide(angularSumOther[1]) + angularOtherField[1]);
    angularOtherField[2] =
        Round(Wide(angularSumOther[2]) + angularOtherField[2]);
    return true;
}

}  // namespace nfs::math

NFS_BIND_CODE(0x0048a000, nfs::math::SolvePair_48a000);
NFS_DIAGNOSTIC_CODE(0x0048a000, nfs::math::SolvePair_48a000);
