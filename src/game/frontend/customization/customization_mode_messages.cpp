#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/customization/customization_mode_detail.h"

namespace nfs::frontend {
using namespace customization_mode_detail;
namespace {
constexpr unsigned kSelectOption = 0xe1fde1d1u;
constexpr unsigned kOpenSelected = 0x0c407210u;
constexpr unsigned kReturnToMain = 0x911ab364u;
}

void CustomizationModeScreen::OpenRememberedScreen(volatile unsigned* arguments,
                                                   unsigned name, bool clearBeforeName) {
    void* engine;
    if (clearBeforeName) {
        arguments[3] = 0;
        arguments[2] = 0;
        arguments[1] = 0;
        arguments[0] = name;
        engine = Engine();
    } else {
        arguments[0] = name;
        engine = Engine();
        arguments[3] = 0;
        arguments[2] = 0;
        arguments[1] = 0;
    }
    // The native tail reuses the four original incoming words as Open's packet.
    ::nfs::frontend::ScreenPackageStack::Switch(engine, reinterpret_cast<unsigned char*>(arguments[0]),
                     Pointer(arguments[1]), Pointer(arguments[2]),
                     static_cast<char>(arguments[3]));
}

void CustomizationModeScreen::HandleMessage(volatile unsigned* arguments) {
    const unsigned third = arguments[3];
    const unsigned first = arguments[1];
    const unsigned heldMessage = arguments[0];
    const unsigned second = arguments[2];
    menu.HandleMessage(heldMessage, Pointer(first), second, third);
    if (heldMessage != kSelectOption) {
        return;
    }
    const unsigned selection = At<unsigned>(this, 0x138);
    if (selection == kReturnToMain) {
        OpenRememberedScreen(arguments, NFS_AT(rdata_0089AE54), false);
        return;
    }
    if (selection != kOpenSelected) {
        return;
    }
    At<unsigned char>(World()) = 1;
    switch (At<unsigned>(Pointer(NFS_AT(bss_009B9E68)))) {
    case 0:
        OpenRememberedScreen(arguments, NFS_AT(rdata_0089FC4C), true);
        break;
    case 1:
        At<unsigned>(World(), 0x12c) |= 0x400u;
        OpenRememberedScreen(arguments, NFS_AT(rdata_0089D1F0), false);
        break;
    case 2:
        At<unsigned>(World(), 0x12c) |= 0x400u;
        At<unsigned char>(World()) = 2;
        OpenRememberedScreen(arguments, NFS_AT(rdata_0089D1F0), false);
        break;
    default:
        break;
    }
}
}  // namespace nfs::frontend
