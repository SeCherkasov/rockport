#pragma once

namespace nfs::car {

namespace detail {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern unsigned helicopterVehicleKind;
#endif
}  // namespace detail

inline unsigned& HelicopterVehicleKind() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::helicopterVehicleKind;
#else
    return *reinterpret_cast<unsigned*>(0x0092c4f4u);
#endif
}

}  // namespace nfs::car
