#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::frontend {

// FEInfractionsData, as its methods read it. Offsets are from the bodies at
// 0x0056F410; the size is not known (no constructor read).
struct FEInfractionsData {
    unsigned short field_0;
    unsigned short field_2;
    unsigned short field_4;
    unsigned short field_6;
    unsigned short field_8;
    unsigned short field_a;
    unsigned short field_c;
    unsigned short field_e;

    static void* NFS_THISCALL SetFromMask(FEInfractionsData* self, unsigned char flags);

    static unsigned NFS_THISCALL Total(const FEInfractionsData* self);
    static void NFS_THISCALL AddCounters(
        FEInfractionsData* self, const FEInfractionsData* source);
    static unsigned short NFS_THISCALL CounterForMask(
        const FEInfractionsData* self, unsigned mask);

private:
    void ClearCounters();
    void ApplyMaskBits(unsigned char flags);
};

static_assert(offsetof(FEInfractionsData, field_0) == 0x0);
static_assert(offsetof(FEInfractionsData, field_2) == 0x2);
static_assert(offsetof(FEInfractionsData, field_4) == 0x4);
static_assert(offsetof(FEInfractionsData, field_6) == 0x6);
static_assert(offsetof(FEInfractionsData, field_8) == 0x8);
static_assert(offsetof(FEInfractionsData, field_a) == 0xa);
static_assert(offsetof(FEInfractionsData, field_c) == 0xc);
static_assert(offsetof(FEInfractionsData, field_e) == 0xe);

}  // namespace nfs::frontend
