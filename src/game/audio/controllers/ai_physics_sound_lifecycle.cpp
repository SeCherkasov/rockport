#include "game/audio/controllers/ai_physics_sound_detail.h"
#include "game/memory/allocation/heap.h"
#include "platform/runtime_cleanup.h"

namespace nfs::audio {
using namespace aiphysicsdetail;
namespace {
void DestroyPhysics(void* payload) {
    static_cast<AIPhysicsSoundController*>(payload)->physics.Destroy();
}
void DestroyState(void* payload) {
    static_cast<AIPhysicsSoundController*>(payload)->stateManager.Destroy();
}
struct Construction { AIPhysicsSoundController* self; volatile bool physicsReady; };
void ConstructAI(void* payload) {
    auto& lifetime = *static_cast<Construction*>(payload);
    auto& self = *lifetime.self;
    self.physics.Construct();
    lifetime.physicsReady = true;
    self.physics.base.vtable = NFS_AT_INT(rdata_00896D2C);
    self.stateManager.Construct();
    self.physics.surface = 2;
    self.physics.previousSurface = 2;
    self.modeSource = nullptr;
    Store(self.phaseModulation, 0);
    self.phaseAngle = 0;
    self.stableGearCount = 0;
    self.gearChanges = 0;
    Store(self.acceleration, 0);
    self.unk_268 = 0;
    self.shifting = 0;
    lifetime.physicsReady = false;
}
void UnwindAI(void* payload) {
    auto& lifetime = *static_cast<Construction*>(payload);
    if (lifetime.physicsReady) {
        lifetime.physicsReady = false;
        lifetime.self->physics.Destroy();
    }
}
}
AIPhysicsSoundController* AIPhysicsSoundController::Construct() {
    Construction lifetime{this, false};
    platform::RunWithRuntimeCleanup(ConstructAI, UnwindAI, &lifetime);
    return this;
}
void AIPhysicsSoundController::Destroy() {
    physics.base.vtable = NFS_AT_INT(rdata_00896D2C);
    platform::RunWithRuntimeCleanup(DestroyState, DestroyPhysics, this);
}
AIPhysicsSoundController* AIPhysicsSoundController::Delete(const volatile unsigned& flags) {
    Destroy();
    const auto& byte = reinterpret_cast<const volatile unsigned char&>(flags);
    if ((byte & 1u) != 0 && this != nullptr) memory::HeapFree(this);
    return this;
}
unsigned AIPhysicsSoundController::AttachSource(unsigned* source) {
    return physics.AttachSource(source);
}
void AIPhysicsSoundController::Configure() {
    physics.Configure();
    stateManager.Initialize(reinterpret_cast<unsigned>(this));
    Store(response, 0x40900000);
}
void AIPhysicsSoundController::RememberModeSource(void* source) {
    void* const answer = Slot<void* NFS_THISCALL(void*)>(source, 4)(source);
    if (((At<unsigned>(answer, 0) >> 4) & 0xfffu) == 2) modeSource = source;
}
unsigned AIPhysicsSoundController::ClassifySource(unsigned flag) {
    return (flag != 0 ? 0xfffffffdu : 0u) + 2u;
}
float AIPhysicsSoundController::StateAcceleration() const {
    return static_cast<const volatile float&>(stateManager.triggers[2].samples.mean);
}
}  // namespace nfs::audio
