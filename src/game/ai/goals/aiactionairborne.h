#pragma once
#include <cstddef>
#include "core/original.h"
namespace nfs::ai {
struct __attribute__((may_alias)) AIActionAirborne {
#if defined(__i386__)
    volatile unsigned table;
    unsigned unk04;
    volatile unsigned secondaryTable;
    unsigned char unk0c[0x24];
    void* volatile owner;
    unsigned char unk34[0x14];
#endif
    void* volatile body;
    void* volatile controls;
    void* volatile eligibility;
    volatile unsigned char airborne;
#if defined(__i386__)
    unsigned char unk55[3];
#endif
    volatile float elapsed;

#if defined(__i386__)
    static AIActionAirborne* Construct(void*,void* const*,unsigned);
    static void* Create(const volatile unsigned& actualOwner);
    void* Destroy();
    void* Delete(const volatile unsigned& actualFlags);
    unsigned Rebind(const volatile unsigned* kind);
#endif
    unsigned IsIdle() const;
    unsigned Update();
    unsigned CanBeAttempted(const volatile unsigned& actualStep);
private:
#if defined(__i386__)
    void BindInterfaces(void* const* record);
#endif
    bool ReadEligibility(unsigned& reply) const;
    bool AccumulateAirborneTime(unsigned& reply,const volatile unsigned& actualStep);
    void NeutralizeControls();
    unsigned RefreshGroundContact();
#if defined(__i386__)
    struct Construction;
    static void ConstructBody(void*);
    static void UnwindConstruction(void*);
#endif
};
#if defined(__i386__)
static_assert(sizeof(AIActionAirborne)==0x5c);
static_assert(offsetof(AIActionAirborne,secondaryTable)==8);
static_assert(offsetof(AIActionAirborne,owner)==0x30);
static_assert(offsetof(AIActionAirborne,body)==0x48);
static_assert(offsetof(AIActionAirborne,controls)==0x4c);
static_assert(offsetof(AIActionAirborne,eligibility)==0x50);
static_assert(offsetof(AIActionAirborne,airborne)==0x54);
static_assert(offsetof(AIActionAirborne,elapsed)==0x58);
#endif
}
