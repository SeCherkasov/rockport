#pragma once

#include <cstddef>

namespace nfs::audio {

// The mixer publishes two positions and two directions in 16-byte rows.
struct ListenerVector {
    unsigned xBits;
    float y;
    float z;
    unsigned reserved;
};
static_assert(sizeof(ListenerVector) == 0x10);

struct alignas(16) ListenerVectorStorage {
    ListenerVector points[2];
    ListenerVector directions[2];
};
static_assert(offsetof(ListenerVectorStorage, points) == 0);
static_assert(offsetof(ListenerVectorStorage, directions) == 0x20);
static_assert(sizeof(ListenerVectorStorage) == 0x40);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern ListenerVectorStorage listenerVectorStorage;
inline constexpr auto kListenerPointOperand = &listenerVectorStorage;
#else
inline constexpr unsigned kListenerPointOperand = 0x00914430u;
#endif

[[gnu::always_inline]] inline ListenerVectorStorage& ListenerVectors() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return listenerVectorStorage;
#else
    return *reinterpret_cast<ListenerVectorStorage*>(kListenerPointOperand);
#endif
}

// The camera publisher also projects each listener's car position onto two axes.
struct ListenerPlanarPosition {
    float x;
    float y;
};
static_assert(offsetof(ListenerPlanarPosition, y) == 4);
static_assert(sizeof(ListenerPlanarPosition) == 8);
using ListenerPlanarPositions = ListenerPlanarPosition[2];
static_assert(sizeof(ListenerPlanarPositions) == 0x10);

// SndCamera publishes two auxiliary vectors and their planar reference banks.
struct alignas(16) ListenerProjectionStorage {
    ListenerVector auxiliaryVectors[2];
    ListenerPlanarPositions flatDirections;
    ListenerPlanarPositions points;
};
static_assert(offsetof(ListenerProjectionStorage, auxiliaryVectors) == 0x00);
static_assert(offsetof(ListenerProjectionStorage, flatDirections) == 0x20);
static_assert(offsetof(ListenerProjectionStorage, points) == 0x30);
static_assert(sizeof(ListenerProjectionStorage) == 0x40);

// The positional mixer selects between these pairs by listener slot and mode.
struct alignas(16) ListenerReferenceStorage {
    ListenerPlanarPositions directionCopies;
    ListenerPlanarPositions pointCopies;
    unsigned reserved_20[4];
    ListenerPlanarPositions carDeltas;
    unsigned reserved_40[4];
    ListenerPlanarPositions flatCarPlaces;
};
static_assert(offsetof(ListenerReferenceStorage, directionCopies) == 0x00);
static_assert(offsetof(ListenerReferenceStorage, pointCopies) == 0x10);
static_assert(offsetof(ListenerReferenceStorage, reserved_20) == 0x20);
static_assert(offsetof(ListenerReferenceStorage, carDeltas) == 0x30);
static_assert(offsetof(ListenerReferenceStorage, reserved_40) == 0x40);
static_assert(offsetof(ListenerReferenceStorage, flatCarPlaces) == 0x50);
static_assert(sizeof(ListenerReferenceStorage) == 0x60);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
alignas(16) extern ListenerPlanarPositions listenerCarPlanarPositions;
extern ListenerProjectionStorage listenerProjectionStorage;
extern ListenerReferenceStorage listenerReferenceStorage;
#endif

inline ListenerPlanarPositions& ListenerCarPlanarPositions() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return listenerCarPlanarPositions;
#else
    return *reinterpret_cast<ListenerPlanarPositions*>(0x009144b0u);
#endif
}

[[gnu::always_inline]] inline ListenerProjectionStorage& ListenerProjections() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return listenerProjectionStorage;
#else
    return *reinterpret_cast<ListenerProjectionStorage*>(0x00914470u);
#endif
}

[[gnu::always_inline]] inline ListenerReferenceStorage& ListenerReferences() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return listenerReferenceStorage;
#else
    return *reinterpret_cast<ListenerReferenceStorage*>(0x009144c0u);
#endif
}

}  // namespace nfs::audio
