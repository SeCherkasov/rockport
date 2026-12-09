#include "game/frontend/screens/memory_card_profile_detail.h"

namespace nfs::frontend {
using namespace memory_card_profile_detail;
namespace {
constexpr unsigned kProfileChanged = 0x7e998e5eu;
constexpr unsigned kReturnToProfileManager = 0x911ab364u;
}
MemoryCardProfileScreen::ForwardedMessage MemoryCardProfileScreen::HandleMessage(
    volatile unsigned* arguments) {
    const unsigned third = arguments[3];
    void* const first = Pointer(arguments[1]);
    const unsigned message = arguments[0];
    const unsigned second = arguments[2];
    base.HandleMessage(message, first, second, third);
    switch (message) {
    case kProfileChanged:
        RefreshNameGroup();
        break;
    case kReturnToProfileManager:
        // Native 543591..5435b7 rewrites the caller's actual packet before JMP.
        arguments[3] = 0;
        arguments[2] = 0;
        arguments[1] = 0;
        arguments[0] = NFS_AT(rdata_0089E418);
        return {Engine(), 1};
    }
    return {nullptr, 0};
}
}  // namespace nfs::frontend
