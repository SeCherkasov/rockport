#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/runtime/original_data/objects.h"
#include "game/frontend/packages/package_manager.h"
#include "core/hook.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/screens/messenger_overlay_screen.h"

#include "game/frontend/engine/fengine.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {

unsigned RememberDialogReply(unsigned message) {
    *reinterpret_cast<volatile unsigned*>(NFS_AT(data_008F535C)) = message;
    return message;
}

namespace {
void* Registry() { return *reinterpret_cast<void* volatile*>(NFS_AT(publishedFrontendController)); }
}
bool MessengerOverlayScreen::IsOnScreenStack() {
    const char* const name = reinterpret_cast<const char*>(NFS_AT(rdata_0089DDF4));
    if (*reinterpret_cast<volatile int*>(NFS_AT(bss_0091D218)) > 0) {
        void* const table = FEPackageManager::Current();
        using Lookup = void* NFS_THISCALL(void*, const void*);
        return CodeAt<Lookup>(0x00591d90u)(table, name) != nullptr;
    }
    auto* const owner = *static_cast<FEngine* volatile*>(Registry());
    return owner->activePackages.FindByName(name) != nullptr;
}
void MessengerOverlayScreen::QueueDismissal() {
    if ((Session()->flags & 0x40u) == 0) return;
    const char* const package = static_cast<volatile MessengerOverlayScreen*>(this)->menu.base.packageName;
    void* const registry = Registry();
    ScreenEventQueue::QueueForName(
        reinterpret_cast<const ScreenPackageStack*>(registry), 0xd05fc3a3u,
        static_cast<const char*>(static_cast<const void*>(package)), -4, 0xff);
}
void MessengerOverlayScreen::ShowExitDialog() {
    auto* const session = Session();
    int ninth;
    unsigned text;
    if ((session->flags & 0x40u) != 0) {
        ninth = 0;
        text = session->alternateExitText != 0 ? 0x309b91bau : 0xc2e59520u;
    } else {
        ninth = 1;
        text = 0xd5d46fdfu;
    }
    auto* const fields = static_cast<volatile MessengerOverlayScreen*>(this);
    const char* const package = fields->menu.base.packageName;
    using Dialog = void*(void*, const char*, int, unsigned, unsigned, unsigned,
                         unsigned, unsigned, int, unsigned);
    void* const dialog = CodeAt<Dialog>(0x00598c00u)(const_cast<char*>(package),
        reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)), 1, 0x70e01038u,
        0x417b25e4u, 0xd05fc3a3u, 0x34dc1bcfu, 0x34dc1bcfu, ninth, text);
    fields->heldDialog = dialog;
    RememberDialogReply(0x34dc1bcfu);
}
void MessengerOverlayScreen::DismissDialog() {
    auto* const fields = static_cast<volatile MessengerOverlayScreen*>(this);
    const char* const package = fields->menu.base.packageName;
    fields->heldDialog = nullptr;
    CodeAt<void(void*)>(0x00533460u)(const_cast<char*>(package));
    fields->refreshRequested = 1;
}
void MessengerOverlayScreen::HandleMessage(unsigned message, void* payload,
                                           unsigned third, unsigned fourth) {
    HandleMessageArguments(message, payload, third, fourth);
}
void MessengerOverlayScreen::HandleMessageArguments(const unsigned& messageArgument, void*& payload,
                                                     unsigned& third, unsigned& fourth) {
    auto* const fields = static_cast<volatile MessengerOverlayScreen*>(this);
    void* const dialog = fields->heldDialog;
    // Native holds the first word throughout lookup, but reads the remaining
    // argument cells only after lookup has had a chance to call back.
    const unsigned message = *static_cast<const volatile unsigned*>(&messageArgument);
    if (dialog == nullptr && !IsOnScreenStack()) {
        // Keep the accepted native argument-cell front for the four copied
        // message words, and continue our switch after its callback.
        const unsigned lateFourth = *static_cast<volatile unsigned*>(&fourth);
        const unsigned lateThird = *static_cast<volatile unsigned*>(&third);
        void* const latePayload = *static_cast<void* volatile*>(&payload);
        HandleListPageMessage_587d30(this, message, latePayload, lateThird, lateFourth);
    }
    switch (message) {
    case 0x904aca43u:
        QueueDismissal();
        return;
    case 0x34dc1bcfu:
        fields->heldDialog = nullptr;
        [[fallthrough]];
    case 0x6481273eu:
        fields->menu.scroller.inputLive = 1;
        return;
    case 0x911ab364u:
        ShowExitDialog();
        return;
    case 0xd05fc3a3u:
        DismissDialog();
        return;
    case 0xc98356bau:
    default:
        return;
    }
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0056c760, nfs::frontend::RememberDialogReply);
NFS_DIAGNOSTIC_CODE(0x0056c760, nfs::frontend::RememberDialogReply);
