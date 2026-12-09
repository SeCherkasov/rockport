#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/math/sampling/average_window.h"

namespace nfs::car {

// SuspensionRacer::Steering, as its methods read it. Offsets
// written with two types stay At<> in the bodies and are not fields here.
// Construction and the owning lifecycle use this observed 0x98-byte storage view.
struct __attribute__((may_alias)) SuspensionRacer_Steering {
    // Reset proves zero/reference word groups, without assigning input semantics.
    union {
        struct { unsigned field_0, field_4, field_8; };
        unsigned clearedPrefixWords[3];
    };
    union {
        struct { unsigned field_c, field_10; };
        unsigned referenceWords[2];
    };
    unsigned field_14;
    union {
        unsigned char pad_18[0x70];
        struct {
            math::AverageWindow first;
            math::AverageWindow second;
        };
    };
    union {
        struct { unsigned field_88, field_8c, field_90; };
        unsigned clearedTailWords[3];
    };
    union { unsigned field_94; unsigned unitWord; };

    SuspensionRacer_Steering* Initialize();
    void Reset();
    static void NFS_THISCALL ResetEntry(SuspensionRacer_Steering*);
    static SuspensionRacer_Steering* NFS_THISCALL ConstructEntry(SuspensionRacer_Steering*);

private:
    void ClearControlWords();
    void ResetWindowHistory();
    void ClearResultWords();
};

static_assert(offsetof(SuspensionRacer_Steering, field_0) == 0x0);
static_assert(offsetof(SuspensionRacer_Steering, field_4) == 0x4);
static_assert(offsetof(SuspensionRacer_Steering, field_8) == 0x8);
static_assert(offsetof(SuspensionRacer_Steering, field_c) == 0xc);
static_assert(offsetof(SuspensionRacer_Steering, field_10) == 0x10);
static_assert(offsetof(SuspensionRacer_Steering, field_14) == 0x14);
static_assert(offsetof(SuspensionRacer_Steering, first) == 0x18);
static_assert(offsetof(SuspensionRacer_Steering, second) == 0x50);
static_assert(sizeof(SuspensionRacer_Steering) == 0x98);
static_assert(offsetof(SuspensionRacer_Steering, clearedPrefixWords) == 0x00);
static_assert(offsetof(SuspensionRacer_Steering, referenceWords) == 0x0c);
static_assert(offsetof(SuspensionRacer_Steering, clearedTailWords) == 0x88);
static_assert(offsetof(SuspensionRacer_Steering, unitWord) == 0x94);
static_assert(offsetof(SuspensionRacer_Steering, field_88) == 0x88);
static_assert(offsetof(SuspensionRacer_Steering, field_8c) == 0x8c);
static_assert(offsetof(SuspensionRacer_Steering, field_90) == 0x90);
static_assert(offsetof(SuspensionRacer_Steering, field_94) == 0x94);

}  // namespace nfs::car
