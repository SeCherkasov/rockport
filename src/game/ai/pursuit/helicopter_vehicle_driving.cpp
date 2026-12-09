#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/car/vehicles/helicopter_acceleration_tuning.h"
#include "core/field.h"
#include "game/math/vectors/vector_constants.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"
#include "game/ai/pursuit/aivehiclehelicopter.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"


// AIVehicleHelicopter flight demand, original417A20 (zAI.obj).

namespace nfs::ai {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

namespace {

// A float read back from memory after it was stored, rounded as stored.
float Stored(const float& value) {
    return *static_cast<const volatile float*>(&value);
}

}  // namespace

using HeliGetFn = void* NFS_THISCALL(void* self);
using HeliVectorFn = const float* NFS_THISCALL(void* self);
using HeliFloatFn = float NFS_THISCALL(void* self);
using HeliFlagFn = void NFS_THISCALL(void* self, unsigned flag);
using HeliSetFn = void NFS_THISCALL(void* self, const float* vector);
// 0x0040FE20 -- normalise, cdecl (source, destination).
using HeliNormFn = float*(const float* source, float* destination);

// A view of the exact flight fields read by native417A20; no base lifetime claim.
struct __attribute__((may_alias)) DrivingMotion {
    unsigned char unk_00[0x84];
    volatile float stepSpeed;
    volatile float ceilingAnchor[3];
};
static_assert(offsetof(DrivingMotion, stepSpeed) == 0x84);
static_assert(offsetof(DrivingMotion, ceilingAnchor) == 0x88);

struct AIVehicleHelicopter::DrivingState {
    void* body;
    const float* velocity;
    const float* position;
    float aim[3], goal[3], probe[3], ceiling[3], push[3];
    float step[3], drift[3], normal[3], toward[3], climb;
    volatile float length, speed, closing, along;
};

// The native incoming word is never read. Only ECX enters the private C++ frame.
void NFS_THISCALL AIVehicleHelicopter::OnDriving(AIVehicleHelicopter*, unsigned) {
    asm volatile("pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[run]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret $4"
        :: [run] "i" (&ExecuteDriving) : "eax", "ecx", "edx", "memory", "cc");
}

__attribute__((noipa, force_align_arg_pointer))
void AIVehicleHelicopter::ExecuteDriving(AIVehicleHelicopter* owner) {
    DrivingState state;
    owner->CaptureDrivingVectors(state);
    owner->ProbeDrivingCeiling(state);
    owner->MeasureDrivingDemand(state);
    owner->ControlDrivingBrake(state);
    owner->ShapeDrivingDemand(state);
    owner->PublishDrivingDemand(state);
}

void AIVehicleHelicopter::CaptureDrivingVectors(DrivingState& state) {
    void* const holder = this->base.base.base.field_34;
    state.body = Slot<HeliGetFn>(holder, 0x54)(holder);
    state.velocity = Slot<HeliVectorFn>(state.body, 0x24)(state.body);
    state.position = Slot<HeliVectorFn>(state.body, 0x20)(state.body);

    for (unsigned i = 0; i < 3; ++i) {
        state.aim[i] = static_cast<long double>(state.velocity[i]) *
                     NFS_OBJ(rdata_00890840, .field_00) +
                 state.position[i];
    }
    ::nfs::CopyWords(state.goal, &this->field_7ac, 3);
    volatile float probeHeight =
        static_cast<long double>(state.velocity[2]) * NFS_OBJ(rdata_008910E4);
    state.probe[0] = static_cast<long double>(state.velocity[0]) *
                   NFS_OBJ(rdata_008910E4) +
               state.position[0];
    state.probe[1] = static_cast<long double>(state.velocity[1]) *
                   NFS_OBJ(rdata_008910E4) +
               state.position[1];
    state.probe[2] = probeHeight + state.position[2];
    const unsigned anchorY = *reinterpret_cast<const volatile unsigned*>(
        &reinterpret_cast<DrivingMotion*>(this)->ceilingAnchor[1]);
    ::nfs::CopyWords(&state.ceiling[1], &anchorY, 1);
    state.ceiling[0] = static_cast<long double>(Stored(state.goal[0])) *
                     NFS_OBJ(rdata_00890840, .field_00) +
                 reinterpret_cast<DrivingMotion*>(this)->ceilingAnchor[0];
    state.ceiling[2] = static_cast<long double>(Stored(state.goal[2])) *
                     NFS_OBJ(rdata_00890840, .field_00) +
                 reinterpret_cast<DrivingMotion*>(this)->ceilingAnchor[2];
}

void AIVehicleHelicopter::ProbeDrivingCeiling(DrivingState& state) {
    AIVehicleHelicopter::AvoidCamera(this, state.ceiling);
    ::nfs::CopyWords(state.push, ::nfs::math::vectorConstants.zeroVector, 3);
    AIVehicleHelicopter::CheckHeightSheets(this, state.position, state.probe, state.aim,
                                          state.ceiling, state.push);

}

void AIVehicleHelicopter::MeasureDrivingDemand(DrivingState& state) {
    state.step[0] = Stored(state.ceiling[0]) - Stored(state.aim[0]);
    state.step[1] = Stored(state.ceiling[1]) - Stored(state.aim[1]);
    const long double height = static_cast<long double>(Stored(state.ceiling[2])) -
                               Stored(state.aim[2]);
    state.step[2] = height;
    volatile float squared = height * Stored(state.step[2]) +
                             static_cast<long double>(Stored(state.step[0])) *
                                 Stored(state.step[0]) +
                             static_cast<long double>(Stored(state.step[1])) *
                                 Stored(state.step[1]);
    state.length =
        ::nfs::Named<::nfs::math::SquareRootRawFn>(&::nfs::math::SquareRootRaw)(squared);
    state.speed = Slot<HeliFloatFn>(state.body, 0x2c)(state.body);
    ::nfs::CopyWords(&state.climb, &state.step[1], 1);
    state.step[1] = 0.0f;
    state.drift[0] = Stored(state.velocity[0]) - Stored(state.goal[0]);
    ::nfs::CopyWords(&state.drift[1], &state.velocity[1], 1);
    state.drift[2] = Stored(state.velocity[2]) - Stored(state.goal[2]);
    ::nfs::Named<HeliNormFn>(&::nfs::math::NormaliseIntoGated)(state.step, state.normal);
    void* const pilot = this->field_8b0;
    state.closing =
        static_cast<long double>(Stored(state.normal[2])) * Stored(state.drift[2]) +
        static_cast<long double>(Stored(state.normal[1])) * Stored(state.drift[1]) +
        static_cast<long double>(Stored(state.drift[0])) * Stored(state.normal[0]);
    state.along =
        static_cast<long double>(Stored(state.normal[0])) * state.velocity[0] +
        static_cast<long double>(Stored(state.normal[2])) * state.velocity[2] +
        static_cast<long double>(Stored(state.normal[1])) * state.velocity[1];
    Slot<HeliFlagFn>(pilot, 0xc)(pilot, 0);

}

void AIVehicleHelicopter::ControlDrivingBrake(DrivingState& state) {
    // 0x00417C30: mask 0x41 `jne` -- only strictly above 3.
    if (state.closing > NFS_OBJ(rdata_00890604, .field_00)) {
        const long double reach =
            static_cast<long double>(state.speed) * NFS_OBJ(aiOneFifth, .value) +
            ::nfs::car::HelicopterAcceleration().baseAtRest;
        volatile float cap = reach;
        // 0x00417C55: mask 0x41 `jne`.
        if (reach > ::nfs::car::HelicopterAcceleration().maximum) {
            cap = ::nfs::car::HelicopterAcceleration().maximum;
        }
        long double brake =
            static_cast<long double>(::nfs::car::HelicopterAcceleration().velocityErrorGain) * state.closing;
        // 0x00417C73: mask 0x41 `jne`.
        if (brake > cap) {
            brake = cap;
        }
        const long double reachable =
            static_cast<long double>(state.closing) * state.closing /
            (brake * NFS_OBJ(rdata_008910FC, .field_00));
        // 0x00417C96: mask 0x1 `jne` -- ordered >= only.
        if (reachable >= state.length) {
            reinterpret_cast<DrivingMotion*>(this)->stepSpeed = static_cast<long double>(
                                        reinterpret_cast<DrivingMotion*>(this)->stepSpeed) *
                                    NFS_OBJ(sharedFloat0p4);
            Slot<HeliFlagFn>(this->field_8b0, 0xc)(
                this->field_8b0, 1);
        }
    } else if (state.along < NFS_OBJ(earlySharedFloatNegativeOne) &&
               state.length < NFS_OBJ(earlySharedFloatFifteen)) {
        // 0x00417CC8 and 0x00417CD9: mask 0x5 `jp`, strictly below.
        Slot<HeliFlagFn>(this->field_8b0, 0xc)(this->field_8b0,
                                                     1);
    }
    if (NFS_OBJ(data_0090D621, .field_00) != 0) {
        Slot<HeliFlagFn>(this->field_8b0, 0xc)(this->field_8b0,
                                                     1);
    }
}

void AIVehicleHelicopter::ShapeDrivingDemand(DrivingState& state) {
    // 0x00417D0D: mask 0x41 `jne` -- only strictly above 2.
    if (state.length > NFS_OBJ(earlySharedFloatTwo)) {
        const long double ratio =
            static_cast<long double>(reinterpret_cast<DrivingMotion*>(this)->stepSpeed) / state.length;
        state.step[0] = Stored(state.step[0]) * ratio;
        state.step[2] = Stored(state.step[2]) * ratio;
    }
    long double rise = state.climb;
    const float lift = this->field_7b0;
    // 0x00417D3E: mask 0x1 `jne` -- ordered >= 0 falls through.
    if (state.climb >= NFS_OBJ(sharedFloatZero)) {
        // 0x00417D4B: mask 0x5 `jp` -- strictly below 7.
        if (state.climb < NFS_OBJ(aiPursuitSeven, .value)) {
            rise = static_cast<long double>(state.climb) *
                   NFS_OBJ(earlySharedFloatFive);
            // 0x00417D64: mask 0x41 `jne` -- strictly above 0.
            if (lift > NFS_OBJ(sharedFloatZero)) {
                rise = rise + (static_cast<long double>(this->field_7b0) +
                               this->field_7b0);
            }
        }
    } else if (state.climb < NFS_OBJ(sharedFloatZero) &&
               state.climb > NFS_OBJ(earlySharedFloatNegativeFive)) {
        // 0x00417D7D mask 0x5 `jp` and 0x00417D8A mask 0x41 `jne`.
        rise = static_cast<long double>(state.climb) * NFS_OBJ(rdata_00890604, .field_00);
        // 0x00417DA3: mask 0x5 `jp` -- strictly below 0.
        if (this->field_7b0 < NFS_OBJ(sharedFloatZero)) {
            rise = rise + this->field_7b0;
        }
    }
    state.step[1] = rise;

    const long double pushLength = ::nfs::Named<::nfs::math::SquareRootRawFn>(&::nfs::math::SquareRootRaw)(
        static_cast<long double>(Stored(state.push[2])) * Stored(state.push[2]) +
        static_cast<long double>(Stored(state.push[1])) * Stored(state.push[1]) +
        static_cast<long double>(Stored(state.push[0])) * Stored(state.push[0]));
    // 0x00417DE2: mask 0x41 `jne` -- only strictly above 0.1.
    if (pushLength > NFS_OBJ(earlySharedFloat0p1)) {
        const long double scale = reinterpret_cast<DrivingMotion*>(this)->stepSpeed / pushLength *
                                  NFS_OBJ(rdata_008906A0, .field_00);
        const long double pushX = Stored(state.push[0]) * scale;
        state.push[1] = Stored(state.push[1]) * scale;
        state.push[2] = Stored(state.push[2]) * scale;
        state.step[0] = static_cast<long double>(Stored(state.step[0])) *
                      NFS_OBJ(sharedFloat0p7) +
                  pushX;
        state.step[1] = static_cast<long double>(Stored(state.step[1])) *
                      NFS_OBJ(sharedFloat0p7) +
                  Stored(state.push[1]);
        state.step[2] = static_cast<long double>(Stored(state.step[2])) *
                      NFS_OBJ(sharedFloat0p7) +
                  Stored(state.push[2]);
    }
}

void AIVehicleHelicopter::PublishDrivingDemand(DrivingState& state) {
    Slot<HeliSetFn>(this->field_8b0, 0x4)(this->field_8b0,
                                                 state.step);
    const float* const now = Slot<HeliVectorFn>(state.body, 0x20)(state.body);
    state.toward[0] = this->field_7b8 - now[0];
    state.toward[1] = this->field_7bc - now[1];
    state.toward[2] = this->field_7c0 - now[2];
    Slot<HeliSetFn>(this->field_8b0, 0x10)(this->field_8b0,
                                                  state.toward);
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x00417a20, nfs::ai::AIVehicleHelicopter::OnDriving);
NFS_DIAGNOSTIC_CODE(0x00417a20, nfs::ai::AIVehicleHelicopter::OnDriving);
