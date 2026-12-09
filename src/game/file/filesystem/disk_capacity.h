#pragma once

#include <cstddef>

namespace nfs::file {

// Cluster counts and geometry used by save-storage capacity queries.
// The host writes directly to these fields, including on a failed query.
struct __attribute__((may_alias)) DiskCapacity {
    unsigned totalClusters;
    unsigned freeClusters;
    unsigned sectorsPerCluster;
    unsigned bytesPerSector;

    // Zero selects the working directory; 1..26 selects A..Z.
    // Returns zero on success, otherwise the host error or invalid-drive 0x57.
    static unsigned QueryDrive(unsigned drive, DiskCapacity* output);
};
static_assert(sizeof(DiskCapacity) == 16);
static_assert(offsetof(DiskCapacity, freeClusters) == 4);
static_assert(offsetof(DiskCapacity, sectorsPerCluster) == 8);
static_assert(offsetof(DiskCapacity, bytesPerSector) == 12);

}  // namespace nfs::file
