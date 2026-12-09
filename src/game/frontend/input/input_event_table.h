#pragma once

#include <cstddef>
#include <cstdint>

namespace nfs::frontend {

struct FrontendInputEvent {
    std::uint32_t kind;
    std::uint32_t mask;
    const void* label;
    std::int32_t slotValues[4];
};
static_assert(sizeof(FrontendInputEvent) == 0x1c);
static_assert(offsetof(FrontendInputEvent, mask) == 0x4);
static_assert(offsetof(FrontendInputEvent, label) == 0x8);
static_assert(offsetof(FrontendInputEvent, slotValues) == 0xc);

inline constexpr unsigned kFrontendInputEventCount = 16;
using FrontendInputEventTable = FrontendInputEvent[kFrontendInputEventCount];

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern FrontendInputEventTable frontendInputEventTable;
#endif

inline FrontendInputEventTable& FrontendInputEvents() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return frontendInputEventTable;
#else
    return *reinterpret_cast<FrontendInputEventTable*>(0x008f3428u);
#endif
}

// Raw stock selector arithmetic is used in comparisons. The port also
// compares these addresses to identify keyboard shortcuts in the event table.
inline unsigned FrontendInputEventSlotAddress(const FrontendInputEvent& event, unsigned index) {
    return reinterpret_cast<unsigned>(&event.slotValues[0]) + index * 4u;
}

}  // namespace nfs::frontend
