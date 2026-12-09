#pragma once

#if defined(__x86_64__)
#include "game/sim/native_system.h"
#include <cstdint>
namespace nfs::sim {
struct SimSystem {
    const NativeSimulationServices* services;
    unsigned baseStepBits = 0;
    unsigned stepBits = 0;
    float timeScale = 1.0f;
    int mode = 0;
    NativeSystemController* controller = nullptr;
    unsigned char inputPaused = 0;
    void* worldTask = nullptr;
    void* dynamicsTask = nullptr;
    void* dynamicsFinishTask = nullptr;
    void* modelTask = nullptr;

    void Update();
    static void UpdateCurrent();
    static void DispatchFrame();
    void FetchCameras();
    void PauseInput(unsigned char);
    unsigned char OnTask(void*, void*);
    void RunAllTasks(unsigned carriedBits);
    static float TaskFrameSeconds();
    static void ResetTaskFrameClock();
    void ReleaseController();
private:
    void UpdateController();
    void ExecuteDynamics(void* const volatile&);
    void ExecuteWorld(unsigned);
    void ExecuteModels(unsigned);
    void FinishDynamics();
    unsigned char OnTaskArgument(void*, void* const volatile&);
};
}
#else
#include "core/original.h"

#include <cstddef>
#include "game/attrib/instances/attrib.h"
#include "game/sim/interface_registry.h"

namespace nfs::sim {
struct SimTask;
struct SystemTaskArguments;
struct SystemTaskReply;
struct SimSystem {
    static SimSystem* NFS_THISCALL Delete(SimSystem* self, unsigned flags);
    static SimSystem* Construct(void* storage);
    void Destroy();
    void Update();
    static void UpdateCurrent();
    static void DispatchFrame();
    void FetchCameras();
    void PauseInput(unsigned char paused);
    unsigned char OnTask(void* which, void* subject);
    void RunAllTasks(unsigned carriedBits);
    static float TaskFrameSeconds();
    static void ResetTaskFrameClock();
    // Float inputs stay encoded until their ordered x87 comparisons and stores.
    unsigned AddTaskEncoded(const unsigned* key, unsigned levelBits,
                            unsigned receiver, unsigned rateBits, unsigned flags);

    unsigned vtable;
    void* interfaces;
    InterfaceRegistry interfaceRegistry;
    unsigned baseStepBits;
    unsigned stepBits;
    float unk_20;
    float timeScale;
    void* scheduledTask;
    int mode;
    unsigned scheduledMessageKey;
    SimSystem* scheduledMessageOwner;
    void* controller;
    unsigned char inputPaused;
    unsigned char unk_3d[3];
    union { unsigned worldTask; unsigned task40; };
    union { unsigned dynamicsTask; unsigned task44; };
    union { unsigned dynamicsFinishTask; unsigned task48; };
    union { unsigned modelTask; unsigned task4c; };
    attrib::CollectionHandle attributes;
    unsigned firstCamera[4];
    unsigned secondCamera[4];
    unsigned firstCameraSubject;
    unsigned secondCameraSubject;
    unsigned unk_8c;

private:
    void UpdateController();
    void ReleaseController();
    void ExecuteDynamics(void* const volatile& subject);
    void ExecuteWorld(unsigned amountBits);
    void ExecuteModels(unsigned amountBits);
    void FinishDynamics();
    void RegisterBuiltinTasks();
    void CancelBuiltinTasks();
    void InitializeSubsystems();
    void ShutdownSubsystems();
    void AttachScheduledUpdate();
    void DetachScheduledUpdate();
    void ShutdownRuntime();
    friend struct SystemTaskExecutionEntry;
    unsigned char OnTaskArgument(void* which, void* const volatile& subject);
    friend struct SystemTaskRegistrationEntry;
    unsigned AddTaskArguments(SystemTaskArguments& arguments, SystemTaskReply& reply);
    static unsigned NormalizeTaskInputs(SystemTaskArguments& arguments, SystemTaskReply& reply);
    bool FindTaskPriority(SystemTaskArguments& arguments, SystemTaskReply& reply,
                          unsigned& priority) const;
    unsigned ConstructRegisteredTask(unsigned priority, unsigned selectedLevel,
                                      SystemTaskArguments& arguments, SystemTaskReply& reply);
};
static_assert(sizeof(SimSystem) == 0x90);
static_assert(offsetof(SimSystem, interfaces) == 4);
static_assert(offsetof(SimSystem, interfaceRegistry) == 8);
static_assert(offsetof(SimSystem, baseStepBits) == 0x18);
static_assert(offsetof(SimSystem, stepBits) == 0x1c);
static_assert(offsetof(SimSystem, timeScale) == 0x24);
static_assert(offsetof(SimSystem, scheduledTask) == 0x28);
static_assert(offsetof(SimSystem, scheduledMessageOwner) == 0x34);
static_assert(offsetof(SimSystem, controller) == 0x38);
static_assert(offsetof(SimSystem, inputPaused) == 0x3c);
static_assert(offsetof(SimSystem, worldTask) == 0x40);
static_assert(offsetof(SimSystem, dynamicsTask) == 0x44);
static_assert(offsetof(SimSystem, dynamicsFinishTask) == 0x48);
static_assert(offsetof(SimSystem, modelTask) == 0x4c);
static_assert(offsetof(SimSystem, task40) == 0x40);
static_assert(offsetof(SimSystem, attributes) == 0x50);
static_assert(offsetof(SimSystem, firstCamera) == 0x64);
static_assert(offsetof(SimSystem, secondCamera) == 0x74);
static_assert(offsetof(SimSystem, firstCameraSubject) == 0x84);
static_assert(offsetof(SimSystem, unk_8c) == 0x8c);
}
#endif
