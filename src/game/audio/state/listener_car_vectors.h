#pragma once

#include <cstddef>
#include <cstdint>

namespace nfs::audio {

struct ListenerCarVector {
    float xyz[3];
    std::uint32_t reserved;
};
static_assert(offsetof(ListenerCarVector, reserved) == 0x0c);
static_assert(sizeof(ListenerCarVector) == 0x10);

// The camera update publishes each pair at the same physical slot index.
struct ListenerCarVectorStorage {
    ListenerCarVector velocities[2];
    ListenerCarVector recordPoints[2];
    ListenerCarVector carPoints[2];
    ListenerCarVector carDirections[2];
    std::uint8_t reservedTail[0x10];
};
static_assert(alignof(ListenerCarVectorStorage) == 4);
static_assert(offsetof(ListenerCarVectorStorage, velocities) == 0x00);
static_assert(offsetof(ListenerCarVectorStorage, recordPoints) == 0x20);
static_assert(offsetof(ListenerCarVectorStorage, carPoints) == 0x40);
static_assert(offsetof(ListenerCarVectorStorage, carDirections) == 0x60);
static_assert(offsetof(ListenerCarVectorStorage, reservedTail) == 0x80);
static_assert(sizeof(ListenerCarVectorStorage) == 0x90);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern ListenerCarVectorStorage listenerCarVectorStorage __asm__("listenerCarVectorStorage");
#endif

inline const ListenerCarVectorStorage& ListenerCarVectors() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return listenerCarVectorStorage;
#else
    return *reinterpret_cast<const ListenerCarVectorStorage*>(0x00914520u);
#endif
}

}  // namespace nfs::audio
