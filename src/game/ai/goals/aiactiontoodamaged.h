#pragma once
#include <cstddef>
#include "game/ai/goals/too_damaged_action_interfaces.h"
namespace nfs::ai {
struct __attribute__((may_alias)) AIActionTooDamaged {
#if defined(__i386__)
    volatile unsigned table;
    unsigned unk04;
    volatile unsigned secondaryTable;
    unsigned char unk0c[0x24];
#endif
    void* volatile owner;
#if defined(__i386__)
    unsigned char unk34[0x14];
#endif
    void* volatile driver;
    void* volatile controls;

#if defined(__i386__)
    static AIActionTooDamaged* Construct(void*,void* const*,unsigned);
    static void* Create(const volatile unsigned& actualOwner);
    void* Destroy();
    void* Delete(const volatile unsigned& actualFlags);
    unsigned Rebind(const volatile unsigned* kind);
    unsigned Start();
#else
    unsigned ApplyBrakes();
#endif
    unsigned CanBeAttempted();
    unsigned Update(too_damaged::Slowdown&);
private:
#if defined(__i386__)
    struct Construction;
    static void ConstructBody(void*);
    static void UnwindConstruction(void*);
    void BindInterfaces(Construction&);
#endif
    void NeutralizeControls();
    unsigned ReadDriverState();
    unsigned MeasureSpeed(bool& low);
    void PrepareSlowdown(too_damaged::Slowdown&);
};
#if defined(__i386__)
static_assert(sizeof(AIActionTooDamaged)==0x50);
static_assert(offsetof(AIActionTooDamaged,secondaryTable)==8);
static_assert(offsetof(AIActionTooDamaged,owner)==0x30);
static_assert(offsetof(AIActionTooDamaged,driver)==0x48);
static_assert(offsetof(AIActionTooDamaged,controls)==0x4c);
#endif
}
