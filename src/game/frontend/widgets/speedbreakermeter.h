#pragma once

#include <cstddef>

namespace nfs::frontend {

// SpeedBreakerMeter, as its methods read it. Offsets are from the bodies at
// 0x00568460; the size is not known (no constructor read).
struct SpeedBreakerMeter {
    unsigned char pad_0[0x10];
    const char* field_10;
    unsigned char pad_14[0x24];
    float field_38;
    unsigned char field_3c;
    unsigned char pad_3d[0x3];
    void* field_40;
    void* field_44;
    void* field_48;
    void* field_4c;
    float field_50;
};
static_assert(offsetof(SpeedBreakerMeter, field_10) == 0x10);
static_assert(offsetof(SpeedBreakerMeter, field_38) == 0x38);
static_assert(offsetof(SpeedBreakerMeter, field_3c) == 0x3c);
static_assert(offsetof(SpeedBreakerMeter, field_40) == 0x40);
static_assert(offsetof(SpeedBreakerMeter, field_44) == 0x44);
static_assert(offsetof(SpeedBreakerMeter, field_48) == 0x48);
static_assert(offsetof(SpeedBreakerMeter, field_4c) == 0x4c);
static_assert(offsetof(SpeedBreakerMeter, field_50) == 0x50);

}  // namespace nfs::frontend
