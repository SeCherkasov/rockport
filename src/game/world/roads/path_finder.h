#pragma once
#include "core/original.h"

#include <cstddef>

namespace nfs::world {

// The activity and its pending-search ring occupy the factory's 0x54 bytes.
struct PathFinder {
    unsigned field_0;
    unsigned char pad_4[0x4];
    unsigned field_8;
    unsigned char pad_c[0x20];
    unsigned field_2c;
    unsigned char pad_30[0x8];
    unsigned field_38;
    unsigned char pad_3c[0xc];
    void* field_48;
    void* field_4c;
    void* field_50;

    PathFinder* Initialize();
    void Destroy();
    static void* NFS_THISCALL Delete(void* storage, unsigned flags);
    static void* FactoryInterface();

    void Cancel(const void* source);
    void* FindPending(const void* source) const;
    void Service(float allowance);
    void ServiceArgument(const volatile float& allowance);
    void* Submit(void* source, const void* target, const float* heading,
                 const unsigned char* allowed);
    void* SubmitArguments(volatile unsigned* arguments);

private:
    struct Submission;
    static void ConstructAndLink(void* payload);
    static void ReleaseAllocation(void* payload);
    struct Lifetime;
    struct FactoryLifetime;
    void RestoreInterfaces();
    static void ConstructActivity(void* payload);
    static void DestroyActivity(void* payload);
    static void ReleaseCredit(void* payload);
    static void ReleaseRemaining(void* payload);
    static void CreateSingleton(void* payload);
    static void ReleaseFactoryAllocation(void* payload);
};

static_assert(offsetof(PathFinder, field_0) == 0x0);
static_assert(offsetof(PathFinder, field_8) == 0x8);
static_assert(offsetof(PathFinder, field_2c) == 0x2c);
static_assert(offsetof(PathFinder, field_38) == 0x38);
static_assert(offsetof(PathFinder, field_48) == 0x48);
static_assert(offsetof(PathFinder, field_4c) == 0x4c);
static_assert(offsetof(PathFinder, field_50) == 0x50);
static_assert(sizeof(PathFinder) == 0x54);

}  // namespace nfs::world
