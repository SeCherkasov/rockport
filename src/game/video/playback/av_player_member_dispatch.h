#pragma once

#include "core/original.h"

namespace nfs::video {

// Shared by the AV member and the storage interface prefix. There is only
// one slot: the original next word belongs to an unrelated format string.
struct AvPlayerMemberDispatch {
    using DeleteEntry = void* NFS_THISCALL(void*, unsigned);
    DeleteEntry* deleteObject;
};
static_assert(sizeof(AvPlayerMemberDispatch) == 4);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern const AvPlayerMemberDispatch kAvPlayerMemberDispatch;
#endif

inline unsigned AvPlayerMemberTableAddress() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return reinterpret_cast<unsigned>(&kAvPlayerMemberDispatch);
#else
    return 0x008c24f4u;
#endif
}

}  // namespace nfs::video
