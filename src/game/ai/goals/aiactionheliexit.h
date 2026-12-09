#pragma once
#include <cstddef>
#include "game/ai/goals/heli_exit_action_interfaces.h"
namespace nfs::ai {
struct __attribute__((may_alias)) AIActionHeliExit {
    volatile unsigned table;
    unsigned unk04;
    volatile unsigned secondaryTable;
    unsigned char unk0c[0x3c];
    void* volatile actor;
    void* volatile target;
    void* volatile body;
    void* volatile pilot;
    void* volatile unk58;
    volatile float elapsed;
    volatile unsigned char unk60;
    unsigned char unk61[3];
    heli_exit::Vector goal;
    volatile unsigned stage;

    static AIActionHeliExit* Construct(void*,void* const*,unsigned);
    static void* Create(const volatile unsigned& actualOwner);
    void* Destroy();
    void* Delete(const volatile unsigned& actualFlags);
    unsigned Start();
    unsigned Finish();
    unsigned Update(volatile unsigned& actualStep);
    unsigned IsIdle();
private:
    struct Construction;
    struct Motion;
    static void ConstructBody(void*);
    static void UnwindConstruction(void*);
    void BindInterfaces(void* const*);
    void AccumulateTime(const volatile unsigned&);
    void ReadMotion(Motion&);
    void AdvanceClimb(Motion&);
    void AdvanceRetreat(Motion&,volatile unsigned& actualStep);
    unsigned PublishCommands();
};
static_assert(sizeof(AIActionHeliExit)==0x74);
static_assert(offsetof(AIActionHeliExit,secondaryTable)==8);
static_assert(offsetof(AIActionHeliExit,actor)==0x48);
static_assert(offsetof(AIActionHeliExit,target)==0x4c);
static_assert(offsetof(AIActionHeliExit,body)==0x50);
static_assert(offsetof(AIActionHeliExit,pilot)==0x54);
static_assert(offsetof(AIActionHeliExit,unk58)==0x58);
static_assert(offsetof(AIActionHeliExit,elapsed)==0x5c);
static_assert(offsetof(AIActionHeliExit,unk60)==0x60);
static_assert(offsetof(AIActionHeliExit,goal)==0x64);
static_assert(offsetof(AIActionHeliExit,stage)==0x70);
}
