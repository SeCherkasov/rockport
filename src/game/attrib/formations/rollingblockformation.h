#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::attrib {

// RollingBlockFormation, as its methods read it. Offsets are from the bodies
// at 0x0042F730, 0x0043F520; the size is not known (no constructor read). A
// field is declared only where every body reads it as one type; the rest stay
// At<>.
struct RollingBlockFormation {
    struct PointRow;
    void Update(void* source);
    static void NFS_THISCALL UpdateNative(RollingBlockFormation* self,
        void* unused, void* source) __attribute__((force_align_arg_pointer));

    unsigned field_0;
    int field_4;
    int field_8;
    unsigned char field_c;
    unsigned char pad_d[0x7];
    union { void* field_14; PointRow* volatile points; };
    unsigned char pad_18[0x8];
    float field_20;

private:
    struct ReachFrame;
    ReachFrame MeasureReach(void* source);
    void PublishPoints(const ReachFrame& frame);
    void PublishOffsetPoint(unsigned row, unsigned factorAddress,
        long double reach, long double flat, long double forward);
};
static_assert(offsetof(RollingBlockFormation, field_0) == 0x0);
static_assert(offsetof(RollingBlockFormation, field_4) == 0x4);
static_assert(offsetof(RollingBlockFormation, field_8) == 0x8);
static_assert(offsetof(RollingBlockFormation, field_c) == 0xc);
static_assert(offsetof(RollingBlockFormation, field_14) == 0x14);
static_assert(offsetof(RollingBlockFormation, field_20) == 0x20);

}  // namespace nfs::attrib
