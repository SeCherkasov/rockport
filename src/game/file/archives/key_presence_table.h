#pragma once

#include "core/original.h"

#include <cstddef>

namespace nfs::file {

// Counts keys by their low 13 bits. Keep the original unsigned wraparound
// and the ABI that returns the byte's address after updating it.
class KeyPresenceTable final {
public:
    static unsigned NFS_THISCALL CountForKey(void* self, unsigned key);
    static unsigned char* NFS_THISCALL Add(void* self, unsigned key);
    static unsigned char* NFS_THISCALL Drop(void* self, unsigned key);
    static void* Global();

    static unsigned char ReadGlobalBucket(unsigned key) {
        return GlobalStorage().buckets[BucketIndex(key)];
    }

    static unsigned char ReadGlobalBucketVolatile(unsigned key) {
        const volatile Storage& table = GlobalStorage();
        return table.buckets[BucketIndex(key)];
    }

    static void DropGlobalVolatile(unsigned key) {
        volatile Storage& table = GlobalStorage();
        table.count = table.count - 1u;
        auto& bucket = table.buckets[BucketIndex(key)];
        bucket = static_cast<unsigned char>(bucket - 1u);
    }

private:
    static constexpr unsigned kBucketCount = 0x2000u;
    struct __attribute__((may_alias)) Storage {
        unsigned count;
        unsigned char buckets[kBucketCount];
    };
    static_assert(offsetof(Storage, buckets) == 4);
    static_assert(sizeof(Storage) == 0x2004);

    static constexpr unsigned BucketIndex(unsigned key) {
        return key & (kBucketCount - 1u);
    }

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    static Storage global_;
#endif

    static Storage& GlobalStorage() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return global_;
#else
        return *reinterpret_cast<Storage*>(0x0091a0d8u);
#endif
    }
};

}  // namespace nfs::file
