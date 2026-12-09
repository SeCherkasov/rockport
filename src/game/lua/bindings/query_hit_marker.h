#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::lua {

// Only the prefix read by the native marking destructor is known. Query hits
// are borrowed from TrackPathManager; this scope never owns their storage.
struct __attribute__((may_alias)) QueryHitMarker {
    volatile unsigned table;
    unsigned unk_04;
    void* volatile unk_08;
    volatile float unk_0c;
    unsigned unk_10;
    volatile float unk_14;

    static void* NFS_THISCALL MarkAndRestore(QueryHitMarker* self);
    static unsigned DispatchAddress();
    QueryHitMarker* Release(const volatile unsigned char& flags);
    static __attribute__((noipa, force_align_arg_pointer,
                          optimize("no-optimize-sibling-calls")))
    QueryHitMarker* NFS_THISCALL ReleaseStorage(QueryHitMarker* self, unsigned flags);

private:
    struct Operation;
    struct Hit;
    static void PreparePoint(Operation&);
    static Hit* NextHit(Operation&, Hit* previous);
    static void MarkHits(void* operation);
    static void RestoreBase(void* operation);
};
static_assert(offsetof(QueryHitMarker, table) == 0);
static_assert(offsetof(QueryHitMarker, unk_08) == 8);
static_assert(offsetof(QueryHitMarker, unk_0c) == 0xc);
static_assert(offsetof(QueryHitMarker, unk_14) == 0x14);

}  // namespace nfs::lua
