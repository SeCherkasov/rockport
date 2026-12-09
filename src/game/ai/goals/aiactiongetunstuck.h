#pragma once
#include <cstddef>
#include "core/original.h"
namespace nfs::ai {
struct __attribute__((may_alias)) AIActionGetUnstuck {
    volatile unsigned table;
    unsigned unk04;
    volatile unsigned secondaryTable;
    unsigned char unk0c[0x24];
    void* volatile owner;
    unsigned char unk34[8];
    void* volatile gate;
    void* volatile driver;
    unsigned priority;
    volatile unsigned rememberedPlace[3];
    volatile float elapsed;
    void* volatile meter;

    static AIActionGetUnstuck* Construct(void*,void* const*,unsigned);
    static void* Create(const unsigned& actualOwner);
    void* Destroy();
    void* Delete(const unsigned& actualFlags);
    unsigned Rebind(const unsigned* kind);
    unsigned IsIdle();
    unsigned Update();
    unsigned CanBeAttempted(const volatile unsigned& actualStep);
private:
    struct Attempt;
    void ReadPose(Attempt&);
    bool ReadAttemptMeters(Attempt&);
    void MeasureElapsedAndTravel(Attempt&,const volatile unsigned& actualStep);
    unsigned Recover(Attempt&);
    unsigned RememberPlace(Attempt&,const volatile unsigned& actualStep);
};
static_assert(sizeof(AIActionGetUnstuck)==0x5c);
static_assert(offsetof(AIActionGetUnstuck,secondaryTable)==8);
static_assert(offsetof(AIActionGetUnstuck,owner)==0x30);
static_assert(offsetof(AIActionGetUnstuck,gate)==0x3c);
static_assert(offsetof(AIActionGetUnstuck,driver)==0x40);
static_assert(offsetof(AIActionGetUnstuck,rememberedPlace)==0x48);
static_assert(offsetof(AIActionGetUnstuck,elapsed)==0x54);
static_assert(offsetof(AIActionGetUnstuck,meter)==0x58);
void* NFS_THISCALL ConstructGetUnstuck_41fce0(void*,void* const*,unsigned);
}
