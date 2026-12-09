#include "game/frontend/screens/profile_selection_detail.h"

namespace nfs::frontend {
using namespace profile_selection_detail;
namespace {
constexpr unsigned kRefreshName = 0x35f8620bu;
constexpr unsigned kProfileChanged = 0x7e998e5eu;
constexpr unsigned kReturnToMainMenu = 0x911ab364u;
}
ProfileSelectionScreen::ForwardedMessage ProfileSelectionScreen::HandleMessage(
    volatile unsigned* arguments) {
    const unsigned third = arguments[3];
    void* const first = Pointer(arguments[1]);
    const unsigned message = arguments[0];
    const unsigned second = arguments[2];
    base.HandleMessage(message, first, second, third);
    switch (message) {
    case kRefreshName:
        RefreshNameGroup();
        break;
    case kProfileChanged:
        ShowRide_5a3b60(ProfileManager());
        RefreshNameGroup();
        break;
    case kReturnToMainMenu:
        // Native 5432b9..5432d1 rewrites the original packet, then tail-jumps.
        arguments[3] = 0;
        arguments[2] = 0;
        arguments[1] = 0;
        arguments[0] = NFS_AT(rdata_0089AE54);
        return {Engine(), 1};
    }
    return {nullptr, 0};
}
}  // namespace nfs::frontend
