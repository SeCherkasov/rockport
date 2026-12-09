#pragma once

namespace nfs::race::detail {

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern const float kProgressScale __asm__("nfsRaceProgressScale");
extern const float kVehicleEligibilityThreshold __asm__("nfsRaceVehicleEligibilityThreshold");

#define NFS_RACE_PROGRESS_SCALE "nfsRaceProgressScale"
#define NFS_RACE_VEHICLE_ELIGIBILITY_THRESHOLD "nfsRaceVehicleEligibilityThreshold"
#else
#define NFS_RACE_PROGRESS_SCALE "0x008a3720"
#define NFS_RACE_VEHICLE_ELIGIBILITY_THRESHOLD "0x008a3724"
#endif

// The retail game shares this 100.0 value between race progress, retirement
// distance and the last part of the vehicle eligibility check.
inline const float& ProgressScale() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return kProgressScale;
#else
    return *reinterpret_cast<const float*>(0x008a3720u);
#endif
}

}  // namespace nfs::race::detail
