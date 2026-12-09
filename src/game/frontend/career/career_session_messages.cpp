#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/career/career_session_detail.h"

namespace nfs::frontend {
using namespace career_session_detail;
namespace {
constexpr unsigned kCancel = 0x1265ECE9u;
constexpr unsigned kRefreshRide = 0x7E998E5Eu;
constexpr unsigned kSelectOption = 0xE1FDE1D1u;
constexpr unsigned kReturnToMainMenu = 0x911AB364u;
}
void CareerSessionScreen::ReturnToMainMenu(volatile unsigned& message, volatile unsigned& first,
                                           volatile unsigned& second, volatile unsigned& third) {
    if (static_cast<volatile CareerSessionScreen*>(this)->menu.pendingMessage != kReturnToMainMenu)
        return;
    void* const world = World();
    if ((At<unsigned>(At<void*>(world, 0x10), 0xAC) & 0x800u) != 0) {
        const char* const package = Package(this);
        ::nfs::frontend::ScreenPackageStack::Switch(Engine(), reinterpret_cast<unsigned char*>(const_cast<char*>(package)),
                          nullptr, nullptr, 0);
        return;
    }
    At<unsigned>(world, 0x12C) &= ~0x100u;
    // Native tail arm reuses all four original incoming words as Open's packet.
    third = 0;
    second = 0;
    first = 0;
    message = NFS_AT(rdata_0089AE54);
    ::nfs::frontend::ScreenPackageStack::Switch(Engine(), reinterpret_cast<unsigned char*>(message),
                      Pointer(first), Pointer(second), static_cast<char>(third));
}
void CareerSessionScreen::HandleMessage(volatile unsigned& message, volatile unsigned& first,
                                         volatile unsigned& second, volatile unsigned& third) {
    const unsigned heldMessage = message;
    menu.HandleMessage(heldMessage, Pointer(first), second, third);
    switch (heldMessage) {
    case kCancel: {
        // Accepted garage-selection boundary; its service remains external.
        void* const garage = CodeAt<void*()>(0x007a1fa0u)();
        CodeAt<void NFS_THISCALL(void*, int)>(0x007a94c0u)(garage, 0);
        break;
    }
    case kRefreshRide:
        ShowRide_5a3b60(World());
        break;
    case kSelectOption:
        ReturnToMainMenu(message, first, second, third);
        break;
    default:
        break;
    }
}
}  // namespace nfs::frontend
