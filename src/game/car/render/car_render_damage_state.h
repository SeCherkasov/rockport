#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::car {
using CarDamageWord = unsigned __attribute__((may_alias));
struct CarDamageRenderer;

struct __attribute__((may_alias)) CarDamagePartVariant {
    volatile CarDamageWord nameHash;
    volatile CarDamageWord resolvedIndex;
    unsigned unk_08;
};
static_assert(sizeof(CarDamagePartVariant) == 12);

// Borrowed damage-facing view of CarRenderInfo, with no resource ownership.
struct __attribute__((may_alias)) CarRenderDamageState {
    unsigned char unk_00[0x40];
    CarDamageRenderer* volatile renderer;
    unsigned char unk_44[0x298];
    CarDamagePartVariant partVariants[7];
    unsigned char unk_330[0x1470];
    volatile CarDamageWord reportedDamage;
    unsigned char unk_17a4[0x24];
    volatile CarDamageWord appliedPlayerDamage;

    void Apply(const volatile CarDamageWord* damage);
    void ApplyPlayer(const volatile CarDamageWord* damage);

private:
    void UpdatePartVisibility(const volatile CarDamageWord* damage);
    void UpdatePartVariants(const volatile CarDamageWord* damage);
};
static_assert(offsetof(CarRenderDamageState, renderer) == 0x40);
static_assert(offsetof(CarRenderDamageState, partVariants) == 0x2dc);
static_assert(offsetof(CarRenderDamageState, partVariants) +
              6 * sizeof(CarDamagePartVariant) == 0x324);
static_assert(offsetof(CarRenderDamageState, reportedDamage) == 0x17a0);
static_assert(offsetof(CarRenderDamageState, appliedPlayerDamage) == 0x17c8);
static_assert(sizeof(CarRenderDamageState) == 0x17cc);

void NFS_THISCALL UpdateCarRenderDamage(CarRenderDamageState* self,
                                       const volatile CarDamageWord* damage);
void NFS_THISCALL ApplyPlayerCarDamage(CarRenderDamageState* self,
                                      const volatile CarDamageWord* damage);
}  // namespace nfs::car
