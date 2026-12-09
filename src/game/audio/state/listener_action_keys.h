#pragma once

#include "game/attrib/keys/attrib_stringkey.h"

namespace nfs::audio {

using ListenerActionKeys = attrib::StringKey[2];
static_assert(sizeof(attrib::StringKey) == 0x10);
static_assert(sizeof(ListenerActionKeys) == 0x20);
static_assert(alignof(ListenerActionKeys) == 4);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern ListenerActionKeys currentListenerActionKeys __asm__("currentListenerActionKeys");
extern ListenerActionKeys pendingListenerActionKeys __asm__("pendingListenerActionKeys");
#endif

inline ListenerActionKeys& CurrentListenerActionKeys() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return *reinterpret_cast<ListenerActionKeys*>(0x00914768u);
#else
    return currentListenerActionKeys;
#endif
}

inline ListenerActionKeys& PendingListenerActionKeys() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return *reinterpret_cast<ListenerActionKeys*>(0x009145D8u);
#else
    return pendingListenerActionKeys;
#endif
}

}  // namespace nfs::audio
