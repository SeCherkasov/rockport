#pragma once

namespace nfs::memory { struct ObjPool; }

namespace nfs::world {

struct PathFinder;

// PathFinder publishes the pools during construction and retracts them after
// teardown. Navigation borrows the current finder independently of pool reads.
struct PathFinderPublication {
    memory::ObjPool* nodes;
    memory::ObjPool* searches;
    PathFinder* finder;
};

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern PathFinderPublication pathFinderPublication;
#endif

template <class T, T PathFinderPublication::*Member, unsigned ComparisonAddress>
struct PathFinderPublishedSlot {
    static constexpr auto Immediate() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return &(pathFinderPublication.*Member);
#else
        return ComparisonAddress;
#endif
    }

    static __attribute__((always_inline)) inline unsigned Address() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return reinterpret_cast<unsigned>(Immediate());
#else
        return Immediate();
#endif
    }

    static __attribute__((always_inline)) inline T& Ref() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return *Immediate();
#else
        return *reinterpret_cast<T*>(Immediate());
#endif
    }

    static __attribute__((always_inline)) inline volatile T& VolatileRef() {
        return Ref();
    }
};

inline constexpr PathFinderPublishedSlot<
    memory::ObjPool*, &PathFinderPublication::nodes, 0x009b38ecu> kPathFinderNodePool{};
inline constexpr PathFinderPublishedSlot<
    memory::ObjPool*, &PathFinderPublication::searches, 0x009b38f0u> kPathFinderSearchPool{};
inline constexpr PathFinderPublishedSlot<
    PathFinder*, &PathFinderPublication::finder, 0x009b38fcu> kPublishedPathFinder{};

}  // namespace nfs::world
