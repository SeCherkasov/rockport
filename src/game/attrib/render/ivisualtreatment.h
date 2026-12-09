#pragma once

#include <cstddef>

#include "game/attrib/instances/attrib.h"

namespace nfs::attrib {

// IVisualTreatment, as its methods read it. Offsets and types are from the
// bodies at 0x0073DE50, 0x0073DEF0, 0x0073E2F0, 0x0074B8B0, 0x0074BC20,
// 0x0074C000; the size is not proven, so it is not asserted. +0x174..+0x17C
// and +0x1D8..+0x1E0 are read both as floats and as words and stay At<>.
struct IVisualTreatment {
    int field_0;
    unsigned char pad_4[0x8c];
    unsigned field_90;
    unsigned field_94;
    unsigned field_98;
    unsigned char pad_9c[0x4];
    unsigned field_a0;
    float field_a4;
    float field_a8;
    unsigned field_ac;
    unsigned char pad_b0[0xc0];
    unsigned field_170;
    unsigned char pad_174[0xc];
    unsigned field_180;
    CollectionHandle field_184;
    CollectionHandle field_198;
    CollectionHandle field_1ac;
    void* field_1c0;
    void* field_1c4;
    void* field_1c8;
    void* field_1cc;
    void* field_1d0;
    void* field_1d4;
    unsigned char pad_1d8[0xc];
    float field_1e4;
    unsigned field_1e8;
};

static_assert(offsetof(IVisualTreatment, field_0) == 0x0);
static_assert(offsetof(IVisualTreatment, field_90) == 0x90);
static_assert(offsetof(IVisualTreatment, field_94) == 0x94);
static_assert(offsetof(IVisualTreatment, field_98) == 0x98);
static_assert(offsetof(IVisualTreatment, field_a0) == 0xa0);
static_assert(offsetof(IVisualTreatment, field_a4) == 0xa4);
static_assert(offsetof(IVisualTreatment, field_a8) == 0xa8);
static_assert(offsetof(IVisualTreatment, field_ac) == 0xac);
static_assert(offsetof(IVisualTreatment, field_170) == 0x170);
static_assert(offsetof(IVisualTreatment, field_180) == 0x180);
static_assert(offsetof(IVisualTreatment, field_184) == 0x184);
static_assert(offsetof(IVisualTreatment, field_198) == 0x198);
static_assert(offsetof(IVisualTreatment, field_1ac) == 0x1ac);
static_assert(offsetof(IVisualTreatment, field_1c0) == 0x1c0);
static_assert(offsetof(IVisualTreatment, field_1c4) == 0x1c4);
static_assert(offsetof(IVisualTreatment, field_1c8) == 0x1c8);
static_assert(offsetof(IVisualTreatment, field_1cc) == 0x1cc);
static_assert(offsetof(IVisualTreatment, field_1d0) == 0x1d0);
static_assert(offsetof(IVisualTreatment, field_1d4) == 0x1d4);
static_assert(offsetof(IVisualTreatment, field_1e4) == 0x1e4);
static_assert(offsetof(IVisualTreatment, field_1e8) == 0x1e8);

namespace visual_look {

// The native provider calls its getter with the embedded handle in ECX.
using ChannelGetter = const float* NFS_THISCALL(const CollectionHandle*);

void NFS_THISCALL AccumulatePlanarPair(
    IVisualTreatment* treatment, float* result, float first, float second, ChannelGetter* get);
void NFS_THISCALL AccumulateScalarPair(
    IVisualTreatment* treatment, float* result, float first, float second, ChannelGetter* get);
void NFS_THISCALL AccumulateQuadPair(
    IVisualTreatment* treatment, float* result, float first, float second, ChannelGetter* get);

}  // namespace visual_look
}  // namespace nfs::attrib
