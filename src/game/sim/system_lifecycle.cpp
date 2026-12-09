#include "game/sim/world_update_name.h"
#include "game/memory/legacy/memory.h"
#include "game/math/vectors/vector_constants.h"
#include "game/world/original_data/objects.h"
#include "game/sim/system.h"
#include "game/sim/object_lists.h"
#include "game/sim/tasks/task_queue.h"
#include "game/sim/scheduler.h"
#include "game/sim/schedule.h"
#include "core/hash.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/numeric_primitives.h"
#include "core/original_data/shared/objects.h"
#include "game/sim/original_data/objects.h"
#include <new>

namespace nfs::attrib {
struct Lookup_6ecb90;
template<class T> CollectionHandle* NFS_THISCALL HandleBindByKey(CollectionHandle*,unsigned,unsigned,void*);
}
namespace nfs::sim {
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
unsigned BaseVtable() { return ::nfs::shared::BaseInterfaceTableAddress(); }
unsigned SystemVtable() { return NFS_AT(rdata_008B05F4,__builtin_offsetof(copy::Rdata_008B05F4,field_0C)); }
void UnregisterBase(SimSystem* self) {
    self->vtable = BaseVtable();
    static_cast<InterfaceRegistry*>(self->interfaces)->Remove(self);
}
enum class LifetimeStage : int {
    Released = -1,
    Registry = 0,
    Registered = 1,
    Attributes = 2,
};
struct Lifetime {
    SimSystem* self;
    volatile LifetimeStage stage = LifetimeStage::Released;
};
// Ctor 8e1f3c and dtor 8e224c both unwind 2 -> 1 -> 0 -> -1.
void CleanupLifetime(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    if (state.stage >= LifetimeStage::Attributes) {
        state.stage = LifetimeStage::Registered;
        attrib::HandleRelease(&state.self->attributes);
    }
    if (state.stage >= LifetimeStage::Registered) {
        state.stage = LifetimeStage::Registry;
        UnregisterBase(state.self);
    }
    if (state.stage >= LifetimeStage::Registry) {
        state.stage = LifetimeStage::Released;
        state.self->interfaceRegistry.Release();
    }
}

}
void SimSystem::AttachScheduledUpdate() {
    Schedule* const schedule = CurrentScheduler()->workers[1];
    scheduledTask = reinterpret_cast<void*>(schedule->HandToLeast(
        0x522d67dbu, reinterpret_cast<unsigned>(&scheduledMessageKey), 0, 0, 0));
}

void SimSystem::DetachScheduledUpdate() {
    CurrentScheduler()->workers[1]->RemoveTask(scheduledTask);
}

void SimSystem::RegisterBuiltinTasks() {
    unsigned key = HashString(reinterpret_cast<const char*>(NFS_AT_INT(rdata_008B05F4)));
    dynamicsTask = AddTaskEncoded(&key, 0x3f800000u, reinterpret_cast<unsigned>(this), 0, 0);
    key = HashString(reinterpret_cast<const char*>(NFS_AT_INT(worldUpdateName)));
    worldTask = AddTaskEncoded(&key, 0x3f800000u, reinterpret_cast<unsigned>(this), 0, 0);
    key = HashString(reinterpret_cast<const char*>(NFS_AT_INT(rdata_008B05EC)));
    modelTask = AddTaskEncoded(&key, 0x3f800000u, reinterpret_cast<unsigned>(this), 0, 1);
    key = HashString(reinterpret_cast<const char*>(NFS_AT_INT(rdata_008B05EC)));
    dynamicsFinishTask = AddTaskEncoded(&key, 0x3f800000u, reinterpret_cast<unsigned>(this), 0, 0);
}

void SimSystem::CancelBuiltinTasks() {
    TaskQueue::CancelToken(dynamicsTask);
    TaskQueue::CancelToken(worldTask);
    TaskQueue::CancelToken(dynamicsFinishTask);
    TaskQueue::CancelToken(modelTask);
}

void SimSystem::ShutdownRuntime() {
    CollectObjectLists();
    TaskQueue::Collect();
    ShutdownObjectLists();
    TaskQueue::Shutdown();
}

SimSystem* SimSystem::Construct(void* storage) {
    auto* const self = ::new (storage) SimSystem;
    ResetTaskFrameClock();
    Lifetime operation{self};
    platform::RunWithRuntimeCleanup(
        [](void* payload) {
            auto& state = *static_cast<Lifetime*>(payload);
            SimSystem& self = *state.self;
            InterfaceRegistry::Initialize(&self.interfaceRegistry, 3u);
            state.stage = LifetimeStage::Registry;
            self.vtable = BaseVtable();
            self.interfaces = &self.interfaceRegistry;
            static_cast<InterfaceRegistry*>(self.interfaces)->Insert(CodeAddress(0x006e81c0u), &self);
            self.vtable = SystemVtable();
            // The scheduler step is transported as its original word.
            __builtin_memcpy(&self.baseStepBits,&CurrentScheduler()->step,4);
            self.unk_20 = 1.0f;
            self.timeScale = 1.0f;
            self.scheduledTask = reinterpret_cast<void*>(0xffffffffu);
            self.mode = 0;
            self.controller = nullptr;
            self.inputPaused = 0;
            state.stage = LifetimeStage::Registered;
            attrib::HandleBindByKey<attrib::Lookup_6ecb90>(&self.attributes,0xeec2271au,0,nullptr);
            self.unk_8c = 0;
            auto* const zeros = ::nfs::math::vectorConstants.zeroWords;
            // Native construction reads each copied-back word from its destination.
            for (unsigned index = 0; index < 4; ++index) self.secondCamera[index] = zeros[index];
            for (unsigned index = 0; index < 4; ++index) self.firstCamera[index] = self.secondCamera[index];
            self.secondCameraSubject = 0;
            self.firstCameraSubject = 0;
            self.stepBits = self.baseStepBits;
            self.scheduledMessageKey = 0x522d67dbu;
            self.scheduledMessageOwner = &self;
            state.stage = LifetimeStage::Attributes;
            self.AttachScheduledUpdate();
            self.InitializeSubsystems();
            self.RegisterBuiltinTasks();
            state.stage = LifetimeStage::Released;
        }, &CleanupLifetime, &operation);
    return self;
}
void SimSystem::Destroy() {
    Lifetime operation{this, LifetimeStage::Attributes};
    platform::RunWithRuntimeCleanup(
        [](void* payload) {
            auto& state = *static_cast<Lifetime*>(payload);
            SimSystem& self = *state.self;
            self.vtable = SystemVtable();
            self.ReleaseController();
            self.CancelBuiltinTasks();
            self.ShutdownRuntime();
            self.ShutdownSubsystems();
            self.DetachScheduledUpdate();
            state.stage = LifetimeStage::Registered;
            attrib::HandleRelease(&self.attributes);
            state.stage = LifetimeStage::Registry;
            UnregisterBase(&self);
            state.stage = LifetimeStage::Released;
            self.interfaceRegistry.Release();
        }, &CleanupLifetime, &operation);
}
}
namespace nfs::world {
void* NFS_THISCALL SimSystem_SimSystem(void* self) { return sim::SimSystem::Construct(self); }
}
namespace nfs::ai {
void NFS_THISCALL Destruct_6f7da0(void* self) { static_cast<sim::SimSystem*>(self)->Destroy(); }
}
NFS_BIND_CODE(0x006f0c80,nfs::world::SimSystem_SimSystem);
NFS_DIAGNOSTIC_CODE(0x006f0c80,nfs::world::SimSystem_SimSystem);
NFS_BIND_CODE(0x006f7da0,nfs::ai::Destruct_6f7da0);
NFS_DIAGNOSTIC_CODE(0x006f7da0,nfs::ai::Destruct_6f7da0);

namespace nfs::sim {
SimSystem* NFS_THISCALL SimSystem::Delete(SimSystem* self, unsigned flags) {
    self->Destroy();
    if ((flags & 1) != 0 && self != nullptr) {
        memory::FastMemFree(memory::kFastMem, self, 0x90, nullptr);
    }
    return self;
}
}  // namespace nfs::sim

NFS_BIND_CODE(0x006f8cb0, nfs::sim::SimSystem::Delete);
NFS_DIAGNOSTIC_CODE(0x006f8cb0, nfs::sim::SimSystem::Delete);
