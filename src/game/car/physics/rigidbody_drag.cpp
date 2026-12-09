#include "game/math/calculation.h"
#include "game/math/native_transcendentals.h"
#if defined(__i386__)
#include "core/original_data/shared/early_shared_numeric_operands.h"
#endif
#include "game/car/physics/drag_force.h"
#include "game/car/physics/rigidbody_frame.h"

#include "game/car/physics/rigidbody.h"
#include "game/math/legacy/rawmath.h"
#if defined(__i386__)
#include "core/original_data/shared/objects.h"
#endif

namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));
using Half = unsigned short __attribute__((may_alias));
union Vector { Word words[3]; float values[3]; };
struct __attribute__((may_alias)) DragPolicy {
    unsigned char unknown_00[0x10];
    Word linearCoefficients[3];
    unsigned char unknown_1c[0x44];
    Word angularCoefficients[3];
};
static_assert(offsetof(DragPolicy, linearCoefficients) == 0x10);
static_assert(offsetof(DragPolicy, angularCoefficients) == 0x60);
using Place = void NFS_THISCALL(void*, float*, unsigned);
using Emit = void NFS_THISCALL(void*, const float*, unsigned);
using Apply = void NFS_THISCALL(void*, const float*);
template<class Fn> Fn* Slot(void* object, unsigned offset) {
    const void* const table = *static_cast<void* const volatile*>(object);
    return *reinterpret_cast<Fn* const volatile*>(
        static_cast<const unsigned char*>(table) + (offset / 4) * sizeof(void*));
}
float Four() {

#if defined(__i386__)
    return *reinterpret_cast<const volatile float*>(NFS_AT(earlySharedFloatFour));
#else
    return 4.0f;
#endif
}
math::Calculation Root(float value) {
    return Named<math::SquareRootRawFn>(&math::SquareRootRaw)(value);
}
}

void RigidBodyFrameCycle::ApplyDrag() {
    return math::WithPrecision([&]<class Real>() -> void {

    auto& body = static_cast<volatile RigidBody&>(body_);
    RigidBodyState* const record = *static_cast<RigidBodyState* volatile*>(body.state);
    const auto& state = static_cast<const volatile RigidBodyState&>(*record);
    const unsigned short flags = *reinterpret_cast<const volatile Half*>(&record->collisionFlags);
    if ((flags & 2u) != 0) return;
    void* const sink = &body_.motionTable;
    if ((flags & 0x800u) != 0) {
        volatile Vector point;
        const Word x = state.angularVelocity[0];
        const Word y = state.angularVelocity[1];
        const Word z = state.angularVelocity[2];
        point.words[1] = y;
        point.words[0] = x;
        Place* const place = Slot<Place>(sink, 0xa4);
        point.words[2] = z;
        place(sink, const_cast<float*>(point.values), 0);

        const Real firstZ = body.extents[2];
        const Real firstY = body.extents[1];
        volatile float square = firstY * firstY + firstZ * firstZ;
        const Real firstRoot = Root(square);
        const Real firstX = body.extents[0];
        volatile float areas[3];
        areas[0] = firstRoot * firstX * Four();

        const Real secondZ = body.extents[2];
        const Real secondX = body.extents[0];
        square = secondZ * secondZ + secondX * secondX;
        const Real secondRoot = Root(square);
        const Real secondY = body.extents[1];
        areas[1] = secondRoot * secondY * Four();

        const Real thirdY = body.extents[1];
        const Real thirdX = body.extents[0];
        square = thirdX * thirdX + thirdY * thirdY;
        const Real thirdRoot = Root(square);
        const Real thirdZ = body.extents[2];
        const auto* const policy = reinterpret_cast<const volatile DragPolicy*>(body.collisionPolicy);
        const Real thirdArea = thirdRoot * thirdZ * Four();
        const Word coefficientX = policy->angularCoefficients[0];
        areas[2] = thirdArea;
        Vector coefficients;
        coefficients.words[0] = coefficientX;
        coefficients.words[1] = policy->angularCoefficients[1];
        coefficients.words[2] = policy->angularCoefficients[2];
        Vector travel;
        travel.words[0] = point.words[0];
        travel.words[1] = point.words[1];
        travel.words[2] = point.words[2];
        float drag[3];
        reinterpret_cast<DragForce*>(drag)->Calculate(
            travel.values, coefficients.values, const_cast<const float*>(areas), 1.225f);
        Slot<Emit>(sink, 0xa0)(sink, drag, 0);
        Slot<Apply>(sink, 0x94)(sink, drag);
    }
    if ((state.collisionFlags & 0x20u) == 0) return;

    // x/y squares stay wide until scaling; z is first rounded to F32.
    const Real x = body.extents[0];
    const Real squareX = x * body.extents[0];
    const Word pointX = state.velocity[0];
    const Real y = body.extents[1];
    const Word pointY = state.velocity[1];
    const Real squareY = y * body.extents[1];
    const Word pointZ = state.velocity[2];
    const Real z = body.extents[2];
    volatile Vector point;
    point.words[1] = pointY;
    volatile float roundedZ = z * body.extents[2];
    point.words[0] = pointX;
    Place* const place = Slot<Place>(sink, 0xa4);
    point.words[2] = pointZ;
    volatile float areas[3];
    areas[0] = squareX * Four();
    areas[1] = squareY * Four();
    areas[2] = static_cast<Real>(roundedZ) * Four();
    place(sink, const_cast<float*>(point.values), 0);

    const Word firstArea = __builtin_bit_cast(Word, static_cast<float>(areas[0]));
    const auto* const policy = reinterpret_cast<const volatile DragPolicy*>(body.collisionPolicy);
    const Word secondArea = __builtin_bit_cast(Word, static_cast<float>(areas[1]));
    const Word thirdArea = __builtin_bit_cast(Word, static_cast<float>(areas[2]));
    Vector extents;
    extents.words[0] = firstArea;
    const Word coefficientX = policy->linearCoefficients[0];
    extents.words[1] = secondArea;
    const Word coefficientY = policy->linearCoefficients[1];
    Vector coefficients;
    coefficients.words[0] = coefficientX;
    const Word travelX = point.words[0];
    extents.words[2] = thirdArea;
    const Word coefficientZ = policy->linearCoefficients[2];
    coefficients.words[1] = coefficientY;
    const Word travelY = point.words[1];
    coefficients.words[2] = coefficientZ;
    const Word travelZ = point.words[2];
    Vector travel;
    travel.words[0] = travelX;
    travel.words[1] = travelY;
    travel.words[2] = travelZ;
    float drag[3];
    reinterpret_cast<DragForce*>(drag)->Calculate(
        travel.values, coefficients.values, extents.values, 1.225f);
    Slot<Emit>(sink, 0xa0)(sink, drag, 0);
    Slot<Apply>(sink, 0x8c)(sink, drag);

    });
}
}  // namespace nfs::car
