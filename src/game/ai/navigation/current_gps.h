#pragma once

namespace nfs::ai {

struct Gps;

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern Gps* currentGps __asm__("currentGps");
#endif

inline Gps*& CurrentGpsSlot() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return currentGps;
#else
    return *reinterpret_cast<Gps**>(0x0090D8E4u);
#endif
}

inline Gps* volatile& PublishedGpsSlot() {
    return CurrentGpsSlot();
}

}  // namespace nfs::ai
