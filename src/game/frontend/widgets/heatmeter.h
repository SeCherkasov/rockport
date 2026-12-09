#pragma once
#if defined(__x86_64__)
#include "game/frontend/widgets/hud_numeric.h"
#else

#include "core/original.h"

#include <cstddef>

namespace nfs::frontend {

// HeatMeter, from the object base. Constructor 0x0059CEC0 publishes
// table 0x008A1F50 at +0 and table 0x008A1F44 at +0x30. The update
// 0x005666A0 is slot 1 of the first table and receives the full owner.
// Only the fields used here are described.
struct HeatMeter {
    // Two sequential half-bars, the whole-multiplier caption, and its phase.
    unsigned UpdateMultiplierDisplay() __attribute__((noipa));
    static unsigned NFS_THISCALL UpdateMultiplierDisplayEntry(HeatMeter*, unsigned)
        __attribute__((naked, noipa));

    unsigned char pad_0[0x10];
    union { void* packageName; void* field_10; };
    unsigned char pad_14[0x24];
    union { unsigned char updateRequested; unsigned char field_38; };
    unsigned char pad_39[0x3];
    union { float overrideMultiplier; float field_3c; };
    union { float multiplier; float field_40; };
    union { void* multiplierCaption; void* field_44; };
    union { void* progressCaption; void* field_48; };
    unsigned char pad_4c[0x4];
    union { void* firstHalfBar; void* field_50; };
    union { void* secondHalfBar; void* field_54; };

private:
    static unsigned UpdateBarsAndCaption(HeatMeter*, void*, unsigned)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned UpdatePhaseCaption(HeatMeter*, void*, unsigned)
        __attribute__((noipa, force_align_arg_pointer));
};
static_assert(offsetof(HeatMeter, field_10) == 0x10);
static_assert(offsetof(HeatMeter, field_38) == 0x38);
static_assert(offsetof(HeatMeter, field_3c) == 0x3c);
static_assert(offsetof(HeatMeter, field_40) == 0x40);
static_assert(offsetof(HeatMeter, field_44) == 0x44);
static_assert(offsetof(HeatMeter, field_48) == 0x48);
static_assert(offsetof(HeatMeter, field_50) == 0x50);
static_assert(offsetof(HeatMeter, field_54) == 0x54);

}  // namespace nfs::frontend

#endif
