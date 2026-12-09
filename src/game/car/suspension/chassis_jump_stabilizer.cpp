#include "game/math/native_exponent.h"
#include "game/car/suspension/chassis_jump_stabilizer.h"
#include "game/car/suspension/chassis.h"
#include "game/car/suspension/chassis_state.h"
#include "game/car/suspension/chassis_response_graphs.h"
#include "game/math/scalar/interval.h"
#include "game/math/geometry/legacy_geometry.h"
#include "game/math/legacy/lengthof.h"
#include "game/math/vectors/vector_arithmetic.h"
#include "game/math/vectors/vector_operations.h"
#include "game/math/vectors/vector_products.h"
#include "game/math/vectors/vector_constants.h"
#include "game/math/transforms/transform.h"
#include <cstdint>
#include <bit>
#include <cmath>

namespace nfs::car {
namespace {
float LoadedFloat(float value) {
    // FLD32 quiets a signalling NaN even when the selected value is only
    // copied back with FST32. Native float-to-float copies do not.
    unsigned bits = std::bit_cast<unsigned>(value);
    if ((bits & 0x7fffffffu) > 0x7f800000u)
        bits |= 0x00400000u;
    return std::bit_cast<float>(bits);
}
template <class Fn> Fn* Slot(void* object, unsigned offset) {
    return *reinterpret_cast<Fn**>(*static_cast<std::uintptr_t*>(object) + offset);
}
int Selected(Chassis& chassis) {
#if defined(__i386__)
    using Fn = int NFS_THISCALL(void*);
    void* const wheels = &chassis.field_4c;
    return Slot<Fn>(wheels, 0x4c)(wheels);
#else
    void* const wheels = chassis.nativeWheelList;
    return (*static_cast<ChassisNativeWheelTable**>(wheels))->selected(wheels);
#endif
}
void Publish(Chassis& chassis, const float* force, const float* torque) {
    void* const owner = chassis.field_34;
#if defined(__i386__)
    using Body = void* NFS_THISCALL(void*);
    using Apply = void NFS_THISCALL(void*, const float*, const float*);
    void* const body = Slot<Body>(owner, 0x54)(owner);
    Slot<Apply>(body, 0x84)(body, force, torque);
#else
    void* const body = (*static_cast<ChassisNativeOwnerTable**>(owner))->body(owner);
    (*static_cast<ChassisNativeBodyTable**>(body))->applyPair(body, force, torque);
#endif
}
// PC24 rounds the significand after each operation without narrowing the
// x87 exponent before the original F32 stores (notably a tiny body amount).
template <class Real> struct Operations {
    using Value = math::Calculation;
    static Value Round(Value value) {
#if defined(__x86_64__)
        if constexpr (sizeof(Real) == sizeof(float)) {
            if (!std::isfinite(value) || value == 0)
                return value;
            if (std::fabs(value) >= 0x1p-126 && std::fabs(value) <= 0x1.fffffep127)
                return static_cast<float>(value);
            int exponent;
            const double fraction = ::nfs::math::NativeFrexp(value, &exponent);
            return ::nfs::math::NativeLdexp(double{static_cast<float>(fraction)}, exponent);
        }
#endif
        return value;
    }
    static Value Add(Value a, Value b) { return Round(a + b); }
    static Value Subtract(Value a, Value b) { return Round(a - b); }
    static Value Multiply(Value a, Value b) { return Round(a * b); }
};
template <class Real> math::Calculation DotZYX(const float* a, const float* b) {
    using Op = Operations<Real>;
    return Op::Add(Op::Add(Op::Multiply(a[2], b[2]), Op::Multiply(a[1], b[1])), Op::Multiply(a[0], b[0]));
}
template <class Real> void AddScaled(const float* axis, float amount, float* result) {
#if defined(__x86_64__)
    if constexpr (sizeof(Real) == sizeof(float)) {
        if (amount != 0 && std::fabs(amount) < 0x1p-100f) {
            // The product stays wide until its add to the previously rounded
            // component. A native subnormal product would round too early.
            using Op = Operations<Real>;
            for (unsigned i = 0; i < 3; ++i)
                result[i] = Op::Add(Op::Multiply(amount, axis[i]), result[i]);
            return;
        }
    }
#endif
    math::UMath_ScaleAdd(axis, amount, result, result);
}
} // namespace
void ChassisJumpStabilizer::Update(ChassisState& state) {
    if (pose == nullptr)
        return;
    const int mode = Selected(*chassis);
    const float* const source = pose->Axis();
    math::WithPrecision([&]<class Real>() {
        using Op = Operations<Real>;
        using Value = math::Calculation;
        float axis[4] = {source[0], source[1], source[2], source[3]};
        float down = -LoadedFloat(axis[3]);
        const float* const rows = reinterpret_cast<const float*>(state.matrix);
        float along = DotZYX<Real>(axis, rows + 4);
        float first[3], second[3];
        for (unsigned i = 0; i < 3; ++i)
            first[i] = second[i] = std::bit_cast<float>(math::vectorConstants.ReadZeroVectorBits(i));
        bool touched = false, published = false;
        if (mode == 0) {
            elapsed.value = Op::Add(state.step.value, elapsed.value);
            const Value selected =
                maximumDown.value > down ? Value(LoadedFloat(maximumDown.value)) : Value(down);
            maximumDown.value = selected;
            Value factor = 3.0f;
            if (elapsed.value > 1.0f && along > 0x1.eb851ep-1f && selected > 2.0f &&
                state.worldAxisX.value[1] < 0.0f && down < 6.0f) {
                const float room = Op::Subtract(1.0f, math::InverseLerp_401ae0(down, 0.0f, 6.0f));
                factor = Op::Multiply(math::InverseLerp_401ae0(state.speed.value, 0.0f, 20.0f), room);
                factor = Op::Add(Op::Multiply(factor, 10.0f), 3.0f);
            }
            // The original negates the product with FCHS before FADD. A
            // subtraction leaves a NaN product's sign unchanged instead.
            const volatile Value force = -Op::Multiply(factor, state.bodyAmount.value);
            second[1] = Op::Add(second[1], force);
            touched = true;
        } else {
            elapsed.bits = 0;
            maximumDown.bits = 0;
        }
        if (mode < 2 && rows[5] > 0x1.99999ap-1f && !pose->Blocked()) {
            const float weight = math::InverseLerp_401ae0(state.speed.value, 0.0f, 5.0f);
            const float span = math::LengthOf_410180(const_cast<const float*>(state.dampingAxisY.value));
            const float curve = Op::Multiply(
                math::InterpolateKeyedTable(ChassisResponseGraphs::JumpStabilizerGain(), span), weight);
            float work[3];
            math::Multiply3(const_cast<const float*>(state.dampingAxisY.value),
                            const_cast<const float*>(state.actuatorVector.value), work);
            math::Scale3(work, -curve, work);
            work[1] = 0.0f;
            math::TransformVector_401670(work, &state, work);
            first[0] = Op::Add(first[0], work[0]);
            first[1] = Op::Add(first[1], work[1]);
            first[2] = Op::Add(work[2], first[2]);
            touched = true;
        }
        if (mode == 0 && axis[1] > 0x1.ccccccp-1f && rows[5] > 0x1.99999ap-4f && along > 0x1.99999ap-1f &&
            down > 0x1.0c6f7ap-20f) {
            down = Op::Subtract(1.0f, math::InverseLerp_401ae0(down, 0.0f, 15.0f));
            along = math::InverseLerp_401ae0(state.speed.value, 0.0f, 5.0f);
            float work[3];
            math::Cross_5d3bc0(rows, axis, work);
            const Value inward = DotZYX<Real>(work, rows + 8);
            const float inwardRounded = inward;
            if (inward < Value(0x1.fae148p-1f)) {
                float side[3];
                math::Cross_5d3bc0(work, rows + 8, side);
                const float push =
                    Op::Multiply(Op::Multiply(Op::Multiply(Op::Multiply(Op::Subtract(inwardRounded, 1.0f),
                                                                        state.bodyAmount.value),
                                                           along),
                                              down),
                                 40.0f);
                AddScaled<Real>(side, push, first);
                touched = true;
            }
            math::Cross_5d3bc0(axis, rows + 8, work);
            const Value twisted = DotZYX<Real>(work, rows);
            const float twistedRounded = twisted;
            if (twisted < Value(0x1.fae148p-1f)) {
                float side[3];
                math::Cross_5d3bc0(work, rows, side);
                const float push =
                    Op::Multiply(Op::Multiply(Op::Multiply(Op::Multiply(Op::Subtract(twistedRounded, 1.0f),
                                                                        state.bodyAmount.value),
                                                           along),
                                              down),
                                 20.0f);
                AddScaled<Real>(side, push, first);
                published = true;
            }
        }
        if (published || touched)
            Publish(*chassis, second, first);
    });
}
} // namespace nfs::car
