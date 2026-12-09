#pragma once

#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {

struct WebOfferDispatchStorage {
    NfsCodePtr webOfferVtable[19];
    NfsCodePtr lobbyVtable[3];
};
static_assert(sizeof(WebOfferDispatchStorage) == 0x58);
static_assert(offsetof(WebOfferDispatchStorage, lobbyVtable) == 0x4c);

extern NFS_COPY_READONLY WebOfferDispatchStorage webOfferDispatchStorage
    __asm__("webOfferDispatchStorage");

inline unsigned WebOfferVtableAddress() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return NFS_AT(rdata_008B68F0);
#else
    return NFS_ADDR(webOfferDispatchStorage.webOfferVtable);
#endif
}

inline unsigned LobbyVtableAddress() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return NFS_AT(rdata_008B68F0, 0x4c);
#else
    return NFS_ADDR(webOfferDispatchStorage.lobbyVtable);
#endif
}

}  // namespace nfs::net
