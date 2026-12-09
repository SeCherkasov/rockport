#if defined(__x86_64__)
#include "game/audio/controllers/ai_physics_sound_controller.h"
namespace nfs::audio { void AIPhysicsSoundController::Update(volatile unsigned& word) { UpdateAIPhysicsSound(*this,word); } }
#else
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/sim/cinematic_storage.h"
#include "game/audio/controllers/ai_physics_sound_detail.h"

namespace nfs::audio {
void NFS_THISCALL Step_4c80c0(void*, float, float);
using namespace aiphysicsdetail;
namespace {
// Native4C8C34: second Step argument remains pending through feed+28.
__attribute__((noinline, optimize("no-omit-frame-pointer")))
void StepFromAIFeed(AIPhysicsSoundController* controller, void* feed) {
    asm volatile("mov %[controller],%%esi\n\t"
                 "mov %[feed],%%ecx\n\t"
                 "mov (%%ecx),%%eax\n\t"
                 "push $0\n\tcall *40(%%eax)\n\t"
                 "push %%ecx\n\tfstps (%%esp)\n\t"
                 "mov %%esi,%%ecx\n\tcall %P[step]"
                 : : [controller] "m"(controller), [feed] "m"(feed),
                     [step] "i"(&Step_4c80c0)
                 : "eax", "ecx", "edx", "esi", "cc", "memory",
                   "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
}
void AIPhysicsSoundController::RecordRoadSpeed() {
    const int state = __builtin_bit_cast(int, stateManager.currentState);
    shifting = state == 5 || state == 6 ? 1 : 0;
    void* const record = At<void*>(physics.base.owner, 0x34);
    float sample;
    Publish(sample,
            Wide(At<float>(record, 0x1e0)) * Constant(NFS_AT_INT(earlySharedFloatHundred)));
    physics.wheelAverage.Record(Bits(sample));
    Slot<void NFS_THISCALL(void*)>(&physics.wheelAverage, 4)(&physics.wheelAverage);
    Store(physics.previousSlip, Bits(physics.slip));
    Publish(rpmStep, GenerateRPMDelta());
}
bool AIPhysicsSoundController::DispatchScript(unsigned heldStep) {
    using Ask = unsigned char NFS_THISCALL(void*);
    using Get = void* NFS_THISCALL(void*);
    void* const manager = Global<void*>(::nfs::sim::CinematicDirectorAddress());
    if (manager != nullptr && Slot<Ask>(manager, 0x3c)(manager) != 0) {
        void* const first = Global<void*>(::nfs::sim::CinematicDirectorAddress());
        if (Slot<Get>(first, 0x4c)(first) != nullptr) {
            void* const again = Global<void*>(::nfs::sim::CinematicDirectorAddress());
            void* const feed = Slot<Get>(again, 0x4c)(again);
            StepFromAIFeed(this, feed);
            return true;
        }
    } else if (Global<const int>(NFS_AT_INT(bss_00911EF0)) != 0) {
        Step_4c80c0(this, 0.0f, __builtin_bit_cast(float, heldStep));
        return true;
    }
    return false;
}
void AIPhysicsSoundController::PublishSound(volatile unsigned& incomingWord) {
    Store(At<float>(physics.base.car, 0x60), Bits(physics.followedSlip));
    Store(At<float>(physics.base.car, 0x64), Bits(physics.torqueLevel));
    const unsigned throttle = physics.sliding;
    void* const car = physics.base.car;
    incomingWord = throttle;
    At<unsigned char>(car, 0x68) =
        Wide(Constant(NFS_AT_INT(sharedFloatZero))) != static_cast<long double>(throttle) ? 1 : 0;
    At<unsigned>(physics.base.car, 0x6c) = physics.surface;
    Store(At<float>(physics.base.car, 0x70), Bits(physics.slip));
    void* const record = At<void*>(physics.base.owner, 0x34);
    At<unsigned>(record, 0x248) = At<unsigned>(physics.base.car, 0x74);
}
void AIPhysicsSoundController::Update(volatile unsigned& incomingWord) {
    // Native holds initial S4 in EBX throughout callbacks; physical S4 is scratch.
    const unsigned heldStep = incomingWord;
    stateManager.Update(heldStep);
    RecordRoadSpeed();
    UpdateAcceleration();
    const unsigned throttle = physics.sliding;
    incomingWord = throttle;
    Publish(physics.slip, static_cast<long double>(throttle) * Constant(NFS_AT_INT(earlySharedFloatHundred)));
    UpdateRPM();
    UpdateTorque();
    physics.previousSurface = physics.surface;
    UpdateGear();
    physics.previousSurface = physics.surface;
    UpdateGear();
    if (!DispatchScript(heldStep)) PublishSound(incomingWord);
}
}  // namespace nfs::audio
#endif
