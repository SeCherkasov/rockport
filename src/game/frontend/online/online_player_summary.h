#pragma once

#include <cstdint>

#include "core/fill.h"

namespace nfs::frontend {

inline constexpr unsigned kOnlinePlayerSummaryWords = 0x9fu;
inline constexpr unsigned kOnlinePlayerSummaryBytes =
    kOnlinePlayerSummaryWords * sizeof(std::uint32_t);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern unsigned char onlinePlayerSummaryImage[] __asm__("online_player_summary_image");
#endif

// Keep the forward word copy even when source aliases the published summary.
[[gnu::always_inline]] inline void PublishOnlinePlayerSummary(const void* source) {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    void* const destination = onlinePlayerSummaryImage;
#else
    void* const destination = reinterpret_cast<void*>(0x0091c340u);
#endif
    CopyWords(Opaque(destination), source, kOnlinePlayerSummaryWords);
}

}  // namespace nfs::frontend
