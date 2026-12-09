#pragma once

#include "core/original.h"
#include <cstddef>
#include <cstdint>

namespace nfs::car {
struct TwoAngleJointConstructionEntries;
struct TwoAngleJointLimitsEntries;
struct TwoAngleJointDriveEntries;
struct ArticulationAnchor;

struct TwoAngleConstraintRow {
    volatile float signedCosine;
    volatile unsigned zero0;
    volatile float sine;
    volatile float sineProjection;
    volatile unsigned zero1;
    volatile float cosineProjection;
};

// Constructor-owned view from 48B070/table895404. The complete allocation and
// lifetime are not established by this view; the proven extent ends at +68.
struct __attribute__((may_alias)) TwoAngleJoint {
    volatile std::uintptr_t table;
    volatile unsigned quaternionWords[4];
    TwoAngleConstraintRow firstRow;
    TwoAngleConstraintRow secondRow;
    union {
        volatile unsigned unk_44;
        ArticulationAnchor* volatile firstAnchor;
    };
    union {
        volatile unsigned unk_48;
        ArticulationAnchor* volatile secondAnchor;
    };
    volatile unsigned axisWords[3];
    volatile float firstLimit;
    volatile float secondLimit;
    volatile unsigned char enabled;
    unsigned char unk_61[3];
    union {
        volatile unsigned unk_64;
        volatile unsigned limitMode;
    };

    // Limit words retain native F32 transport until the borrowed entry loads.
    static void* NFS_THISCALL Construct(TwoAngleJoint*, const void* matrix,
                                        unsigned firstLimitWord, unsigned secondLimitWord,
                                        unsigned word44, unsigned word48,
                                        const float* axis, unsigned word64);

    static void NFS_THISCALL EnforceLimits(TwoAngleJoint*, const float* place);

    // The native receiver is unused; five original stack words remain borrowed.
    static void NFS_THISCALL DriveAnchor(TwoAngleJoint*, ArticulationAnchor*,
                                         const float* first, const float* second,
                                         const float* worldPoint, float angle);

private:
    friend struct TwoAngleJointConstructionEntries;
    friend struct TwoAngleJointLimitsEntries;
    friend struct TwoAngleJointDriveEntries;
    struct AnchorDrive;
    struct Limits;
    void ClearConstraintRows();
    void CopyAxis(const volatile unsigned*, volatile unsigned*, unsigned&);
    void BuildConstraintRows(volatile unsigned*, long double);
};

static_assert(sizeof(TwoAngleConstraintRow) == 0x18);
#if defined(__i386__)
static_assert(offsetof(TwoAngleJoint, quaternionWords) == 4);
static_assert(offsetof(TwoAngleJoint, firstRow) == 0x14);
static_assert(offsetof(TwoAngleJoint, secondRow) == 0x2c);
static_assert(offsetof(TwoAngleJoint, unk_44) == 0x44);
static_assert(offsetof(TwoAngleJoint, unk_48) == 0x48);
static_assert(offsetof(TwoAngleJoint, firstAnchor) == 0x44);
static_assert(offsetof(TwoAngleJoint, secondAnchor) == 0x48);
static_assert(offsetof(TwoAngleJoint, axisWords) == 0x4c);
static_assert(offsetof(TwoAngleJoint, firstLimit) == 0x58);
static_assert(offsetof(TwoAngleJoint, secondLimit) == 0x5c);
static_assert(offsetof(TwoAngleJoint, enabled) == 0x60);
static_assert(offsetof(TwoAngleJoint, unk_64) == 0x64);
static_assert(offsetof(TwoAngleJoint, limitMode) == 0x64);
static_assert(sizeof(TwoAngleJoint) == 0x68);
#endif
} // namespace nfs::car
