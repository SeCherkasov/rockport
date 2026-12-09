#if defined(__x86_64__)
#include "game/audio/controllers/physics_sound_controller.h"
namespace nfs::audio {
void PhysicsSoundController::Update(volatile unsigned& stepWord) { UpdatePhysicsSound(*this, stepWord); }
math::Calculation PhysicsSoundController::SmoothedSlip() const { return followedSlip; }
}
#else
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/sim/cinematic_storage.h"
#include "game/audio/controllers/physics_sound_detail.h"

namespace nfs::math {
float ClampToMargin(float, float, float);
long double BezierAt(float, const void*);
}
namespace nfs::attrib {
void* NFS_THISCALL GetValuePtr(void*, unsigned, int);
void* DefaultValuePtr(unsigned);
}
namespace nfs::audio {
void NFS_THISCALL Step_4c80c0(void*, float, float);
using namespace physicsdetail;
namespace {
// Native 4c8985 leaves the second Step word pending across feed+28.
// The stable frame also describes unwinding while that packet is incomplete.
__attribute__((noinline, optimize("no-omit-frame-pointer")))
void StepFromFeed(PhysicsSoundController* controller, void* feed) {
    asm volatile(
        "mov %[controller],%%esi\n\t"
        "mov %[feed],%%ecx\n\t"
        "mov (%%ecx),%%eax\n\t"
        "push $0\n\tcall *40(%%eax)\n\t"
        "push %%ecx\n\tfstps (%%esp)\n\t"
        "mov %%esi,%%ecx\n\tcall %P[step]\n\t"
        : : [controller] "m"(controller), [feed] "m"(feed),
            [step] "i"(&Step_4c80c0)
        : "eax", "ecx", "edx", "esi", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
}

void PhysicsSoundController::CapturePhysicalState() {
    previousSurface = surface;
    surface = At<unsigned>(At<void*>(base.owner, 0x34), 0x1f0);
    Store(previousSlip, Bits(slip));
}

void PhysicsSoundController::UpdateSlip(const volatile unsigned& stepWord) {
    void* const record = At<void*>(base.owner, 0x34);
    long double next;
    if (At<int>(record, 0x258) != 2) {
        next = Wide(At<float>(record, 0x1e0)) * Constant(NFS_AT(earlySharedFloatHundred));
    } else {
        const float sample = static_cast<float>(
            Wide(At<float>(record, 0x254)) - previousWheelSample);
        wheelAverage.Record(Bits(sample));
        Store(previousWheelSample,
              At<unsigned>(At<void*>(base.owner, 0x34), 0x254));
        Slot<void NFS_THISCALL(void*)>(&wheelAverage, 4)(&wheelAverage);
        if (Wide(wheelAverage.mean) > Constant(NFS_AT(earlySharedFloatNegativeOne)) &&
            Wide(slipTimer) < Constant(NFS_AT(sharedFloatZero))) {
            next = math::ClampToMargin(slip, 100.0f, 50.0f);
        } else {
            if (Wide(wheelAverage.mean) < Constant(NFS_AT(sharedFloatZero)))
                slipTimer = 0.5f;
            // 4c8800 reads the actual original step only after both Average calls.
            slipTimer = static_cast<float>(
                Wide(slipTimer) - __builtin_bit_cast(float, static_cast<unsigned>(stepWord)));
            const float old = slip;
            const long double up = Wide(old) + Constant(NFS_AT(earlySharedFloatFifty));
            if (Wide(Constant(NFS_AT(sharedFloatZero))) > up) next = up;
            else {
                const long double down = Wide(old) - Constant(NFS_AT(earlySharedFloatFifty));
                if (Wide(Constant(NFS_AT(sharedFloatZero))) < down) next = down;
                else next = Constant(NFS_AT(sharedFloatZero));
            }
        }
    }
    // Native 4c8858 publishes F32, then reloads it before latch/follow.
    // Keep inlining from forwarding the unrounded x87 value to those stages.
    asm volatile("fstps %0" : "=m"(slip) : "t"(next) : "st", "memory");
}

void PhysicsSoundController::UpdateSlidingLatch() {
    const unsigned char latched = sliding;
    if (Wide(slip) > Constant(NFS_AT(rdata_00896484))) {
        if (latched == 0) {
            sliding = 1;
            slideStartedAt = At<unsigned>(base.car, 0x3c);
        }
    } else if (latched != 0) {
        sliding = 0;
        slideStoppedAt = At<unsigned>(base.car, 0x3c);
    }
}

void PhysicsSoundController::FollowSlip() {
    const float held = followedSlip;
    const float current = slip;
    const long double upper = Wide(held) + Constant(NFS_AT(earlySharedFloatHundred));
    long double next = current;
    if (Wide(current) > upper) next = upper;
    else {
        const long double lower = Wide(held) - Constant(NFS_AT(earlySharedFloatHundred));
        if (Wide(current) < lower) next = lower;
    }
    followedSlip = static_cast<float>(next);
}

void PhysicsSoundController::UpdateTorque() {
    void* const owner = base.owner;
    const float torque = At<float>(At<void*>(owner, 0x34), 0x1dc);
    float shaped = torque;
    if (At<int>(owner, 0x14) == 2) {
        void* data = attrib::GetValuePtr(
            static_cast<unsigned char*>(base.car) + 0xd0, 0x07e3c833, 0);
        if (data == nullptr) data = attrib::DefaultValuePtr(0x40);
        torqueSpline = data;
        if (data != nullptr) shaped = static_cast<float>(math::BezierAt(torque, data));
    }
    torqueLevel = static_cast<float>(Wide(shaped) * Constant(NFS_AT(sharedFloat9000)) +
                                    Constant(NFS_AT(rdata_00896480)));
}

bool PhysicsSoundController::DispatchScript(const volatile unsigned& stepWord) {
    using Ask = unsigned char NFS_THISCALL(void*);
    using Get = void* NFS_THISCALL(void*);
    void* const manager = Global<void*>(::nfs::sim::CinematicDirectorAddress());
    if (manager != nullptr && Slot<Ask>(manager, 0x3c)(manager) != 0) {
        void* const first = Global<void*>(::nfs::sim::CinematicDirectorAddress());
        if (Slot<Get>(first, 0x4c)(first) != nullptr) {
            void* const again = Global<void*>(::nfs::sim::CinematicDirectorAddress());
            void* const feed = Slot<Get>(again, 0x4c)(again);
            StepFromFeed(this, feed);
            return true;
        }
    } else if (Global<const int>(NFS_AT(bss_00911EF0)) != 0 &&
               At<int>(base.owner, 0x14) == 3) {
        Step_4c80c0(this, 0.0f,
                   __builtin_bit_cast(float, static_cast<unsigned>(stepWord)));
        return true;
    }
    return false;
}

void PhysicsSoundController::PublishSound(volatile unsigned& stepWord) {
    Store(At<float>(base.car, 0x60), Bits(followedSlip));
    Store(At<float>(base.car, 0x64), Bits(torqueLevel));
    void* const sound = base.car;
    // 4c89e1 overlays the physical input with the widened latch word.
    const unsigned latch = sliding;
    stepWord = latch;
    At<unsigned char>(sound, 0x68) = latch != 0 ? 1 : 0;
    At<unsigned>(base.car, 0x6c) = surface;
    Store(At<float>(base.car, 0x70), Bits(slip));
}

void PhysicsSoundController::Update(volatile unsigned& stepWord) {
    CapturePhysicalState();
    UpdateSlip(stepWord);
    UpdateSlidingLatch();
    FollowSlip();
    UpdateTorque();
    if (!DispatchScript(stepWord)) PublishSound(stepWord);
}
}  // namespace nfs::audio
#endif
