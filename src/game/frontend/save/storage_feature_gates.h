#pragma once

#include <cstddef>

namespace nfs::frontend {

// The gates are exchanged as separate replay words. The two following words
// belong to the original 0x008F870C record; their purpose is unconfirmed.
struct StorageFeatureGates {
    unsigned storageEnabled;
    unsigned savingEnabled;
    unsigned unk_08[2];
};

static_assert(offsetof(StorageFeatureGates, storageEnabled) == 0);
static_assert(offsetof(StorageFeatureGates, savingEnabled) == 4);
static_assert(offsetof(StorageFeatureGates, unk_08) == 8);
static_assert(sizeof(StorageFeatureGates) == 16);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern StorageFeatureGates storageFeatureGates __asm__("storageFeatureGates");
#endif

inline StorageFeatureGates& StorageGates() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return storageFeatureGates;
#else
    return *reinterpret_cast<StorageFeatureGates*>(0x008f8708u);
#endif
}

}  // namespace nfs::frontend
