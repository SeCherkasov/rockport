#pragma once

#include <cstddef>

namespace nfs::time {

struct CounterCalibration {
    unsigned shift;
    float millisecondsPerTick;
};
static_assert(sizeof(CounterCalibration) == 8);
static_assert(offsetof(CounterCalibration, millisecondsPerTick) == 4);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
#define NFS_TICKER_SHIFT_ASM "nfs_counter_calibration"
#define NFS_TICKER_SCALE_ASM NFS_TICKER_SHIFT_ASM "+4"
extern CounterCalibration counterCalibration __asm__(NFS_TICKER_SHIFT_ASM);
#else
#define NFS_TICKER_SHIFT_ASM "0x0090e63c"
#define NFS_TICKER_SCALE_ASM "0x0090dd40"
#endif

inline unsigned TickerShift() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return counterCalibration.shift;
#else
    return *reinterpret_cast<const unsigned*>(0x0090e63cu);
#endif
}

inline float TickerMillisecondsPerTick() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return counterCalibration.millisecondsPerTick;
#else
    return *reinterpret_cast<const float*>(0x0090dd40u);
#endif
}

}  // namespace nfs::time
