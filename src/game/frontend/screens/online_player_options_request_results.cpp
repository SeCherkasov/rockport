#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/online/online_contact_ui_state.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/screens/online_player_options_screen.h"
#include "game/frontend/widgets/feobject.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include <bit>

namespace nfs::frontend {
void ReportCode_513b50(void*, int);
void* SingletonAt9b4c08();
}
namespace nfs::sweep17 { int ClearFlags_837720(void*, void*, unsigned); }
namespace nfs::frontend {
namespace {
template<class T> T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
// Exact existing page-completion boundaries; their reply profiles are retained
// literally rather than assigning a new semantic meaning to their full word.
using PumpFn = void NFS_THISCALL(void* self, int mode);
using DispatchFn = int(void* screen, int message);
}  // namespace

// This null-tolerant widget removal is only the successful invitation branch.
// Its missing-node paths still continue with the controller's post and flush.
void OnlinePlayerOptionsScreen::RemoveCompletedInvitationEntry(
    OnlinePlayerOptionsScreen* self) {
    void* const screen = At<void*>(self, 0x10);
    if (screen != nullptr) {
        void* const shell = ScreenPackageStack::FindCurrentPackage(static_cast<const char*>(screen));
        if (shell != nullptr) {
            void* const node =
                static_cast<FEPackage*>(shell)->FindObjectByHash(0x47ff4e7cu);
            if (node != nullptr) {
                void* const leaf =
                    static_cast<FEObject*>(node)->FindScript(
                        reinterpret_cast<const void*>(0xde6eff34u));
                if (leaf != nullptr) {
                    static_cast<FEObject*>(node)->MakeScriptCurrent(leaf, 0);
                    At<unsigned>(leaf, 0x10) = 0;
                }
            }
        }
    }

}

// Whole53F910: callback544CE0, unread first home and full terminal ClearFlags
// reply on every branch. The pending-name/global reads retain their old order.
int NFS_THISCALL OnlinePlayerOptionsScreen::CompleteInvitation(
    OnlinePlayerOptionsScreen* self, unsigned, int code) {
    using NotifyFn = void NFS_THISCALL(void* self, unsigned what);
    using PostFn = void(void* screen, const void* name, unsigned a, unsigned b,
                        int c, int d, void* found, void* where);
    // 0x00513B50 -- cdecl with TWO stack arguments and a bare `ret`, not
    // thiscall with one. Its first instruction is `mov eax,DWORD PTR
    // [esp+0x8]`, the second stack word, and the original pushes them in the
    // order `push eax` (the code) then `push [esi+0x10]` (the screen) at
    // 0x0053F9C0. Declared thiscall, the screen went to ecx -- which the body
    // writes at 0x00513B6A and never reads -- and the code landed in the slot
    // the body reads as the screen, while the code itself came off the stack
    // as whatever was there.
    using ReportFn = void(void* screen, int code);
    using StateFn = void*();
    using FlushFn = int(void* queue, void* where, unsigned flag);

    ::nfs::CodeAt<NotifyFn>(0x0053f560u)(self, 0);

    if (code != 0) {
        if (self->field_f6 == 0 || code != -108) {
            ::nfs::Named<ReportFn>(&::nfs::frontend::ReportCode_513b50)(At<void*>(self, 0x10), code);
        }
    } else {
        RemoveCompletedInvitationEntry(self);

        ::nfs::frontend::OnlineContactUiState::RefreshPending() = 1;
        void* const owner = At<void*>(self, 0x10);
        void* const found =
            reinterpret_cast<void*>(::nfs::frontend::FindOrFallback(0x84706d98u));
        ::nfs::CodeAt<PostFn>(0x00598970u)(
            owner, reinterpret_cast<const void*>(NFS_AT(sharedZeroSentinel)), 1, 0x417b2601u,
            -1, -1, found, reinterpret_cast<void*>(NFS_AT(bss_0091C39C)));
    }

    void* const state = ::nfs::Named<StateFn>(&::nfs::frontend::SingletonAt9b4c08)();
    return ::nfs::Named<FlushFn>(&::nfs::sweep17::ClearFlags_837720)(
        At<void*>(state, 0xf8), reinterpret_cast<void*>(NFS_AT(bss_0091C39C)), 1);
}

// Whole53F9F0: callback544D00. Preserve the distinct -108 swallow, dispatch,
// and successful page-post replies, including slot -4 on a missing lookup.
int NFS_THISCALL OnlinePlayerOptionsScreen::CompletePlayerSession(
    OnlinePlayerOptionsScreen* self, int /*unused*/, int message) {
    ::nfs::CodeAt<PumpFn>(0x0053f560u)(self, 0);

    if (message != 0) {
        if (self->field_f6 != 0 && message == -0x6c) return message;
        return ::nfs::CodeAt<DispatchFn>(0x00513b50u)(At<void*>(self, 0x10),
                                                      message);
    }

    ::nfs::frontend::OnlineContactUiState::RefreshPending() = 1;

    void* found = nullptr;
    void* const id = At<void*>(self, 0x10);
    if (id != nullptr) {
        void* const screen = ScreenPackageStack::FindCurrentPackage(static_cast<const char*>(id));
        if (screen != nullptr)
            found = static_cast<FEPackage*>(screen)->FindObjectByHash(0xf015108au);
    }

    void* const payload = At<void*>(self, 0x10);
    const int slot = (found != nullptr)
                         ? static_cast<int>(reinterpret_cast<unsigned>(found))
                         : -4;
    return static_cast<int>(ScreenEventQueue::QueueForName(
            reinterpret_cast<const ScreenPackageStack*>(NFS_OBJ(publishedFrontendController)), 0x587c018bu,
            static_cast<const char*>(static_cast<const void*>(payload)), slot, 0xff));
}

unsigned OnlinePlayerOptionsScreen::CompleteInvitationCallback(
    void*, void* first, void* code, OnlinePlayerOptionsScreen* self) {
    return static_cast<unsigned>(CompleteInvitation(self,
        reinterpret_cast<unsigned>(first),
        std::bit_cast<int>(reinterpret_cast<unsigned>(code))));
}
unsigned OnlinePlayerOptionsScreen::CompletePlayerSessionCallback(
    void*, void* first, void* message, OnlinePlayerOptionsScreen* self) {
    return static_cast<unsigned>(CompletePlayerSession(self,
        std::bit_cast<int>(reinterpret_cast<unsigned>(first)),
        std::bit_cast<int>(reinterpret_cast<unsigned>(message))));
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0053f910, nfs::frontend::OnlinePlayerOptionsScreen::CompleteInvitation);
NFS_DIAGNOSTIC_CODE(0x0053f910, nfs::frontend::OnlinePlayerOptionsScreen::CompleteInvitation);
NFS_BIND_CODE(0x0053f9f0, nfs::frontend::OnlinePlayerOptionsScreen::CompletePlayerSession);
NFS_DIAGNOSTIC_CODE(0x0053f9f0, nfs::frontend::OnlinePlayerOptionsScreen::CompletePlayerSession);
NFS_BIND_CODE(0x00544ce0, nfs::frontend::OnlinePlayerOptionsScreen::CompleteInvitationCallback);
NFS_DIAGNOSTIC_CODE(0x00544ce0, nfs::frontend::OnlinePlayerOptionsScreen::CompleteInvitationCallback);
NFS_BIND_CODE(0x00544d00, nfs::frontend::OnlinePlayerOptionsScreen::CompletePlayerSessionCallback);
NFS_DIAGNOSTIC_CODE(0x00544d00, nfs::frontend::OnlinePlayerOptionsScreen::CompletePlayerSessionCallback);
