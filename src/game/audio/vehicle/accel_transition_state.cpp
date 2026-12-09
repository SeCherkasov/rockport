#if defined(__x86_64__)
#include "game/audio/vehicle/accel_transition_controller.h"
#include "game/audio/vehicle/shift_sound_controller.h"
namespace nfs::audio {
void AccelTransitionController::BindShift(ShiftSoundController& shift) {
    shifting={&shift.state,&shift.unk_2f,&shift.unk_30};
}
void AccelTransitionController::BeginAcceleration() {BeginAccelerationTransition(*this);}
void AccelTransitionController::BeginIdle() {BeginIdleTransition(*this);}
bool AccelTransitionController::CanBeginAcceleration() {return CanBeginAccelerationTransition(*this);}
bool AccelTransitionController::CanBeginIdle() {return CanBeginIdleTransition(*this);}
bool AccelTransitionController::CanPlayEngineOff() {return CanPlayTransitionEngineOff(*this);}
}
#else
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/sim/cinematic_storage.h"
#include "game/audio/vehicle/accel_transition_detail.h"
#include "game/audio/vehicle/shift_sound_controller.h"
#include "game/audio/vehicle/eax_car.h"

namespace nfs::audio {
using namespace acceldetail;

// 0x004b47a0, three ramps are written in their native publication order.
void AccelTransitionController::BeginAcceleration() {
    void* const sampler = base.car;
    const long double sampled = At<float>(sampler, 0x64);
    const long double raised = Wide(At<float>(sampler, 0x64)) + NFS_OBJ(rdata_00896480);
    Store(&rpm.duration, 0x3f000000u);
    rpm.shape = 5;
    rpm.to = static_cast<float>(sampled);
    rpm.complete = 0;
    Store(&rpm.elapsed, 0);
    rpm.from = static_cast<float>(raised);
    rpm.value = static_cast<float>(raised);
    state = AccelTransitionState::Acceleration;
    Store(&gain.from, 0x3f4ccccdu);
    Store(&gain.value, 0x3f4ccccdu);
    Store(&gain.duration, 0x3e4ccccdu);
    Store(&gain.to, 0);
    gain.shape = 0;
    gain.complete = 0;
    Store(&gain.elapsed, 0);
    At<unsigned char>(shifting, 0x2f) = 1;
    Store(&torque.duration, 0x3c23d70au);
    Store(&torque.to, 0x42c80000u);
    Store(&torque.from, 0x42c80000u);
    torque.shape = 0;
    torque.complete = 0;
    Store(&torque.value, 0x42c80000u);
    Store(&torque.elapsed, 0);
    Store(&lastBeginTime, Word(reinterpret_cast<void*>(NFS_AT_INT(bss_009142DC))));
}

// 0x004b4830: duration predicates use the wide pre-store result; the initial
// RPM stays live while duration is stored, as in the original x87 frame.
void AccelTransitionController::BeginIdle() {
    const unsigned stamp = Word(reinterpret_cast<void*>(NFS_AT_INT(bss_009142DC)));
    void* const handle = attributes;
    Store(&lastBeginTime, stamp);
    void* const sampler = base.car;
    state = AccelTransitionState::IdleRise;
    const long double sampled = At<float>(sampler, 0x64);
    const void* const record = At<void*>(handle, 8);
    const int raw = At<int>(record, 8);
    long double offset = raw;
    if (raw < 0) offset += NFS_OBJ(sharedUnsigned32WrapFloat);
    const long double raised = offset + At<float>(sampler, 0x64);
    const long double duration = Wide(NFS_OBJ(earlySharedFloat0p001)) * At<int>(record, 0);
    static_cast<volatile InterpolationLine&>(rpm).duration = static_cast<float>(duration);
    if (duration <= NFS_OBJ(sharedFloatZero)) Store(&rpm.duration, 0x3c23d70au);
    rpm.to = static_cast<float>(raised);
    rpm.shape = 0;
    rpm.from = static_cast<float>(sampled);
    rpm.complete = 0;
    rpm.value = static_cast<float>(sampled);
    Store(&rpm.elapsed, 0);

    const void* const second = At<void*>(attributes, 8);
    const long double gainStart = At<float>(second, 0xc);
    const long double gainDuration = Wide(NFS_OBJ(earlySharedFloat0p001)) * At<int>(second, 0);
    static_cast<volatile InterpolationLine&>(gain).duration = static_cast<float>(gainDuration);
    if (gainDuration <= NFS_OBJ(sharedFloatZero)) Store(&gain.duration, 0x3c23d70au);
    gain.to = static_cast<float>(gainStart);
    Store(&gain.from, 0);
    gain.shape = 0;
    gain.complete = 0;
    Store(&gain.value, 0);
    Store(&gain.elapsed, 0);

    void* const torqueSampler = base.car;
    const long double torqueTo = At<float>(torqueSampler, 0x60);
    const long double torqueFrom = At<float>(torqueSampler, 0x60);
    Store(&torque.duration, 0x3c23d70au);
    torque.shape = 0;
    torque.to = static_cast<float>(torqueTo);
    torque.complete = 0;
    Store(&torque.elapsed, 0);
    torque.from = static_cast<float>(torqueFrom);
    torque.value = static_cast<float>(torqueFrom);
}

bool AccelTransitionController::CanBeginAcceleration() {
    void* const sampler = base.car;
    const void* const source = At<void*>(mixer, 0x30);
    if (Wide(At<float>(sampler, 0x70)) - At<float>(source, 0x4c) < NFS_OBJ(rdata_00896484, .field_00)) return false;
    if (state != AccelTransitionState::Inactive) return false;
    if (shifting != nullptr && At<int>(shifting, 0x38) != 0) return false;
    if (At<float>(sampler, 0x64) < NFS_OBJ(rdata_00894B60)) return false;
    if (Wide(NFS_OBJ(bss_009142DC, .field_00)) - lastBeginTime < NFS_OBJ(earlySharedFloatTwo)) return false;
    void* const body = At<void*>(base.owner, 0x34);
    return At<int>(body, 0x228) == 1 || At<int>(sampler, 0x6c) >= 3;
}

bool AccelTransitionController::CanPlayEngineOff() {
    if (state != AccelTransitionState::Inactive) return false;
    if (shifting != nullptr && At<int>(shifting, 0x38) != 0) return false;
    void* const sampler = base.car;
    if (At<float>(sampler, 0x64) < NFS_OBJ(sharedFloat6000)) return false;
    return At<int>(sampler, 0x6c) >= 3;
}

bool AccelTransitionController::CanBeginIdle() {
    if (static_cast<const EaxCar*>(base.car)->VelocityMagnitudeMph() > NFS_OBJ(rdata_0089654C, .field_00)) return false;
    void* const sampler = base.car;
    const void* const source = At<void*>(mixer, 0x30);
    if (Wide(At<float>(sampler, 0x70)) - At<float>(source, 0x4c) < NFS_OBJ(rdata_00896484, .field_00)) return false;
    if (At<unsigned char>(At<void*>(sampler, 0x5c), 0xb4) != 0) return false;
    if (state != AccelTransitionState::Inactive) return false;
    if (shifting != nullptr && static_cast<unsigned char>(shifting->IsActive()) != 0) return false;
    if (At<int>(sampler, 0x6c) != 2) return false;
    if (At<float>(sampler, 0x64) > NFS_OBJ(rdata_00896548)) return false;
    void* const manager = Global<void*>(::nfs::sim::CinematicDirectorAddress());
    using AskFn = bool NFS_THISCALL(void*);
    if (manager != nullptr && Slot<AskFn>(manager, 0x3c)(manager)) return false;
    return true;
}
}  // namespace nfs::audio
#endif
