#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::net {

struct __attribute__((may_alias)) SessionRingNode {
    SessionRingNode* volatile next;
    SessionRingNode* volatile previous;
};

// The observed twenty-byte static storage at 0x009B42A4. The constructor
// writes through +0x12; this does not establish a heap allocation extent.
struct __attribute__((may_alias)) SessionRingOwner {
    volatile unsigned table;
    volatile unsigned char unk_04;
    unsigned char unk_05[3];
    SessionRingNode head;
    volatile unsigned char unk_10;
    volatile unsigned char unk_11;
    volatile unsigned char unk_12;
    unsigned char unk_13;

    static SessionRingOwner* Global();
    static constexpr auto GlobalImmediate();
    static __attribute__((always_inline)) inline unsigned GlobalAddress();
    static void ReleaseGlobalAtExit();
    SessionRingOwner* Construct();
    SessionRingNode* Destroy();
    SessionRingOwner* Delete(const volatile unsigned& originalFlags);

    static SessionRingNode* NFS_THISCALL DestroyEntry(void*);
    static SessionRingOwner* NFS_THISCALL DeleteEntry(void*, unsigned flags);
};

static_assert(sizeof(SessionRingNode) == 8);
static_assert(offsetof(SessionRingOwner, table) == 0);
static_assert(offsetof(SessionRingOwner, unk_04) == 4);
static_assert(offsetof(SessionRingOwner, head) == 8);
static_assert(offsetof(SessionRingOwner, unk_10) == 0x10);
static_assert(offsetof(SessionRingOwner, unk_11) == 0x11);
static_assert(offsetof(SessionRingOwner, unk_12) == 0x12);
static_assert(sizeof(SessionRingOwner) == 0x14);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern SessionRingOwner activeSessionRing;
#endif

constexpr auto SessionRingOwner::GlobalImmediate() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return &activeSessionRing;
#else
    return 0x009b42a4u;
#endif
}

inline unsigned SessionRingOwner::GlobalAddress() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return reinterpret_cast<unsigned>(GlobalImmediate());
#else
    return GlobalImmediate();
#endif
}

}  // namespace nfs::net
