#pragma once

#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {

using WebOfferLastText = char[8];
struct WebOfferCommandFields {
    char defaultGoto[16];
    char command[4];
};
static_assert(sizeof(WebOfferCommandFields) == 20);
static_assert(offsetof(WebOfferCommandFields, command) == 16);

extern NFS_COPY_READONLY WebOfferLastText webOfferLastText __asm__("webOfferLastText");
extern NFS_COPY_READONLY WebOfferCommandFields webOfferCommandFields __asm__("webOfferCommandFields");

inline const char* WebOfferLast() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return reinterpret_cast<const char*>(NFS_AT(rdata_008C6A38));
#else
    return webOfferLastText;
#endif
}

inline const char* WebOfferDefaultGoto() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return reinterpret_cast<const char*>(NFS_AT(rdata_008C6B50));
#else
    return webOfferCommandFields.defaultGoto;
#endif
}

inline const char* WebOfferCommand() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return reinterpret_cast<const char*>(NFS_AT(rdata_008C6B50, 16));
#else
    return webOfferCommandFields.command;
#endif
}

}  // namespace nfs::net
