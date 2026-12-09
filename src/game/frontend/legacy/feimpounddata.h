#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::frontend {

// FEImpoundData, as its methods read it. Offsets are from the bodies at
// 0x0056F610, 0x0056F6A0, 0x0056F6C0; no allocation extent is established.
struct FEImpoundData {
    unsigned char field_0;
    signed char field_1;
    unsigned char field_2;
    unsigned char field_3;
    signed char field_4;
    unsigned char field_5;
    unsigned short field_6;

    static void NFS_THISCALL Initialize(FEImpoundData* self);
    static bool NFS_THISCALL CanAdvance(FEImpoundData* self);
    static void NFS_THISCALL Advance(FEImpoundData* self);
    static void NFS_THISCALL Enter(FEImpoundData* self, unsigned char state);
    static void NFS_THISCALL ClearTransition(FEImpoundData* self);
    static bool NFS_THISCALL StepTransition(FEImpoundData* self);
    static bool NFS_THISCALL NotifyBusted(FEImpoundData* self);
    static bool NFS_THISCALL NotifyEvade(FEImpoundData* self);
};

static_assert(offsetof(FEImpoundData, field_0) == 0x0);
static_assert(offsetof(FEImpoundData, field_1) == 0x1);
static_assert(offsetof(FEImpoundData, field_4) == 0x4);
static_assert(offsetof(FEImpoundData, field_2) == 0x2);
static_assert(offsetof(FEImpoundData, field_3) == 0x3);
static_assert(offsetof(FEImpoundData, field_5) == 0x5);
static_assert(offsetof(FEImpoundData, field_6) == 0x6);

}  // namespace nfs::frontend
