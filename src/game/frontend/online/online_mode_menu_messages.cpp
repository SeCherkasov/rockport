#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/online/online_mode_menu_detail.h"

namespace nfs::frontend {
using namespace online_mode_menu_detail;
namespace {
constexpr unsigned kSelectOption = 0xe1fde1d1u;
constexpr unsigned kOpenSelected = 0x0c407210u;
constexpr unsigned kReturnToPrevious = 0x911ab364u;
}

bool OnlineModeMenuScreen::HasDeferredReturn() const {
    const unsigned flags = At<unsigned>(World(), 0x12c);
    return (flags & 0x48u) != 0;
}

void OnlineModeMenuScreen::OpenRememberedScreen(volatile unsigned* arguments,
                                               bool rememberedName, unsigned name) {
    arguments[3] = 0;
    arguments[2] = 0;
    arguments[1] = 0;
    if (rememberedName) {
        // Read the remembered name only after the actual packet's zero stores.
        name = At<unsigned>(Pointer(NFS_AT(data_008F3220)));
    }
    arguments[0] = name;
    void* const engine = Engine();
    ::nfs::frontend::ScreenPackageStack::Switch(engine, reinterpret_cast<unsigned char*>(arguments[0]),
                     Pointer(arguments[1]), Pointer(arguments[2]),
                     static_cast<char>(arguments[3]));
}

void OnlineModeMenuScreen::HandleMessage(volatile unsigned* arguments) {
    const unsigned third = arguments[3];
    const unsigned first = arguments[1];
    const unsigned heldMessage = arguments[0];
    const unsigned second = arguments[2];
    menu.HandleMessage(heldMessage, Pointer(first), second, third);
    if (heldMessage == kReturnToPrevious) {
        if (HasDeferredReturn()) {
            const char* const package = Package();
            void* const engine = Engine();
            // Native immediate is an opaque event key, not a dereferenced pointer.
            ScreenEventQueue::QueueWithDefaultCommand(
                reinterpret_cast<const ScreenPackageStack*>(engine), Pointer(0x587c018bu), package, 0);
        }
        return;
    }
    if (heldMessage != kSelectOption) {
        return;
    }
    const unsigned selection = At<unsigned>(this, 0x138);
    if (selection == kOpenSelected) {
        OpenRememberedScreen(arguments, false, NFS_AT(rdata_0089FC38));
    } else if (selection == kReturnToPrevious) {
        At<unsigned>(World(), 0x12c) &= ~0x400u;
        const bool deferred = HasDeferredReturn();
        OpenRememberedScreen(arguments, deferred, NFS_AT(rdata_0089D1F0));
    }
}
}  // namespace nfs::frontend
