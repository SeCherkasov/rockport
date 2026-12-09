#pragma once

#include "core/original.h"

namespace nfs::attrib {

// At 0x0042258C the caller pushes the context and reclaims it after the call.
using BehaviourMaker = void*(void*);

struct __attribute__((may_alias)) MakerEntry {
    unsigned key;
    BehaviourMaker* make;
    MakerEntry* next;
};
static_assert(sizeof(MakerEntry) == 0xc);
static_assert(__builtin_offsetof(MakerEntry, make) == 4);
static_assert(__builtin_offsetof(MakerEntry, next) == 8);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern MakerEntry* behaviourMakerRegistryHead __asm__("behaviourMakerRegistryHead");
#endif

[[gnu::always_inline]] inline MakerEntry*& BehaviourMakerRegistryHead() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return behaviourMakerRegistryHead;
#else
    return *reinterpret_cast<MakerEntry**>(NFS_DATA(0x0090d8e8u));
#endif
}

}  // namespace nfs::attrib
