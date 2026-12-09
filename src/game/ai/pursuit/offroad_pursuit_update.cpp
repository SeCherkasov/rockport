#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/ai/pursuit/aiactionpursuitoffroad.h"
#include "game/math/vectors/vector_constants.h"
#include "game/ai/pursuit/pursuit_speed_history.h"
#include "game/ai/control/performance_limiter.h"
#include "game/ai/pursuit/offroad_pursuit_interfaces.h"
#include "game/ai/steering/flock_steering.h"
#include "game/ai/steering/steering_decisions.h"
#include "game/attrib/instances/attrib.h"
#include "game/math/legacy/rawmath.h"
#include "core/field.h"
#include "core/hook.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl { void* NFS_THISCALL SortedFindValue8(void*, unsigned); }
namespace nfs::ai {
namespace {
using namespace offroad;
float Constant(unsigned address) { return *reinterpret_cast<const float*>(address); }
using Attribute = void* NFS_THISCALL(void*, unsigned, int);
using Default = void*(unsigned);
using Separation = void(float*, void*, void*, unsigned, unsigned);
unsigned AttributeWord(void* attributes, unsigned key) {
    void* value = Named<Attribute>(&attrib::GetValuePtr)(attributes, key, 0);
    if (value == nullptr) value = Named<Default>(&attrib::DefaultValuePtr)(4);
    return RawWord(value);
}
__attribute__((always_inline)) inline bool CountdownActive(
    const volatile float& countdown) {
    unsigned short status;
    // 4276EE..427702 compares against zero without loading another x87 value.
    asm volatile("flds %1\n\tfcomps " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\tfnstsw %%ax"
                 : "=a"(status)
                 : "m"(countdown)
                 : "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
                   "st(4)", "st(5)", "st(6)", "st(7)");
    return (status & 0x4100u) == 0u;
}

// 42726F..42728D: keep the provider result live through the x87 clamp.
__attribute__((always_inline)) inline void ClampMaximum(
    void* provider, const float& multiplier, float& maximum) {
    asm volatile(
        "movl (%%edi),%%eax\n\tmovl %%edi,%%ecx\n\tcall *116(%%eax)\n\t"
        "fmuls (%%esi)\n\tflds (%%ebx)\n\tfcomp %%st(1)\n\t"
        "fnstsw %%ax\n\ttestb $5,%%ah\n\tjnp 1f\n\t"
        "fstps (%%ebx)\n\tjmp 2f\n\t1: fstp %%st(0)\n\t2:"
        : "+m"(maximum)
        : "D"(provider), "S"(&multiplier), "b"(&maximum), "m"(multiplier)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)",
          "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

// 42730B..427341: compare/pop before loading the scale and coordinates.
__attribute__((always_inline)) inline void CapSeek(
    float* seek, const float& speed, const float& maximum) {
    CapPursuitSeek(seek, speed, maximum);
}

// 427373..427528: retain the original sums, facing and projection
// register stack through the common seek addition. The table stays stable
// while a pushed DWORD supplies the raw SquareRoot argument.
__attribute__((always_inline)) inline void ProjectSteering(
    float* seek, const float* separation, const float* avoid,
    const float* affinity, float* steer) {
    const PursuitProjectionTuning tuning{Constant(NFS_AT(sharedGeometryEpsilon)),
        Constant(NFS_AT(rdata_00891604)), Constant(NFS_AT(rdata_00891600))};
    ProjectPursuitSteering(seek, separation, avoid, affinity, steer, tuning);
}

// Three words of UMath::Vector3::kZero (0x008A2FB4), as integer moves.
inline void ZeroFrom8a2fb4(float* vector) {
    ::nfs::StoreWord<unsigned>(vector, 0,
                               ::nfs::math::vectorConstants.ZeroVectorBits(0));
    ::nfs::StoreWord<unsigned>(vector, 4,
                               ::nfs::math::vectorConstants.ZeroVectorBits(1));
    ::nfs::StoreWord<unsigned>(vector, 8,
                               ::nfs::math::vectorConstants.ZeroVectorBits(2));
}

__attribute__((always_inline)) inline void MeasureSeek(
    const float* seek, float& speed) {
    speed = MeasurePursuitVector(seek, false);
}

__attribute__((always_inline)) inline void MeasureVelocity(
    const float* velocity, float& speed) {
    speed = MeasurePursuitVector(velocity, true);
}

__attribute__((always_inline)) inline void MeasureSteering(
    const float* steer, float& speed) {
    speed = MeasurePursuitVector(steer, false);
}

// 42758D..42766F: keep cosine live through the squared-length dot,
// round the gap before dropping cosine, then preserve clamp/scale ordering.
__attribute__((always_inline)) inline void SlowForCurve(
    float* steer, const float* velocity, float* work) {
    const PursuitCurveTuning tuning{Constant(NFS_AT(earlySharedFloat0p1)),
        Constant(NFS_AT(rdata_008915FC)), Constant(NFS_AT(rdata_008915F8)),
        Constant(NFS_AT(rdata_008915F4))};
    SlowPursuitForCurve(steer, velocity, work, tuning);
}

}  // namespace

struct AIActionPursuitOffRoad::SteeringUpdate {
    const volatile unsigned* elapsed;
    unsigned stepWord;
    unsigned char lastNos;
    float steer[3], separation[3], affinity[3], seek[3], avoid[3];
    float speed, maximum;
};

void AIActionPursuitOffRoad::Update(float elapsed) {
    const volatile unsigned word = __builtin_bit_cast(unsigned, elapsed);
    UpdateArgument(word);
}
void AIActionPursuitOffRoad::UpdateArgument(const volatile unsigned& elapsed) {
    SteeringUpdate update;
    update.elapsed = &elapsed;
    ZeroFrom8a2fb4(update.steer);
    ZeroFrom8a2fb4(update.separation);
    ZeroFrom8a2fb4(update.affinity);
    ZeroFrom8a2fb4(update.seek);
    SampleTarget(update);
    LimitSeek(update);
    BlendSteering(update);
    ApplyDriveCommands(update);
    UpdateNos(update);
}

void AIActionPursuitOffRoad::SampleTarget(SteeringUpdate& update) {
    void* ai = vehicleAI;
    auto* const target = static_cast<Target*>(TableOf<VehicleAITab>(ai).target(ai));
    volatile float targetSpeed;
    void* inner = target->motionOwner;
    if (inner != nullptr) {
        void* const motion = TableOf<MotionOwnerTab>(inner).motion(inner);
        targetSpeed = Round(TableOf<BodyTab>(motion).speed(motion));
    } else {
        asm volatile("movl $0,%0" : "=m"(targetSpeed));
    }
    const unsigned sample = RawWord(&targetSpeed);
    // 4270BA snapshots the physical word; the limiter reuses EBX at4272F5.
    update.stepWord = *update.elapsed;
    PursuitHistoryRecordEntry(
        reinterpret_cast<PursuitSpeedHistory*>(&field_60), sample, update.stepWord);
    inner = target->motionOwner;
    update.lastNos = targetNos;
    if (inner != nullptr) {
        void* const controlsOwner = stl::SortedFindValue8(
            Registry(inner), CodeAddress(0x00403f90u));
        if (controlsOwner != nullptr) {
            const auto* const controls = static_cast<const Controls*>(
                TableOf<InputTab>(controlsOwner).controls(controlsOwner));
            targetNos = controls->nos;
        }
    }
}

void AIActionPursuitOffRoad::LimitSeek(SteeringUpdate& update) {
    ZeroFrom8a2fb4(update.avoid);
    AIActionPursuitOffRoad_UpdateAvoidWalls(this, update.avoid);
    UpdateSeek(update.seek);
    MeasureSeek(update.seek, update.speed);

    void* ai = vehicleAI;
    void* attributes = TableOf<VehicleAITab>(ai).attributes(ai);
    update.maximum = Round(Wide(static_cast<AttributeValues*>(attributes)->values[2]) *
                           Constant(NFS_AT(rdata_0089098C)));
    ai = vehicleAI;
    void* const pursuit = TableOf<VehicleAITab>(ai).pursuit(ai);
    auto* const chased = static_cast<Target*>(TableOf<PursuitTab>(pursuit).target(pursuit));
    void* const inner = chased->motionOwner;
    void* const targetAI = inner == nullptr ? nullptr :
        stl::SortedFindValue8(Registry(inner), CodeAddress(0x00403700u));
    if (targetAI != nullptr) {
        void* const ownVehicle = vehicle;
        // 4271BF overwrites the same cell which held seek length at42715C.
        update.speed = Round(TableOf<VehicleTab>(ownVehicle).speed(ownVehicle));
        float speedMultiplier, accelerationMultiplier;
        ai = vehicleAI;
        attributes = TableOf<VehicleAITab>(ai).attributes(ai);
        const unsigned speedWord = AttributeWord(attributes, 0xec57e16bu);
        __builtin_memcpy(&speedMultiplier, &speedWord, sizeof speedWord);
        ai = vehicleAI;
        attributes = TableOf<VehicleAITab>(ai).attributes(ai);
        const unsigned accelerationWord = AttributeWord(attributes, 0xcc320329u);
        __builtin_memcpy(&accelerationMultiplier, &accelerationWord, sizeof accelerationWord);
        ai = vehicleAI;
        if (TableOf<VehicleAITab>(ai).pursuit(ai) != nullptr) {
            ai = vehicleAI;
            void* const current = TableOf<VehicleAITab>(ai).pursuit(ai);
            if (TableOf<PursuitTab>(current).jerk(current) != 0) {
                speedMultiplier = Round(Wide(speedMultiplier) * Constant(NFS_AT(earlySharedFloat1p2)));
                accelerationMultiplier = Round(Wide(accelerationMultiplier) * Constant(NFS_AT(earlySharedFloat1p5)));
                update.maximum = Round(Wide(update.maximum) * Constant(NFS_AT(sharedFloat1p1)));
            }
        }
        ClampMaximum(targetAI, speedMultiplier, update.maximum);
        const unsigned currentSpeed = RawWord(&update.speed);
        float acceleration = Round(TableOf<VehicleAITab>(targetAI).acceleration(
            targetAI, currentSpeed) * accelerationMultiplier);
        void* const body = rigidBody;
        float forward[3];
        TableOf<BodyTab>(body).forward(body, forward);
        acceleration = Round(Wide(acceleration) - Wide(forward[1]) *
                             Constant(NFS_AT(sharedStandardGravity)));
        void* const engine = stl::SortedFindValue8(
            Registry(targetAI), CodeAddress(0x00404020u));
        if (engine != nullptr && TableOf<EngineTab>(engine).nos(engine) != 0) {
            acceleration = Round(Wide(acceleration) * Constant(NFS_AT(aiOneFifth)));
        }
        PerformanceLimiter::Update(
            reinterpret_cast<PerformanceLimiter*>(&speedLimit), RawWord(&update.speed), RawWord(&update.maximum),
            RawWord(&acceleration), update.stepWord);
        const unsigned limited = RawWord(&speedLimit);
        __builtin_memcpy(&update.maximum, &limited, sizeof limited);
    }
    CapSeek(update.seek, update.speed, update.maximum);
}

void AIActionPursuitOffRoad::BlendSteering(SteeringUpdate& update) {
    void* const ai = vehicleAI;
    void* const neighbours = TableOf<VehicleAITab>(ai).neighbours(ai);
    Named<Separation>(&FlockSteering::AccumulateSeparation)(update.separation, vehicle,
                                          neighbours, 0x402ccccdu, 0x40a9999au);
    UpdateRoadAffinity(update.affinity);
    ProjectSteering(update.seek, update.separation, update.avoid,
                    update.affinity, update.steer);
    void* const body = rigidBody;
    const float* const velocity = TableOf<BodyTab>(body).velocity(body);
    float curve[4];
    MeasureVelocity(velocity, curve[0]);
    MeasureSteering(update.steer, curve[1]);
    SlowForCurve(update.steer, velocity, curve);
}

void AIActionPursuitOffRoad::ApplyDriveCommands(SteeringUpdate& update) {
    const PursuitDriveRuntime runtime{
        this,
        [](void* context, float desired) {
            auto* action = static_cast<AIActionPursuitOffRoad*>(context);
            void* const ai = action->vehicleAI;
            TableOf<VehicleAITab>(ai).desiredSpeed(ai, __builtin_bit_cast(unsigned, desired));
        },
        [](void* context) -> const float* {
            auto* action = static_cast<AIActionPursuitOffRoad*>(context);
            void* const body = action->rigidBody;
            return TableOf<BodyTab>(body).position(body);
        },
        [](void* context, const float* destination) {
            auto* action = static_cast<AIActionPursuitOffRoad*>(context);
            void* const ai = action->vehicleAI;
            TableOf<VehicleAITab>(ai).destination(ai, destination);
        },
        [](void* context, unsigned mode) {
            auto* action = static_cast<AIActionPursuitOffRoad*>(context);
            void* const ai = action->vehicleAI;
            TableOf<VehicleAITab>(ai).mode(ai, mode);
        }};
    PublishPursuitDrive(update.steer, runtime);
}

void AIActionPursuitOffRoad::UpdateNos(SteeringUpdate& update) {
    const bool active = CountdownActive(nosCountdown);
    // Native loads the input owner after the countdown comparison.
    void* const controlsOwner = input;
    if (active) {
        asm volatile("flds %0\n\tfsubs %1\n\tfstps %0"
                     : "+m"(nosCountdown) : "m"(*update.elapsed) : "memory", "st");
        TableOf<InputTab>(controlsOwner).nos(controlsOwner, 0);
        return;
    }
    const auto* const controls = static_cast<const Controls*>(
        TableOf<InputTab>(controlsOwner).controls(controlsOwner));
    if (controls->nos == 0 && targetNos == 1 && update.lastNos == 0) {
        countdownWord = 0x3fc00000u;
        return;
    }
    void* const ai = vehicleAI;
    TableOf<VehicleAITab>(ai).useNos(ai);
}

struct OffRoadUpdateEntry {
    __attribute__((noipa)) static void Run(AIActionPursuitOffRoad* action,
                                          const volatile unsigned& elapsed) {
        action->UpdateArgument(elapsed);
    }
};
__attribute__((naked)) void NFS_THISCALL Update_427040(
    [[maybe_unused]] void* self, [[maybe_unused]] float elapsed) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tlea 8(%%esp),%%esp\n\tret $4"
                 : : "i"(&OffRoadUpdateEntry::Run));
    __builtin_unreachable();
}
}  // namespace nfs::ai
NFS_BIND_CODE(0x00427040, nfs::ai::Update_427040);
NFS_DIAGNOSTIC_CODE(0x00427040, nfs::ai::Update_427040);
