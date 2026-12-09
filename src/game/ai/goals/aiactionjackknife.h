#pragma once
#include <cstddef>
#include "core/original.h"
namespace nfs::ai {
struct __attribute__((may_alias)) AIActionJackKnife {
    volatile unsigned table; unsigned unk04; volatile unsigned secondaryTable;
    unsigned char unk0c[0x24]; void* volatile owner; unsigned char unk34[0x14];
    void* volatile actor; void* volatile target; void* volatile controls;
    void* volatile vehicle; void* volatile subscription; volatile float elapsed;
    volatile unsigned char pendingMessage; volatile unsigned char eventSent;
    unsigned char unk62[2];
    static AIActionJackKnife* Construct(void*,void* const*,unsigned);
    void* Destroy();
    void* Delete(const volatile unsigned&);
    unsigned Rebind(const volatile unsigned&);
    unsigned OnMessage(void* const volatile&,unsigned incomingReply);
    unsigned Update(volatile unsigned& actualStep);
    unsigned CanBeAttempted();
private:
    struct Construction; struct Destruction; struct UpdateState; struct AttemptState;
    static void ConstructBody(void*); static void UnwindConstruction(void*);
    static void DestroyBody(void*); static void UnwindDestruction(void*);
    void BindInterfaces(Construction&); void SubscribeToActor();
    static void UpdateBody(void*); static void UnwindUpdate(void*);
    bool AdvanceTimer(UpdateState&); void EmitFirstEvent(UpdateState&);
    void* CaptureEventPoint(UpdateState&); void BuildEventPacket(UpdateState&,void*);
    unsigned ApplyRecoveryControls(); unsigned LimitTarget(UpdateState&,unsigned);
    void CaptureBodies(AttemptState&); void CaptureMotion(AttemptState&);
    unsigned CompareApproach(AttemptState&);
};
static_assert(sizeof(AIActionJackKnife)==0x64);
static_assert(offsetof(AIActionJackKnife,owner)==0x30);
static_assert(offsetof(AIActionJackKnife,actor)==0x48);
static_assert(offsetof(AIActionJackKnife,target)==0x4c);
static_assert(offsetof(AIActionJackKnife,controls)==0x50);
static_assert(offsetof(AIActionJackKnife,subscription)==0x58);
static_assert(offsetof(AIActionJackKnife,elapsed)==0x5c);
static_assert(offsetof(AIActionJackKnife,pendingMessage)==0x60);
static_assert(offsetof(AIActionJackKnife,eventSent)==0x61);
void* NFS_THISCALL ConstructJackKnife_421cf0(void*,void* const*,unsigned);
unsigned NFS_THISCALL MessageJackKnife_407390(void*,void*);
}
