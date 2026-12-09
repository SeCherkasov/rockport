#pragma once
#include "core/original.h"
#include "game/camera/controllers/camera_binding_access.h"
#include "game/message/queues/actionqueue.h"
#include <cstddef>

namespace nfs::camera {
struct CameraMover;
struct __attribute__((may_alias)) DebugCameraPoseArguments {
    void* volatile basis;
    void* volatile position;
};

// Native CDActionDebug, named by table895204 and its 2C8h pooled allocation.
// The pose interface is an adjusted receiver at +1C, not the whole action.
struct __attribute__((may_alias)) CDActionDebug {
    volatile unsigned table;
    unsigned char comList[0x14];
    unsigned unknown18;
    volatile unsigned poseInterfaceTable;
    message::ActionQueue queue;
    CameraMover* volatile mover;
    CameraBindingKey key;
    volatile unsigned char requested;
    unsigned char unknown2C1[7];

    static CDActionDebug* Construct(CDActionDebug*, void* const volatile& parameters);
    static CDActionDebug* Make(void* const volatile& parameters);
    static CDActionDebug* Delete(CDActionDebug*, const volatile unsigned& flags);
    void Destroy();
    void DrainActions();
    unsigned char ReadPose(DebugCameraPoseArguments& incoming);

    void CaptureBinding(void* source);
    void SeedMover(void* source, float* eye, float* target);
};
static_assert(sizeof(CDActionDebug) == 0x2c8);
static_assert(offsetof(CDActionDebug, poseInterfaceTable) == 0x1c);
static_assert(offsetof(CDActionDebug, queue) == 0x20);
static_assert(offsetof(CDActionDebug, mover) == 0x2ac);
static_assert(offsetof(CDActionDebug, key) == 0x2b0);
static_assert(offsetof(CDActionDebug, requested) == 0x2c0);
static_assert(sizeof(DebugCameraPoseArguments) == 8);

void* __attribute__((naked,noipa)) NFS_THISCALL ConstructDebugCameraAction(void*,void*);
void* __attribute__((naked,noipa)) MakeDebugCameraAction(void*);
void* __attribute__((naked,noipa)) NFS_THISCALL DeleteDebugCameraAction(void*,unsigned);
void* __attribute__((naked,noipa)) NFS_THISCALL DeleteDebugCameraPoseInterface(void*,unsigned);
void NFS_THISCALL DestroyDebugCameraAction(CDActionDebug*);
void NFS_THISCALL UpdateDebugCameraAction(CDActionDebug*,unsigned);
unsigned char __attribute__((naked,noipa)) NFS_THISCALL ReadDebugCameraPose(void*,void*,void*);
CameraMover* NFS_THISCALL GetDebugCameraMover(CDActionDebug*);
void NFS_THISCALL ResetDebugCameraAction(CDActionDebug*);
void NFS_STDCALL SetDebugCameraSpecial(unsigned);
} // namespace nfs::camera
