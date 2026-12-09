#pragma once

#include "core/original.h"
#include "core/original_data/copy.h"

namespace nfs::copy {
extern const float vehicleForceLoadScale __asm__("vehicleForceLoadScale");
}

namespace nfs::input {

using ConditionUpdateError = char[56];
extern const NfsDouble feedbackDegreesToHalfTurns
    __asm__("feedbackDegreesToHalfTurns");
extern const ConditionUpdateError feedbackConditionUpdateError
    __asm__("feedbackConditionUpdateError");

inline const volatile NfsDouble& DegreesToHalfTurns() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return *reinterpret_cast<const volatile NfsDouble*>(0x008AF2D0u);
#else
    return feedbackDegreesToHalfTurns;
#endif
}

inline const char* ConditionUpdateErrorFormat() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return reinterpret_cast<const char*>(0x008AF58Cu);
#else
    return feedbackConditionUpdateError;
#endif
}

inline const volatile float& VehicleForceLoadScale() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return *reinterpret_cast<const volatile float*>(0x008A7DE4u);
#else
    return copy::vehicleForceLoadScale;
#endif
}

}  // namespace nfs::input
