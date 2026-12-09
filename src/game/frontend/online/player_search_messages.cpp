#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/online/player_search_detail.h"

namespace nfs::frontend {
using namespace player_search_detail;
namespace {
constexpr unsigned kCancel = 0x911ab364u;
constexpr unsigned kPointerChanged = 0xc9d30688u;
constexpr unsigned kBeginEditing = 0x35f8620bu;
constexpr unsigned kEdited = 0xda5b8712u;
constexpr unsigned kContinue = 0xe1fde1d1u;
constexpr unsigned kSearchSubmitted = 0x1c6d9c35u;
}
void OnlinePlayerSearchScreen::RewriteMessage(volatile unsigned* arguments, unsigned message) {
    // Native tail forwarding replaces the actual four incoming words.
    arguments[3] = 0xff;
    arguments[2] = 0xffffffffu;
    arguments[1] = NFS_AT(rdata_0089DDF4);
    arguments[0] = message;
}
OnlinePlayerSearchScreen::ForwardedMessage OnlinePlayerSearchScreen::HandleMessage(
    volatile unsigned* arguments) {
    const unsigned message = arguments[0];
    switch (message) {
        case kPointerChanged:
        case kCancel:
            RewriteMessage(arguments, kPointerChanged);
            return {Engine(), 1};
        case kBeginEditing:
            BeginEditing();
            return {nullptr, 0};
        case kContinue:
            ::nfs::frontend::ScreenPackageStack::Pop(Engine(), 1);
            return {nullptr, 0};
        case kEdited: {
            StoreEditedName();
            ::nfs::frontend::ScreenPackageStack::Pop(Engine(), 1);
            // Native 53f43a captures the engine before the packet stores.
            void* const heldEngine = Engine();
            RewriteMessage(arguments, kSearchSubmitted);
            return {heldEngine, 1};
        }
        default:
            return {nullptr, 0};
    }
}
}  // namespace nfs::frontend
