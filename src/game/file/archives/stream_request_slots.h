#pragma once

#include "game/file/legacy/streamingrequestslot.h"

namespace nfs::file {

inline constexpr unsigned kStreamingRequestSlotCount = 64;
using StreamingRequestSlotTable = StreamingRequestSlot[kStreamingRequestSlotCount];
static_assert(sizeof(StreamingRequestSlotTable) == 0x400);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
namespace detail {
extern StreamingRequestSlotTable streamingRequestSlots;
}
#endif

inline StreamingRequestSlotTable& StreamingRequestSlots() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::streamingRequestSlots;
#else
    return *reinterpret_cast<StreamingRequestSlotTable*>(0x00915b70u);
#endif
}

}  // namespace nfs::file
