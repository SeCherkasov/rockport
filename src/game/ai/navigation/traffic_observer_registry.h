#pragma once

#include "game/containers/policy_array.h"

namespace nfs::ai {

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
namespace detail {
extern array::Array trafficObserverRegistry;
}
#endif

inline array::Array& TrafficObservers() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::trafficObserverRegistry;
#else
    return *reinterpret_cast<array::Array*>(0x0092fe20u);
#endif
}

// These cells are read as volatile 32-bit words by the native-style range loops.
inline unsigned TrafficObserverDataAddress() {
    return reinterpret_cast<unsigned>(&TrafficObservers().data);
}
inline unsigned TrafficObserverCountAddress() {
    return reinterpret_cast<unsigned>(&TrafficObservers().count);
}

}  // namespace nfs::ai
