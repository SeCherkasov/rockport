#pragma once

#include "core/original.h"

#include <cstddef>

namespace nfs::net {

// CWebOfferUG2, as its methods read it. The words at +0x730 and +0x738 are
// each read with two types and stay At<> in the bodies. The size is
// not known here.
// Fields at +0x0, +0x8, +0xF0, +0x730, +0x734 are from the bodies at
// 0x00512270, 0x0078D2B0, 0x0078D2F0, 0x0078D330, 0x0078D370, 0x0078D3C0,
// 0x0078D430, 0x0078D4F0, 0x0078D5A0, 0x00791700, 0x00791780, 0x00793980
// (their `this` traced to this class in the original: constructor, table
// slot or caller).
struct CWebOfferUG2 {
    static void NoteLiteralDialog();

    // Default slots in both web offer vtables.
    static void NFS_THISCALL StartPromo(CWebOfferUG2*, unsigned);
    static void NFS_THISCALL StartCredit(CWebOfferUG2*, unsigned);
    static void NFS_THISCALL EndPromo(CWebOfferUG2*);
    static void NFS_THISCALL EndCredit(CWebOfferUG2*);

    unsigned field_0;
    void* field_4;
    unsigned* field_8;
    unsigned char pad_c[0xe4];
    unsigned char field_f0;
    unsigned char pad_f1[0x63f];
    unsigned field_730;
    unsigned field_734;
    unsigned char pad_738[0x4];
    void* field_73c;
    unsigned char field_740;
};

static_assert(offsetof(CWebOfferUG2, field_0) == 0x0);
static_assert(offsetof(CWebOfferUG2, field_4) == 0x4);
static_assert(offsetof(CWebOfferUG2, field_8) == 0x8);
static_assert(offsetof(CWebOfferUG2, field_f0) == 0xf0);
static_assert(offsetof(CWebOfferUG2, field_730) == 0x730);
static_assert(offsetof(CWebOfferUG2, field_734) == 0x734);
static_assert(offsetof(CWebOfferUG2, field_73c) == 0x73c);
static_assert(offsetof(CWebOfferUG2, field_740) == 0x740);

}  // namespace nfs::net
