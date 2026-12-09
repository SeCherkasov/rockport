#pragma once

#include <cstddef>

namespace nfs::containers { struct RingLinks; }

namespace nfs::file {
struct SolidSectionDetachArguments;

class SolidSectionRegistry final {
public:
    static inline containers::RingLinks* LoadedSectionHead() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return &loadedSections_;
#else
        return reinterpret_cast<containers::RingLinks*>(0x0091a0d0u);
#endif
    }

    static inline void AddObjectPresence(const volatile unsigned& liveKey) {
        ChangeObjectPresence(liveKey, 1u);
    }

    static inline void DropObjectPresence(const volatile unsigned& liveKey) {
        ChangeObjectPresence(liveKey, 0u - 1u);
    }

    static void* Find(unsigned key, void* section);
    static void RebindPendingReferences(void* section);
    // Borrows the physical argument: the timed path first reads it after
    // ReadTicker. This void operation gives no meaning to native EAX residue.
    static void DetachReferences(void* section) __attribute__((naked, noinline));

private:
    struct ObjectPresenceTable {
        unsigned population;
        unsigned char buckets[0x2000];
    };
    static_assert(offsetof(ObjectPresenceTable, buckets) == 4);
    static_assert(sizeof(ObjectPresenceTable) == 0x2004);

    static constexpr unsigned BucketIndex(unsigned key) {
        return key & 0x1fffu;
    }

    static inline ObjectPresenceTable& ObjectPresence() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return objectPresence_;
#else
        return *reinterpret_cast<ObjectPresenceTable*>(0x009175d8u);
#endif
    }

    static inline void ChangeObjectPresence(const volatile unsigned& liveKey,
                                            unsigned delta) {
        // After the caller's ring or binding update, read the current key
        // before modifying either counter (507365 and 50753B).
        const unsigned index = BucketIndex(liveKey);
        volatile ObjectPresenceTable& presence = ObjectPresence();
        const unsigned population = presence.population;
        presence.population = population + delta;
        const unsigned char bucket = presence.buckets[index];
        presence.buckets[index] = static_cast<unsigned char>(bucket + delta);
    }

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    static containers::RingLinks loadedSections_;
    static ObjectPresenceTable objectPresence_;
#endif

    static void DetachEntry(SolidSectionDetachArguments*) __attribute__((used, noinline));
    static void DetachBorrowed(SolidSectionDetachArguments&) __attribute__((noinline, noipa));
};

}  // namespace nfs::file
