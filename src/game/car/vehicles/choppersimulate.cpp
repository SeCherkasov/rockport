#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/car/vehicles/helicopter_acceleration_tuning.h"
#include "core/field.h"
#include "game/math/vectors/vector_constants.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"
#include "game/car/vehicles/simplechopper.h"
#include "game/car/physics/body_vector_words.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void* DefaultValuePtr(unsigned);
void* NFS_THISCALL GetValuePtr(void* owner, unsigned key, int index);
}  // namespace nfs::attrib
namespace nfs::math {
void NFS_THISCALL TiltTwoAxesFromSines_6a2030(void* self, float* motion, void* answer);
void TransformVector_401670(const void* vector, const void* matrix, void* out);
}  // namespace nfs::math



// SimpleChopper::OnTaskSimulate (zPhysicsBehaviors.obj), slot 6 of
// vtable_008AB890: moves the helicopter toward its desired velocity and
// turns it toward its desired facing. Its pitch-and-roll helper is
// 0x006A2030 (math/tiltedaxes.cpp).

namespace nfs::car {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(base) +
                                       offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

inline unsigned Word(unsigned address) {
    return *reinterpret_cast<const unsigned*>(address);
}

inline long double Wide(float value) { return value; }

}  // namespace

// Rigid body slots, thiscall; each takes its own stack words off.
using MoveBy6a2430Fn = void NFS_THISCALL(void* body, float delta);
using MoveTo6a2430Fn = void NFS_THISCALL(void* body, unsigned bits);
using Vector6a2430Fn = const float* NFS_THISCALL(void* body, float* out);
using Matrix6a2430Fn = const void* NFS_THISCALL(void* self);
using Number6a2430Fn = long double NFS_THISCALL(void* body);
using Velocity6a2430Fn = const float* NFS_THISCALL(void* body);
using Push6a2430Fn = void NFS_THISCALL(void* body, const float* triple);
using Attributes6a2430Fn = void* NFS_THISCALL(void* owner);
// 0x00401670 -- UMath::Rotate (vector, matrix, out), cdecl, bare `ret`.
using Rotate6a2430Fn = void(const void* vector, const void* matrix,
                            void* out);
// 0x005C5E80 -- the root of a float, wide answer, cdecl.
using Root6a2430Fn = long double(float value);
// 0x0068A6D0 -- Attrib::Gen::pvehicle from a collection, `ret 0x4`.
using Vehicle6a2430Fn = void* NFS_THISCALL(void* self, void* collection);
// 0x00454810 -- Attrib::Instance::GetAttributePointer, `ret 0x8`.
using Value6a2430Fn = void* NFS_THISCALL(void* handle, unsigned key,
                                         int index);
// 0x006269B0 -- Attrib::DefaultDataArea, cdecl.
using Default6a2430Fn = void*(unsigned size);
// 0x004075A0 -- Attrib::Gen::rigidbodyspecs from a reference, `ret 0xC`.
using Specs6a2430Fn = void* NFS_THISCALL(void* self, void* ref,
                                         unsigned unknown_0c,
                                         void* unknown_00);
// 0x0045A430 -- Attrib::Instance::~Instance, thiscall.
// 0x006A2030 -- SetTorqueToMatchPitchAndRoll, thiscall, `ret 0x8`.
using Tilt6a2430Fn = void NFS_THISCALL(void* self, float* motion,
                                       void* answer);
// 0x0040FE20 -- normalise a triple (source, destination), cdecl.
using Normalise6a2430Fn = float*(const float* source, float* destination);

// 0x006A2430, 1391 bytes. SimpleChopper::OnTaskSimulate. thiscall, one
// stack word (dT), `ret 0x4`. The C++ EH frame guards the two attribute
// instances only; no exception is thrown here.
//
// The chopper keeps the owner at +0x34, the last body offset at +0x54,
// the angular velocity at +0x60, the desired velocity at +0x78, the
// previous velocity at +0x84, the desired facing at +0x90, the specs at
// +0xA4 (maximum speed at +0x44), the max-decel flag at +0xC4, the rigid
// body at +0xC8 and its complex at +0xCC.
void NFS_THISCALL OnTaskSimulate_6a2430(void* self, float dT) {
    auto* const chopper = static_cast<SimpleChopper*>(self);
    void* body = chopper->field_c8;

    // 0x006A244B..0x006A2503: take the last body offset out, rotate the
    // new one (0, -dimension y, 0) by the complex's matrix, put it back.
    Slot<MoveBy6a2430Fn>(body, 0x78)(body, -At<float>(self, 0x54));
    body = chopper->field_c8;
    Slot<MoveBy6a2430Fn>(body, 0x7c)(body, -At<float>(self, 0x58));
    body = chopper->field_c8;
    Slot<MoveBy6a2430Fn>(body, 0x80)(body, -At<float>(self, 0x5c));
    body = chopper->field_c8;
    float dimension[3];
    float down[3];
    down[0] = 0.0f;
    down[1] = -Slot<Vector6a2430Fn>(body, 0x48)(body, dimension)[1];
    down[2] = 0.0f;
    void* const complex = chopper->field_cc;
    const void* const matrix = Slot<Matrix6a2430Fn>(complex, 0xa4)(complex);
    ::nfs::Named<Rotate6a2430Fn>(&::nfs::math::TransformVector_401670)(down, matrix,
                                        &At<unsigned char>(self, 0x54));
    body = chopper->field_c8;
    Slot<MoveTo6a2430Fn>(body, 0x78)(body, At<unsigned>(self, 0x54));
    body = chopper->field_c8;
    Slot<MoveTo6a2430Fn>(body, 0x7c)(body, At<unsigned>(self, 0x58));
    body = chopper->field_c8;
    Slot<MoveTo6a2430Fn>(body, 0x80)(body, At<unsigned>(self, 0x5c));

    // 0x006A2503..0x006A256C: cap the desired speed at the maximum.
    {
        const long double x = At<float>(self, 0x78);
        const long double y = At<float>(self, 0x7c);
        const long double z = At<float>(self, 0x80);
        const float squared = static_cast<float>(x * x + y * y + z * z);
        const long double length =
            ::nfs::Named<::nfs::math::SquareRootRawFn>(&::nfs::math::SquareRootRaw)(squared);
        const long double most = At<float>(chopper->field_a4, 0x44);
        if (length > most) {
            const long double scale = most / length;
            At<float>(self, 0x78) =
                static_cast<float>(scale * At<float>(self, 0x78));
            At<float>(self, 0x7c) =
                static_cast<float>(scale * At<float>(self, 0x7c));
            At<float>(self, 0x80) =
                static_cast<float>(scale * At<float>(self, 0x80));
        }
    }

    // 0x006A256E..0x006A25AF: the most acceleration, from the speed.
    body = chopper->field_c8;
    const long double reach =
        Slot<Number6a2430Fn>(body, 0x2c)(body) * Constant(NFS_AT(rdata_008AAE44)) +
        Constant(::nfs::car::HelicopterAccelerationBaseAddress());
    float most[1];
    most[0] = static_cast<float>(reach);
    if (reach > Wide(Constant(::nfs::car::HelicopterAccelerationMaximumAddress()))) {
        ::nfs::StoreWord<unsigned>(most, 0, Word(::nfs::car::HelicopterAccelerationMaximumAddress()));
    }
    if (chopper->field_c4 != 0u) {
        ::nfs::StoreWord<unsigned>(most, 0, Word(::nfs::car::HelicopterAccelerationMaximumAddress()));
    }

    // 0x006A25B3..0x006A268B: the change of velocity, scaled down to the
    // most acceleration when its length (times 0x008F8DD4) exceeds 1.
    body = chopper->field_c8;
    const float* velocity = Slot<Velocity6a2430Fn>(body, 0x24)(body);
    const float dx = static_cast<float>(Wide(At<float>(self, 0x78)) -
                                        velocity[0]);
    const float dy = static_cast<float>(Wide(At<float>(self, 0x7c)) -
                                        velocity[1]);
    const float dz = static_cast<float>(Wide(At<float>(self, 0x80)) -
                                        velocity[2]);
    const float dsquared = static_cast<float>(
        Wide(dy) * dy + Wide(dz) * dz + Wide(dx) * dx);
    const long double ratio =
        ::nfs::Named<::nfs::math::SquareRootRawFn>(&::nfs::math::SquareRootRaw)(dsquared) * Constant(::nfs::car::HelicopterVelocityErrorGainAddress());
    volatile float accelSlot = static_cast<float>(ratio);
    float accel[3];
    if (ratio > Wide(Constant(NFS_AT(sharedUnitAndBaseInterface))) &&
        (accelSlot > most[0] || chopper->field_c4 != 0u)) {
        const long double scale = Wide(most[0]) / accelSlot;
        accel[0] = static_cast<float>(Wide(dx) * scale);
        accel[1] = static_cast<float>(Wide(dy) * scale);
        accel[2] = static_cast<float>(Wide(dz) * scale);
    } else {
        accel[0] = static_cast<float>(Wide(dx) * Constant(::nfs::car::HelicopterVelocityErrorGainAddress()));
        accel[1] = static_cast<float>(Wide(dy) * Constant(::nfs::car::HelicopterVelocityErrorGainAddress()));
        accel[2] = static_cast<float>(Wide(dz) * Constant(::nfs::car::HelicopterVelocityErrorGainAddress()));
    }

    // 0x006A268F..0x006A26BD: the force is the acceleration times mass.
    body = chopper->field_c8;
    const long double mass = Slot<Number6a2430Fn>(body, 0x18)(body);
    float force[3];
    force[0] = static_cast<float>(Wide(accel[0]) * mass);
    force[1] = static_cast<float>(Wide(accel[1]) * mass);
    force[2] = static_cast<float>(Wide(accel[2]) * mass);

    // 0x006A269E..0x006A2723: gravity from the vehicle's rigidbodyspecs,
    // +0xF0 of the bound record.
    float gravity[1];
    {
        void* const owner = chopper->field_34;
        void* const collection =
            Slot<Attributes6a2430Fn>(owner, 0x44)(owner);
        unsigned vehicle[5];
        void* const bound =
            CodeAt<Vehicle6a2430Fn>(0x0068a6d0u)(vehicle, collection);
        void* ref =
            ::nfs::Named<Value6a2430Fn>(&::nfs::attrib::GetValuePtr)(bound, 0x7c90bb38u, 0);
        if (ref == nullptr) {
            ref = ::nfs::Named<Default6a2430Fn>(&::nfs::attrib::DefaultValuePtr)(0xcu);
        }
        unsigned specs[5];
        void* const record = At<void*>(
            CodeAt<Specs6a2430Fn>(0x004075a0u)(specs, ref, 0u, nullptr),
            0x8);
        ::nfs::StoreWord<unsigned>(gravity, 0, At<unsigned>(record, 0xf0));
        ::nfs::attrib::HandleRelease(reinterpret_cast<::nfs::attrib::CollectionHandle*>(specs));
        ::nfs::attrib::HandleRelease(reinterpret_cast<::nfs::attrib::CollectionHandle*>(vehicle));
    }

    // 0x006A2728..0x006A2750: lift against gravity, then resolve.
    body = chopper->field_c8;
    const long double lift =
        Slot<Number6a2430Fn>(body, 0x18)(body) * gravity[0];
    force[1] = static_cast<float>(Wide(force[1]) - lift);
    body = chopper->field_c8;
    Slot<Push6a2430Fn>(body, 0x8c)(body, force);

    // 0x006A2756..0x006A27EB: the angular velocity starts at the zero
    // vector (0x008A2FB4); over 0.005 s of step, pitch and roll follow the
    // measured acceleration. x and y are rounded before the scaling, z is
    // not.
    float spin[3];
    ::nfs::StoreWord<unsigned>(spin, 0, ::nfs::math::vectorConstants.ZeroVectorBits(0));
    ::nfs::StoreWord<unsigned>(spin, 4, ::nfs::math::vectorConstants.ZeroVectorBits(1));
    ::nfs::StoreWord<unsigned>(spin, 8, ::nfs::math::vectorConstants.ZeroVectorBits(2));
    if (Wide(dT) > Wide(Constant(NFS_AT(rdata_00890EC4)))) {
        body = chopper->field_c8;
        velocity = Slot<Velocity6a2430Fn>(body, 0x24)(body);
        float measured[3];
        measured[0] = static_cast<float>(Wide(velocity[0]) -
                                         At<float>(self, 0x84));
        measured[1] = static_cast<float>(Wide(velocity[1]) -
                                         At<float>(self, 0x88));
        const long double lastZ =
            Wide(velocity[2]) - At<float>(self, 0x8c);
        const long double inverse = Wide(Constant(NFS_AT(sharedUnitAndBaseInterface))) / dT;
        measured[0] = static_cast<float>(Wide(measured[0]) * inverse);
        measured[1] = static_cast<float>(Wide(measured[1]) * inverse);
        measured[2] = static_cast<float>(lastZ * inverse);
        ::nfs::Named<Tilt6a2430Fn>(&::nfs::math::TiltTwoAxesFromSines_6a2030)(self, measured, spin);
    }

    // 0x006A27F0..0x006A2832: the desired and actual facings, flattened;
    // the desired one normalised in place.
    float ideal[3];
    ::nfs::StoreWord<unsigned>(ideal, 0, At<unsigned>(self, 0x90));
    ::nfs::StoreWord<unsigned>(ideal, 4, At<unsigned>(self, 0x94));
    ::nfs::StoreWord<unsigned>(ideal, 8, At<unsigned>(self, 0x98));
    body = chopper->field_c8;
    float actual[3];
    Slot<Vector6a2430Fn>(body, 0x34)(body, actual);
    actual[1] = 0.0f;
    ideal[1] = 0.0f;
    ::nfs::Named<Normalise6a2430Fn>(&::nfs::math::NormaliseIntoGated)(ideal, ideal);

    // 0x006A2837..0x006A28E2: yaw from the cross product's y, clamped to
    // 0x008AB8E8..0x008AAE5C.
    const float crossY = static_cast<float>(Wide(ideal[2]) * actual[0] -
                                            Wide(actual[2]) * ideal[0]);
    float turn[3];
    const long double yaw = Wide(crossY) * Constant(NFS_AT(rdata_008AB8EC));
    const float yawSlot = static_cast<float>(yaw);
    long double chosen;
    if (!(yaw < Wide(Constant(NFS_AT(rdata_008AAE5C))))) {
        chosen = Constant(NFS_AT(rdata_008AAE5C));
    } else if (Constant(NFS_AT(rdata_008AB8E8)) > yawSlot) {
        chosen = Constant(NFS_AT(rdata_008AB8E8));
    } else {
        chosen = yawSlot;
    }

    // 0x006A28E8..0x006A2982: damp the kept angular velocity by
    // 0x008A0718, average it with the new one (0x00890F14), hand it to the
    // body, keep it, and keep the body's velocity for the next step.
    At<float>(self, 0x60) = static_cast<float>(
        Wide(At<float>(self, 0x60)) * Constant(NFS_AT(sharedFloat7)));
    At<float>(self, 0x64) = static_cast<float>(
        Wide(At<float>(self, 0x64)) * Constant(NFS_AT(sharedFloat7)));
    At<float>(self, 0x68) = static_cast<float>(
        Wide(At<float>(self, 0x68)) * Constant(NFS_AT(sharedFloat7)));
    turn[0] = static_cast<float>((Wide(spin[0]) + At<float>(self, 0x60)) *
                                 Constant(NFS_AT(earlySharedFloatOneEighth)));
    turn[1] = static_cast<float>((chosen + At<float>(self, 0x64)) *
                                 Constant(NFS_AT(earlySharedFloatOneEighth)));
    turn[2] = static_cast<float>((Wide(spin[2]) + At<float>(self, 0x68)) *
                                 Constant(NFS_AT(earlySharedFloatOneEighth)));
    body = chopper->field_c8;
    Slot<Push6a2430Fn>(body, 0x64)(body, turn);
    ::nfs::CopyWords(&At<unsigned char>(self, 0x60), turn, 3);
    body = chopper->field_c8;
    velocity = Slot<Velocity6a2430Fn>(body, 0x24)(body);
    ::nfs::CopyWords(&At<unsigned char>(self, 0x84), velocity, 3);
}

}  // namespace nfs::car

NFS_BIND_CODE(0x006a2430, nfs::car::OnTaskSimulate_6a2430);
NFS_DIAGNOSTIC_CODE(0x006a2430, nfs::car::OnTaskSimulate_6a2430);

namespace nfs::car {
namespace {

// The construction entry 6B41D0 installs the flight controller face at +4C.
SimpleChopper& ChopperFromFlightInterface(void* face) {
    constexpr unsigned faceOffset = 0x4c;
    static_assert(offsetof(SimpleChopper, desiredVelocity) - faceOffset == 0x2c);
    static_assert(offsetof(SimpleChopper, desiredFacing) - faceOffset == 0x44);
    return *reinterpret_cast<SimpleChopper*>(
        static_cast<unsigned char*>(face) - faceOffset);
}

}  // namespace

unsigned NFS_THISCALL SetChopperDesiredVelocity(void* face, const unsigned* source) {
    return CopyBodyVectorWords(ChopperFromFlightInterface(face).desiredVelocity, source).last;
}

void* NFS_THISCALL CopyChopperDesiredVelocity(void* face, void* output) {
    CopyBodyVectorWords(output, ChopperFromFlightInterface(face).desiredVelocity);
    return output;
}

unsigned NFS_THISCALL SetChopperDesiredFacing(void* face, const unsigned* source) {
    return CopyBodyVectorWords(ChopperFromFlightInterface(face).desiredFacing, source).last;
}

void* NFS_THISCALL CopyChopperDesiredFacing(void* face, void* output) {
    CopyBodyVectorWords(output, ChopperFromFlightInterface(face).desiredFacing);
    return output;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x006a1f10, nfs::car::SetChopperDesiredVelocity);
NFS_DIAGNOSTIC_CODE(0x006a1f10, nfs::car::SetChopperDesiredVelocity);
NFS_BIND_CODE(0x006a1f30, nfs::car::CopyChopperDesiredVelocity);
NFS_DIAGNOSTIC_CODE(0x006a1f30, nfs::car::CopyChopperDesiredVelocity);
NFS_BIND_CODE(0x006a1f60, nfs::car::SetChopperDesiredFacing);
NFS_DIAGNOSTIC_CODE(0x006a1f60, nfs::car::SetChopperDesiredFacing);
NFS_BIND_CODE(0x006a1f80, nfs::car::CopyChopperDesiredFacing);
NFS_DIAGNOSTIC_CODE(0x006a1f80, nfs::car::CopyChopperDesiredFacing);
