#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/online/online_contact_ui_state.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/screens/online_player_options_screen.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/widgets/feobject.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include <bit>

namespace nfs::frontend {
namespace {
template<class T> T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
using CloseDialogFn = void NFS_THISCALL(void*, int);
using DispatchFn = int(void*, int);

}  // namespace

unsigned OnlinePlayerOptionsScreen::RestartCompletionScript(
    void* package, unsigned missingPackageReply) {
    if (package == nullptr) {
        return missingPackageReply;
    }
    void* const screen = ScreenPackageStack::FindCurrentPackage(static_cast<const char*>(package));
    if (screen == nullptr) {
        return 0;
    }
    void* const node = static_cast<FEPackage*>(screen)->FindObjectByHash(0x47ff4e7cu);
    if (node == nullptr) {
        return 0;
    }
    void* const script = static_cast<FEObject*>(node)->FindScript(
        reinterpret_cast<const void*>(0xde6eff34u));
    if (script == nullptr) {
        return 0;
    }
    const unsigned raw = reinterpret_cast<unsigned>(
        static_cast<FEObject*>(node)->MakeScriptCurrent(script, 0));
    At<unsigned>(script, 0x10) = 0;
    return raw;
}

// Whole152B53FA90: first home unread, second is the message, RET8.
unsigned NFS_THISCALL OnlinePlayerOptionsScreen::CompletePrivateMessage(
    OnlinePlayerOptionsScreen* self, unsigned, int message) {
    CodeAt<CloseDialogFn>(0x0053f560u)(self, 0);
    if (message == 0) {
        const unsigned raw = RestartCompletionScript(At<void*>(self, 0x10), 0);
        ::nfs::frontend::OnlineContactUiState::RefreshPending() = 1;
        return raw;
    }
    if (self->field_f6 != 0 && message == -0x6c) {
        ::nfs::frontend::OnlineContactUiState::RefreshPending() = 1;
        return 0xffffff94u;
    }
    const unsigned raw = static_cast<unsigned>(CodeAt<DispatchFn>(0x00513b50u)(
        At<void*>(self, 0x10), message));
    ::nfs::frontend::OnlineContactUiState::RefreshPending() = 1;
    return raw;
}

// Whole137B540020: both homes unread, RET8. The queue reply is replaced by
// native's explicit1 before flags are published and the package is reloaded.
unsigned NFS_THISCALL OnlinePlayerOptionsScreen::ConfirmEntryRemoval(
    OnlinePlayerOptionsScreen* self, unsigned, unsigned) {
    CodeAt<CloseDialogFn>(0x0053f560u)(self, 0);
    ScreenEventQueue::QueueForName(
        reinterpret_cast<const ScreenPackageStack*>(NFS_OBJ(publishedFrontendController)), 0xf9e94d58u,
        Global<const char*>(NFS_AT(data_008F32B0)), -1, 0xff);
    self->field_ec = 1;
    ::nfs::frontend::OnlineContactUiState::RefreshPending() = 1;
    return RestartCompletionScript(At<void*>(self, 0x10), 1);
}

unsigned OnlinePlayerOptionsScreen::CompletePrivateMessageCallback(
    void*, void* first, void* message, OnlinePlayerOptionsScreen* self) {
    return CompletePrivateMessage(self, reinterpret_cast<unsigned>(first),
        std::bit_cast<int>(reinterpret_cast<unsigned>(message)));
}
unsigned OnlinePlayerOptionsScreen::ConfirmEntryRemovalCallback(
    void*, void* first, void* second, OnlinePlayerOptionsScreen* self) {
    return ConfirmEntryRemoval(self, reinterpret_cast<unsigned>(first),
        reinterpret_cast<unsigned>(second));
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0053fa90, nfs::frontend::OnlinePlayerOptionsScreen::CompletePrivateMessage);
NFS_DIAGNOSTIC_CODE(0x0053fa90, nfs::frontend::OnlinePlayerOptionsScreen::CompletePrivateMessage);
NFS_BIND_CODE(0x00540020, nfs::frontend::OnlinePlayerOptionsScreen::ConfirmEntryRemoval);
NFS_DIAGNOSTIC_CODE(0x00540020, nfs::frontend::OnlinePlayerOptionsScreen::ConfirmEntryRemoval);
NFS_BIND_CODE(0x00544c80, nfs::frontend::OnlinePlayerOptionsScreen::CompletePrivateMessageCallback);
NFS_DIAGNOSTIC_CODE(0x00544c80, nfs::frontend::OnlinePlayerOptionsScreen::CompletePrivateMessageCallback);
NFS_BIND_CODE(0x00544d20, nfs::frontend::OnlinePlayerOptionsScreen::ConfirmEntryRemovalCallback);
NFS_DIAGNOSTIC_CODE(0x00544d20, nfs::frontend::OnlinePlayerOptionsScreen::ConfirmEntryRemovalCallback);
