#if defined(__x86_64__)
#include "game/audio/controllers/ai_physics_sound_controller.h"
namespace nfs::audio {
math::Calculation AIPhysicsSoundController::GenerateRPMDelta() { return GenerateAIPhysicsRPMDelta(*this); }
void AIPhysicsSoundController::UpdateAcceleration() { UpdateAIPhysicsAcceleration(*this); }
int AIPhysicsSoundController::GearFromSpeed() { return AIPhysicsGearFromSpeed(*this); }
void AIPhysicsSoundController::UpdateGear() { UpdateAIPhysicsGear(*this); }
void AIPhysicsSoundController::UpdateRPM() { UpdateAIPhysicsRPM(*this); }
void AIPhysicsSoundController::UpdateTorque() { UpdateAIPhysicsTorque(*this); }
}
#else
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/audio/original_data/ai_rpm_curve_override.h"
#include "core/original_data/shared/race_effect_mode_override.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/race/session/session_race_settings.h"
#include "game/audio/controllers/ai_physics_sound_detail.h"
#include "game/audio/vehicle/eax_car.h"
#include "core/x87.h"
#include "game/math/original_data/objects.h"

namespace nfs::math {
float ClampToMargin(float, float, float);
long double RandomScaledFrom_45d9e0(float, unsigned*);
long double SineOfPackedAngle(unsigned short);
}
namespace nfs::audio {
using namespace aiphysicsdetail;
namespace {
// Native4B5116 keeps the sine argument pending before publishing phase274.
// EBP remains the CFA base while the native packet changes ESP.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
long double SineAfterPhase(AIPhysicsSoundController* controller, unsigned wrapped) {
    long double result;
    asm volatile("mov %[controller],%%esi\n\t"
                 "mov %[wrapped],%%edx\n\t"
                 "push %%edx\n\t"
                 "movw %%dx,0x274(%%esi)\n\tcall %P[sine]\n\t"
                 "add $4,%%esp"
                 : "=t"(result)
                 : [controller] "m"(controller), [wrapped] "m"(wrapped),
                   [sine] "i"(&math::SineOfPackedAngle)
                 : "eax", "ecx", "edx", "esi", "cc", "memory",
                   "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return result;
}
// Native4B5308/0D keeps both Random words pending before publishing gear8C.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
long double RandomAfterGear(AIPhysicsSoundController* controller, int gear,
                            unsigned* seed) {
    long double result;
    asm volatile("mov %[controller],%%esi\n\t"
                 "mov %[gear],%%edx\n\tmov %[seed],%%eax\n\t"
                 "push %%eax\n\tpush $0x442f0000\n\t"
                 "mov %%edx,0x8c(%%esi)\n\tcall %P[random]\n\t"
                 "add $8,%%esp"
                 : "=t"(result)
                 : [controller] "m"(controller), [gear] "m"(gear), [seed] "m"(seed),
                   [random] "i"(&math::RandomScaledFrom_45d9e0)
                 : "eax", "ecx", "edx", "esi", "cc", "memory",
                   "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return result;
}
}  // namespace

long double AIPhysicsSoundController::GenerateRPMDelta() {
    unsigned table, scale, idle;
    if (::nfs::race::SessionRaceSettings::Current().unk_41 != 0 ||
        Global<const int>(NFS_AT_INT(raceEffectModeOverride)) != 0) {
        table = NFS_AT_INT(rdata_00896500);
        scale = NFS_AT_INT(rdata_008964F8);
        idle = NFS_AT_INT(rdata_008964FC);
    } else if (::nfs::race::SessionRaceSettings::Current().unk_43 != 0 ||
               Global<const int>(NFS_AT_INT(alternateAiRpmCurveOverride)) != 0) {
        table = NFS_AT_INT(rdata_008964D4);
        scale = NFS_AT_INT(rdata_008964CC);
        idle = NFS_AT_INT(rdata_008964FC);
    } else {
        table = NFS_AT_INT(rdata_008964A8);
        scale = NFS_AT_INT(rdata_008964A0);
        idle = NFS_AT_INT(rdata_008964A4);
    }
    const int gear = __builtin_bit_cast(int, physics.surface);
    const unsigned char throttle = physics.sliding;
    long double level = Wide(Constant(table + physics.surface * 4u)) * Constant(scale);
    level *= throttle != 0 ? Constant(NFS_AT_INT(sharedUnitAndBaseInterface)) : Constant(idle);
    // Native stores a F32 copy even for the branch that keeps ST0 wide.
    volatile float kept;
    asm volatile("fsts %0" : "=m"(kept) : "t"(level) : "memory");
    if (gear <= 4) {
        const int turned = math::IntegerConversion::ToInt32(
            Wide(Constant(NFS_AT_INT(bss_009142D8))) *
            Constant(NFS_AT_INT(rdata_00896D64)) * Constant(NFS_AT_INT(rdata_00896C5C)));
        const unsigned short moved = static_cast<unsigned short>(
            static_cast<unsigned short>(phaseAngle) - static_cast<unsigned short>(turned));
        const int wrapped = static_cast<int>(moved) % 0xffff;
        Publish(phaseModulation, SineAfterPhase(this, wrapped) *
                                Constant(NFS_AT_INT(rdata_0089654C)));
        level = Wide(kept) * acceleration;
    }
    return level * (Wide(Constant(NFS_AT_INT(bss_009142D8))) *
                    Constant(NFS_AT_INT(sharedFloat33p333336)));
}

void AIPhysicsSoundController::UpdateAcceleration() {
    const long double scaled = __builtin_fabsl(Wide(StateAcceleration())) *
                               Constant(NFS_AT_INT(rdata_00896D68));
    // Native compares ST0 wide first, then compares/reuses the rounded copy.
    volatile float kept;
    asm volatile("fsts %0" : "=m"(kept) : "t"(scaled) : "memory");
    long double value;
    if (!(scaled > Constant(NFS_AT_INT(earlySharedFloat0p1))))
        value = Constant(NFS_AT_INT(earlySharedFloat0p1));
    else {
        value = Wide(kept);
        if (Wide(Constant(NFS_AT_INT(sharedUnitAndBaseInterface))) < Wide(kept))
            value = Constant(NFS_AT_INT(sharedUnitAndBaseInterface));
    }
    Publish(acceleration, value);
    const unsigned mode = At<unsigned>(modeSource, 0x38);
    if (mode != 0) return;
    if (At<void*>(At<void*>(physics.base.owner, 0x34), 0x1d4) != nullptr) {
        physics.sliding = 1;
        return;
    }
    physics.sliding = stateManager.currentState == 3 ? 1 : 0;
}

int AIPhysicsSoundController::GearFromSpeed() {
    void* const record = At<void*>(physics.base.owner, 0x34);
    const long double z = __builtin_bit_cast(float, At<unsigned>(record, 0x58));
    const long double y = At<float>(record, 0x54);
    const long double x = At<float>(record, 0x50);
    int count = math::IntegerConversion::ToInt32(
        ::nfs::SquareRoot((x * x + y * y) + z * z) *
        Constant(NFS_AT_INT(earlySharedFloat0p01)) * Constant(NFS_AT_INT(rdata_00896D6C)));
    if (count <= 2) count = 2;
    const int limit = At<int>(At<void*>(physics.base.owner, 0x34), 0x1fc);
    return limit < count ? limit : count;
}

void AIPhysicsSoundController::UpdateGear() {
    if (At<int>(At<void*>(physics.base.owner, 0x34), 0x1f0) == 0) {
        physics.surface = 2;
        return;
    }
    const int wanted = GearFromSpeed();
    const int apart = __builtin_bit_cast(int, physics.surface - static_cast<unsigned>(wanted));
    if (apart >= 2 || apart <= -2) {
        const int fresh = GearFromSpeed();
        physics.surface = fresh;
        physics.previousSurface = fresh;
    }
    if (Wide(physics.torqueLevel) > Constant(NFS_AT_INT(rdata_00896D70))) {
        int gear = GearFromSpeed();
        if (gear <= 3) gear = 3;
        else if (gear > 7) gear = 7;
        Publish(rpmVariation, RandomAfterGear(
            this, gear, reinterpret_cast<unsigned*>(NFS_AT_INT(bss_00911FE0))));
        const unsigned stepped = physics.surface - 1u;
        gearChanges = 0;
        physics.previousSurface = stepped;
        return;
    }
    const int gear = __builtin_bit_cast(int, physics.surface);
    if (!(Wide(physics.torqueLevel) <
          Constant(NFS_AT_INT(rdata_00896524) + physics.surface * 4u))) return;
    if (gear <= 2) return;
    const int reported = GearFromSpeed();
    const unsigned expected = physics.previousSurface;
    physics.surface = reported;
    if (static_cast<unsigned>(reported) == expected)
        stableGearCount = WrappedAdd(stableGearCount, 1);
    else stableGearCount = 0;
    if (reported == 2 &&
        static_cast<const EaxCar*>(physics.base.car)->VelocityMagnitudeMph() >
            Constant(NFS_AT_INT(earlySharedFloatTen))) physics.surface = 3;
    physics.previousSurface = physics.surface + 1u;
}

void AIPhysicsSoundController::UpdateRPM() {
    void* const modeOwner = modeSource;
    const unsigned mode = At<unsigned>(modeOwner, 0x38);
    if (mode == 0) {
        if (physics.sliding != 0) {
            if (Wide(StateAcceleration()) < Constant(NFS_AT_INT(sharedUnitAndBaseInterface)) &&
                static_cast<const EaxCar*>(physics.base.car)->VelocityMagnitudeMph() <
                    Constant(NFS_AT_INT(earlySharedFloatFive))) {
                Publish(physics.torqueLevel,
                        math::ClampToMargin(physics.torqueLevel, 9000.0f, rpmStep));
            } else {
                const float current = physics.torqueLevel;
                const float margin = rpmStep;
                Publish(physics.torqueLevel,
                        Approach(current, Constant(NFS_AT_INT(sharedFloat10000)), margin));
            }
        } else if (static_cast<const EaxCar*>(physics.base.car)->VelocityMagnitudeMph() <
                   Constant(NFS_AT_INT(rdata_008964F8))) {
            Publish(physics.torqueLevel, math::ClampToMargin(physics.torqueLevel, 1000.0f, 50.0f));
        } else {
            Publish(physics.torqueLevel, math::ClampToMargin(physics.torqueLevel, 4000.0f, rpmStep));
        }
        return;
    }
    const unsigned again = At<unsigned>(modeOwner, 0x38);
    if (again == 4 || again == 5 || again == 6 || again == 7) {
        Store(physics.torqueLevel, 0x45fa0000);
        return;
    }
    const float divisor = __builtin_bit_cast(float, physics.unk_38);
    if (divisor != 0.0f)
        Publish(physics.torqueLevel,
                Wide(Constant(NFS_AT_INT(rdata_00894B60))) / divisor *
                    Constant(NFS_AT_INT(sharedFloat10000)) + rpmVariation +
                    Constant(NFS_AT_INT(earlySharedFloatHundred)));
}

void AIPhysicsSoundController::UpdateTorque() {
    const long double target = physics.sliding != 0
        ? Constant(NFS_AT_INT(earlySharedFloatHundred)) : Constant(NFS_AT_INT(sharedFloatZero));
    Publish(physics.followedSlip,
            Approach(physics.followedSlip, target, Constant(NFS_AT_INT(earlySharedFloatFifty))));
}
}  // namespace nfs::audio
#endif
